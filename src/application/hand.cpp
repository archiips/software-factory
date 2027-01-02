#include "hand.hpp"
#include "fence.hpp"
#include "review.hpp"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QTemporaryDir>
#include <QVersionNumber>
#include <algorithm>
#include <csignal>
#include <iostream>
namespace live {
namespace {
volatile std::sig_atomic_t halted = 0;
void say(const QJsonObject &o) {
    std::cout << QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString() << std::endl;
}
QString label(Trouble trouble) {
    static const QStringList names{"",      "limit", "sign in", "offline",
                                   "model", "busy",  "unclear", "other"};
    return names[int(trouble)];
}
int fail(const Hand &hand, Trouble trouble, const QString &resets = {}) {
    say({{"type", "trouble"}, {"kind", label(trouble)}, {"text", explain(hand, trouble, resets)}});
    return 1;
}
bool deliver(Role role, const QJsonObject &answer) {
    if (role == Role::build) {
        if (!answer["done"].isBool())
            return false;
        say({{"type", "summary"}, {"text", plain(answer["summary"].toString(), 900)}});
        say({{"type", "done"}, {"ok", answer["done"].toBool()}});
        return true;
    }
    if (role == Role::plan) {
        if (!answer["jobs"].isArray())
            return false;
        auto plan = answer;
        plan["type"] = "plan";
        say(plan);
    } else if (role == Role::test) {
        if (!answer["tries"].isArray())
            return false;
        auto tries = answer;
        tries["type"] = "tries";
        say(tries);
    } else {
        const auto [many, single] = role == Role::review  ? std::pair{"findings", "finding"}
                                    : role == Role::group ? std::pair{"repeats", "repeat"}
                                                          : std::pair{"claims", "claim"};
        const auto list = answer[many];
        if (!list.isArray())
            return false;
        for (const auto &value : list.toArray()) {
            auto one = value.toObject();
            one["type"] = single;
            say(one);
        }
    }
    say({{"type", "done"}, {"ok", true}});
    return true;
}
bool unpack(QJsonObject &task, const QString &folder) {
    QStringList pictures;
    QStringList more;
    int count = 0;
    const auto copied = [&](const QJsonArray &all) {
        QJsonArray made;
        for (const auto &value : all) {
            auto one = value.toObject();
            const auto from = one.take("folder").toString();
            const auto to = folder + "/" + QString::number(++count);
            if (!QDir().mkpath(to))
                return QJsonArray{};
            QJsonArray files;
            bool first = true;
            for (const auto &name : one["files"].toArray()) {
                const auto place = to + "/" + QFileInfo(name.toString()).fileName();
                if (!QFile::copy(from + "/" + name.toString(), place))
                    continue;
                files.append(place);
                if (place.endsWith(".png"))
                    (std::exchange(first, false) ? pictures : more).append(place);
            }
            one["files"] = files;
            if (!files.isEmpty())
                made.append(one);
        }
        return made;
    };
    const auto wanted = task["references"].toArray().size();
    if (wanted)
        task["references"] = copied(task["references"].toArray());
    if (auto brand = task["brand"].toObject(); !brand.isEmpty()) {
        brand["files"] = copied(brand["files"].toArray());
        task["brand"] = brand;
    }
    if (count) {
        task["extras"] = folder;
        task["pictures"] = QJsonArray::fromStringList((pictures + more).mid(0, 12));
    }
    return task["references"].toArray().size() == wanted;
}
}
QString explain(const Hand &hand, Trouble trouble, const QString &resets) {
    switch (trouble) {
    case Trouble::none:
        return {};
    case Trouble::limit:
        return "Your " + hand.name + " limit is used up for now. " +
               (resets.isEmpty() ? "Continue once it resets." : "It resets " + resets + ".");
    case Trouble::signIn:
        return hand.name + " isn't signed in. Run " + hand.signIn + " in Terminal, then continue.";
    case Trouble::offline:
        return hand.name + " lost its internet connection. Continue when you're back online.";
    case Trouble::model:
        return "Your " + hand.name + " account can't use that model. Pick another one.";
    case Trouble::busy:
        return hand.name + "'s servers are busy. Continue in a few minutes.";
    case Trouble::unclear:
        return hand.name + " didn't give a clear answer. Try again.";
    case Trouble::other:
        break;
    }
    return hand.name + " stopped before it finished. Try again.";
}
QStringList newestFirst(const QString &versions, const QString &inside, const QStringList &others) {
    std::vector<std::pair<QVersionNumber, QString>> found;
    for (const auto &name : QDir(versions).entryList(QDir::AllEntries | QDir::NoDotAndDotDot))
        if (const auto version = QVersionNumber::fromString(name); version.segmentCount() == 3)
            found.emplace_back(version, versions + "/" + name + inside);
    std::ranges::sort(found, std::greater{});
    QStringList places;
    for (const auto &one : found)
        places.append(one.second);
    QStringList real;
    for (const auto &place : places + others)
        if (const QFileInfo info(QFileInfo(place).canonicalFilePath());
            info.isFile() && info.isExecutable() && !real.contains(info.filePath()))
            real.append(info.filePath());
    return real;
}
int serve(const Hand &hand, const QString &binary) {
    std::string line;
    if (!std::getline(std::cin, line))
        return 1;
    auto task = QJsonDocument::fromJson(QByteArray::fromStdString(line)).object();
    if (task["ask"].toString() == "models") {
        const auto models = hand.models(binary);
        for (const auto &model : models)
            say(model);
        say({{"type", "done"}, {"ok", !models.isEmpty()}});
        return 0;
    }
    if (task["ask"].toString() == "fence") {
        const auto trial = tryFence(hand, binary);
        const bool held = trial.worked && trial.holes.isEmpty();
        say({{"type", "fence"},
             {"worked", trial.worked},
             {"tried", trial.tried},
             {"holes", QJsonArray::fromStringList(trial.holes)}});
        say({{"type", "done"}, {"ok", held}});
        return 0;
    }
    QTemporaryDir spare("/private/tmp/sf-XXXXXX");
    if (!spare.isValid())
        return 1;
    if (!unpack(task, spare.path() + "/tmp/references")) {
        say({{"type", "trouble"},
             {"kind", "other"},
             {"text", "One of your reference files couldn't be read. Add it again."}});
        return 1;
    }
    const auto asked = brief(task);
    if (!asked)
        return 1;
    const Room room{QDir::currentPath(), spare.path(), spare.filePath("shape.json")};
    QFile form(room.form);
    if (!form.open(QIODevice::WriteOnly) || form.write(QJsonDocument(asked->shape).toJson()) < 0)
        return 1;
    form.close();
    std::signal(SIGTERM, [](int) { halted = 1; });
    const auto order = hand.order(*asked, room);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("PATH", "/Library/Developer/CommandLineTools/usr/bin:" + env.value("PATH"));
    for (const auto &pair : order.env)
        env.insert(pair.section('=', 0, 0), pair.section('=', 1));
    QProcess process;
    process.setStandardErrorFile(QProcess::nullDevice());
    process.setProcessEnvironment(env);
    process.start(binary, order.args);
    if (!process.waitForStarted()) {
        say({{"type", "trouble"},
             {"kind", "missing"},
             {"text", hand.name + " couldn't be opened. Is it still installed?"}});
        return 1;
    }
    process.write(asked->prompt + order.ending);
    process.closeWriteChannel();
    if (asked->role == Role::build)
        say({{"type", "step"}, {"text", "Reading the project"}});
    Heard heard;
    QByteArray buffer;
    const auto read = [&] {
        buffer += process.readAllStandardOutput();
        for (qsizetype end; (end = buffer.indexOf('\n')) >= 0; buffer.remove(0, end + 1)) {
            hand.listen(QJsonDocument::fromJson(buffer.left(end)).object(), room, heard);
            for (const auto &step : std::exchange(heard.steps, {}))
                if (!step.isEmpty())
                    say({{"type", "step"}, {"text", plain(step, 120)}});
        }
    };
    while (process.state() != QProcess::NotRunning && !halted) {
        process.waitForReadyRead(100);
        read();
    }
    if (halted) {
        process.kill();
        process.waitForFinished(500);
        return 1;
    }
    read();
    if (heard.read >= 0 || heard.wrote >= 0)
        say({{"type", "usage"}, {"read", heard.read}, {"wrote", heard.wrote}});
    if (heard.trouble != Trouble::none)
        return fail(hand, heard.trouble, heard.resets);
    if (!heard.finished || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        return fail(hand, Trouble::other);
    return deliver(asked->role, heard.answer) ? 0 : fail(hand, Trouble::unclear);
}
}
