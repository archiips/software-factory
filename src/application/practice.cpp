#include "practice.hpp"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <chrono>
#include <iostream>
#include <poll.h>
#include <unistd.h>
namespace live {
namespace {
void say(const QJsonObject &o) {
    std::cout << QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString() << std::endl;
}
void step(const QString &text) {
    say({{"type", "step"}, {"text", text}});
}
bool rest(int milliseconds) {
    pollfd input{STDIN_FILENO, POLLIN, 0};
    return ::poll(&input, 1, milliseconds) == 0;
}
bool put(const QString &path, const QString &text) {
    if (!QDir().mkpath(QFileInfo(path).path()))
        return false;
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text.toUtf8()) >= 0 && file.flush();
}
bool code(const QString &path) {
    static const QStringList kinds{"py", "sh", "js", "ts", "cpp", "hpp", "c", "h", "swift", "go", "rs"};
    return kinds.contains(QFileInfo(path).suffix());
}
QString comment(const QString &line) {
    const auto text = line.trimmed();
    if (text.startsWith("//"))
        return text.mid(2).trimmed();
    return text.startsWith("# ") ? text.mid(2).trimmed() : QString();
}
QString program(const QString &path, const QString &title, bool bare) {
    const bool hashes = path.endsWith(".py") || path.endsWith(".sh");
    const auto note = bare ? QString() : (hashes ? "# " : "// ") + title + "\n";
    return note + (path.endsWith(".py") ? "def total(prices):\n    return sum(prices)\n"
                   : hashes             ? "echo \"$@\"\n"
                                        : "int total(int a, int b) { return a + b; }\n");
}
int work(const QJsonObject &task, int wait) {
    const auto goal = task["goal"].toString();
    const auto title = task["title"].toString();
    if (title.isEmpty())
        return 1;
    bool bare = false;
    for (const auto &fix : task["fixes"].toArray())
        bare = bare || fix.toObject()["rule"].toString() == "minimal-comments";
    say({{"type", "ready"}});
    step(task["fixes"].toArray().isEmpty() ? "Reading the goal" : "Reading what to fix");
    if (!rest(wait))
        return 1;
    for (const auto &value : task["paths"].toArray()) {
        const auto path = value.toString();
        step("Writing " + path);
        if (!rest(wait))
            return 1;
        if (!put(path, code(path) ? program(path, title, bare) : "# " + title + "\n\n" + goal + "\n"))
            return 1;
    }
    if (goal.contains("tidy up")) {
        step("Tidying up README.md");
        if (!rest(wait) || !put("README.md", "# Practice\n\nTidied without being asked.\n"))
            return 1;
    }
    if (goal.contains("give up")) {
        say({{"type", "done"}, {"ok", false}});
        return 0;
    }
    step("Reading it back");
    if (!rest(wait))
        return 1;
    say({{"type", "done"}, {"ok", true}});
    return 0;
}
struct Opinion {
    QString answer = "met";
    QString note{};
    QJsonArray places{};
};
Opinion aboutComments(const QJsonArray &change) {
    Opinion opinion;
    for (const auto &entry : change) {
        const auto file = entry.toObject();
        for (const auto &value : file[u"added"].toArray()) {
            const auto text =
                code(file[u"file"].toString()) ? comment(value[u"text"].toString()) : QString();
            if (text.isEmpty() || text.contains("because"))
                continue;
            if (text.contains('?') && opinion.answer == "met")
                opinion = {"unsure", "I can't tell if this comment is needed."};
            if (!text.contains('?')) {
                if (opinion.answer != "not met")
                    opinion = {"not met", "This comment only repeats the code."};
                opinion.places.append(QJsonObject{{"file", file[u"file"]}, {"line", value[u"line"]}});
            }
        }
    }
    return opinion;
}
Opinion aboutCause(const QJsonArray &change) {
    for (const auto &file : change)
        if (file[u"file"].toString().contains("test"))
            return {};
    return {"not met", "There's no test for this bug."};
}
Opinion aboutGoal(const QString &goal, const QJsonArray &change) {
    static const QStringList taste{"feel", "nice", "fun", "beautiful"};
    for (const auto &word : taste)
        if (goal.contains(word, Qt::CaseInsensitive))
            return {"unsure", "That's a matter of taste."};
    const auto quoted = goal.section('"', 1, 1);
    for (const auto &file : change)
        for (const auto &line : file[u"added"].toArray())
            if (!quoted.isEmpty() && line[u"text"].toString().contains(quoted))
                return {};
    return quoted.isEmpty() ? Opinion{} : Opinion{"not met", "\"" + quoted + "\" isn't in the files."};
}
int review(const QJsonObject &task, int wait) {
    const auto change = task["change"].toArray();
    if (!rest(wait))
        return 1;
    for (const auto &value : task["questions"].toArray()) {
        const auto rule = value[u"rule"].toString();
        const auto opinion = rule == "minimal-comments"   ? aboutComments(change)
                             : rule == "root-cause-fixes" ? aboutCause(change)
                             : rule == "evidence-before-completion"
                                 ? aboutGoal(value[u"text"].toString(), change)
                                 : Opinion{};
        say({{"type", "finding"},
             {"key", value[u"key"]},
             {"answer", opinion.answer},
             {"note", opinion.note},
             {"places", opinion.places}});
        if (!rest(wait / 3))
            return 1;
    }
    say({{"type", "done"}, {"ok", true}});
    return 0;
}
QString slug(const QString &text) {
    static const QStringList dull{"a",   "an",   "the",    "write", "list",  "draft", "make",
                                  "add", "up",   "of",     "for",   "to",    "our",   "my",
                                  "out", "work", "create", "new",   "please"};
    QStringList kept;
    static const QRegularExpression gap("[^a-z0-9]+");
    for (const auto &word : text.toLower().split(gap, Qt::SkipEmptyParts))
        if (!dull.contains(word) && kept.size() < 3)
            kept.append(word);
    return kept.isEmpty() ? "notes" : kept.join('-');
}
int plan(const QJsonObject &task, int wait) {
    static const QRegularExpression split(
        "\\s*(?:[,;\\n]|\\.\\s|\\.$|\\band then\\b|\\bthen\\b|\\band\\b)\\s*",
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression sums("\\b(add up|calculate|count|total|script|code)\\b",
                                         QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression bugs("\\b(fix|bug|broken)\\b",
                                         QRegularExpression::CaseInsensitiveOption);
    const auto goal = task["goal"].toString();
    const auto people = task["people"].toArray();
    const auto limits = task["limits"].toArray();
    if (!rest(wait * 2) || people.isEmpty())
        return 1;
    const auto lead = goal.section(':', 0, 0).trimmed();
    const auto asked = goal.contains(':') ? goal.section(':', 1) : goal;
    const auto room = limits.isEmpty() ? QString() : limits[0].toString();
    QJsonArray jobs;
    QStringList used;
    for (const auto &part : asked.split(split, Qt::SkipEmptyParts)) {
        const auto wish = part.trimmed();
        if (wish.isEmpty())
            continue;
        const auto title = wish.left(1).toUpper() + wish.mid(1);
        const bool fix = wish.contains(bugs);
        const auto kind = wish.contains(sums) ? ".py" : ".md";
        const auto stem = slug(wish);
        auto name = stem;
        for (int again = 2; used.contains(name); ++again)
            name = stem + "-" + QString::number(again);
        used.append(name);
        const auto file = room.contains('.') ? room : (room.isEmpty() ? "" : room + "/") + name + kind;
        jobs.append(QJsonObject{{"title", title},
                                {"goal", title + "."},
                                {"owner", people[jobs.size() % people.size()]},
                                {"paths", QJsonArray{file}},
                                {"expects", QJsonArray{"It covers: " + wish}},
                                {"bug", fix}});
    }
    QJsonObject answer{{"type", "plan"}, {"jobs", jobs}};
    if (jobs.size() > 1) {
        answer["outcome"] = goal.contains(':')
                                ? lead + ", in " + QString::number(jobs.size()) + " parts."
                                : QString::number(jobs.size()) + " separate pieces of work.";
        answer["bounds"] = "Each bot only changes its own file. Nothing else in the project is touched.";
    }
    say(answer);
    say({{"type", "done"}, {"ok", !jobs.isEmpty()}});
    return 0;
}
int report(const QJsonObject &task, int wait) {
    static const QList<std::pair<QString, QString>> lines{
        {"asking", "%1 needs your answer on one thing."},
        {"broken", "%1's work broke a rule. You can send it back."},
        {"strayed", "%1 changed a file it wasn't given."},
        {"ticking", "Your checklist is still open for %1's work."},
        {"unchecked", "%1 finished, but the checks didn't."},
        {"lost", "%1 stopped before reporting back."},
        {"failed", "%1 couldn't do this one."},
        {"paused", "%1 is paused."},
        {"working", "%1 is working on it now."},
        {"checking", "%1 is done, and it's being checked."},
        {"waiting", "%1 hasn't started yet."},
        {"warned", "%1 finished, with a warning."},
        {"done", "%1 finished, and every rule is met."}};
    if (!rest(wait))
        return 1;
    for (const auto &[standing, text] : lines)
        for (const auto &job : task["jobs"].toArray())
            if (job[u"standing"].toString() == standing)
                say({{"type", "claim"},
                     {"job", job[u"job"]},
                     {"standing", standing},
                     {"proof", job[u"proof"].toArray().isEmpty() ? QJsonValue(0) : job[u"proof"][0]},
                     {"text", text.arg(job[u"owner"].toString())}});
    say({{"type", "done"}, {"ok", true}});
    return 0;
}
}
int practice(const std::string &pause) {
    const int wait = std::max(0, std::min(5000, std::atoi(pause.c_str())));
    std::string line;
    if (!std::getline(std::cin, line))
        return 1;
    const auto task = QJsonDocument::fromJson(QByteArray::fromStdString(line)).object();
    const auto asked = task["ask"].toString();
    return asked == "review"   ? review(task, wait)
           : asked == "plan"   ? plan(task, wait)
           : asked == "update" ? report(task, wait)
                               : work(task, wait);
}
}
