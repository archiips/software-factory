#include "bench.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <random>
class SquallTest final : public Bench {
    Q_OBJECT
    struct Press {
        QString what;
        int which = 0;
    };
    QString shop;
    QString here;
    QString main;
    QSet<QString> blessed;
    std::map<QString, int> reached;
    int number = 0;
    int others = 0;
    static QString git(const QString &folder, const QStringList &args) {
        QProcess process;
        process.start("/usr/bin/git",
                      QStringList{"-C", folder, "-c", "user.name=Me", "-c", "user.email=me@localhost"} +
                          args);
        process.waitForFinished(20000);
        return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    }
    bool hubSays(const QStringList &args) const {
        return QProcess::execute(here + "/gh", args) == 0;
    }
    QString hub() const {
        return here + "/hub/me/shop.git";
    }
    QVariantMap github() const {
        return crew->state()["github"].toMap();
    }
    QVariantList jobs() const {
        return crew->state()["jobs"].toList();
    }
    QJsonArray pulls() const {
        QFile file(here + "/pulls");
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).array()
                                              : QJsonArray();
    }
    QString link(int which) const {
        const auto all = github()["links"].toStringList();
        return all.isEmpty() ? QString() : all[which % all.size()];
    }
    void open() {
        crew.reset();
        crew = std::make_unique<Crew>(
            here + "/jobs.sqlite", here + "/root",
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {"0"}},
            here + "/offline.sqlite",
            std::vector<Maker>{{"codex",
                                "Codex",
                                "OpenAI",
                                {QCoreApplication::applicationDirPath() + "/hand_agent",
                                 {"codex", here + "/codex"},
                                 true,
                                 60000}}},
            Post{here + "/gh", "file://" + here + "/hub/", 0});
        crew->choose("shop");
        crew->hire({"codex"});
    }
    void bless(int which) {
        const auto wanted = link(which);
        crew.reset();
        office::Store db(here + "/jobs.sqlite");
        auto kept = QJsonDocument::fromJson(db.setting("sent:shop").toUtf8()).object();
        auto all = kept["pulls"].toArray();
        for (auto &&value : all) {
            auto one = value.toObject();
            if (one["link"].toString() != wanted ||
                !one["advice"].toString().startsWith("Nobody has run this"))
                continue;
            one["advice"] = "Safe to merge. Everything was tried.";
            blessed.insert(one["head"].toString());
            value = one;
        }
        kept["pulls"] = all;
        db.setting("sent:shop", QJsonDocument(kept).toJson(QJsonDocument::Compact));
    }
    void outside(const QString &branch, const QString &file) {
        const auto mine = here + "/mine-" + QString::number(++others);
        git(here, {"clone", "-q", "-b", branch, "file://" + hub(), mine});
        write(mine + "/" + file, "Someone else's " + QByteArray::number(others) + "\n");
        git(mine, {"add", "-A"});
        git(mine, {"commit", "-qm", "Elsewhere"});
        git(mine, {"push", "-q", "origin", "HEAD:refs/heads/" + branch});
        if (branch == "main") {
            QFile log(here + "/mains");
            QVERIFY(log.open(QIODevice::Append));
            log.write((git(hub(), {"rev-parse", "main"}) + " you x\n").toUtf8());
        }
    }
    bool calm() const {
        return QTest::qWaitFor(
            [&] {
                const auto now = crew->state();
                const auto hubbed = now["github"].toMap();
                return now["running"].toInt() == 0 && now["checking"].toInt() == 0 &&
                       !hubbed["sending"].toBool() && !hubbed["merging"].toBool();
            },
            90000);
    }
    bool listed(const QVariantMap &it) const {
        const auto all = pulls();
        return std::ranges::any_of(all, [&](const QJsonValue &pull) {
            return pull["state"].toString() == "OPEN" &&
                   pull["body"].toString().contains("### " + it["title"].toString() + "\n");
        });
    }
    QString press(const Press &one) {
        const int count = int(jobs().size());
        const int id = one.which == 39 ? count : count ? 1 + one.which % count : 0;
        const bool there = (one.what == "redo" || one.what == "drop") &&
                           job(id)["ending"].toInt() == int(Ending::finished) && listed(job(id));
        const auto pull = pulls().at(pulls().isEmpty() ? 0 : one.which % pulls().size()).toObject();
        const auto address = here + "/hub/me/shop/pull/" +
                             QString::number(pulls().isEmpty() ? 1 : 1 + one.which % pulls().size());
        if (one.what == "add") {
            const auto file = "note-" + QString::number(++number) + ".md";
            crew->add({{"title", "Write " + file}, {"owner", "Ada"}, {"paths", QStringList{file}}});
            crew->start();
        } else if (one.what == "wait")
            QTest::qWait(one.which * 10);
        else if (one.what == "rest") {
            if (!calm())
                return "it never settled";
        } else if (one.what == "deliver")
            crew->deliver(one.which % 4 != 0);
        else if (one.what == "offer")
            crew->offer();
        else if (one.what == "send")
            crew->send();
        else if (one.what == "combine")
            crew->combine();
        else if (one.what == "accept")
            crew->accept();
        else if (one.what == "drop")
            crew->drop(id);
        else if (one.what == "redo")
            crew->redo(id, "Say it shorter");
        else if (one.what == "vanish")
            write(here + "/mood", "vanish");
        else if (one.what == "undo")
            crew->undo(id);
        else if (one.what == "merge")
            crew->merge(link(one.which));
        else if (one.what == "renew")
            crew->renew(link(one.which));
        else if (one.what == "hold")
            crew->hold(one.which % 3 == 0);
        else if (one.what == "bless") {
            bless(one.which);
            open();
        } else if (one.what == "quit")
            open();
        else if (one.what == "crash") {
            const auto saved = read(here + "/jobs.sqlite");
            crew.reset();
            write(here + "/jobs.sqlite", saved);
            open();
        } else if (one.what == "lose")
            write(here + "/mood", one.which % 2 ? "lose pr create" : "lose pr merge");
        else if (one.what == "refuse")
            write(here + "/mood", one.which % 2 ? "refuse pr create" : "refuse pr merge");
        else if (one.what == "offline")
            write(here + "/mood", "offline");
        else if (one.what == "online")
            QFile::remove(here + "/mood");
        else if (one.what == "elsewhere")
            outside("main", "other-" + QString::number(one.which % 3) + ".md");
        else if (one.what == "edit" && pull["state"].toString() == "OPEN")
            outside(pull["branch"].toString(), "edited.md");
        else if (one.what == "theirs" && !pull.isEmpty())
            hubSays({"pr", one.which % 3 ? "merge" : "close", address});
        if (const auto now = job(id); there && (now["phase"].toInt() == int(Phase::running) ||
                                                now["ending"] == int(Ending::dropped)))
            return "job " + QString::number(id) + " was changed after GitHub had it";
        return wrong();
    }
    QString wrong() {
        const auto lines = QString::fromUtf8(read(here + "/mains")).split('\n', Qt::SkipEmptyParts);
        QString last = main;
        for (const auto &line : lines) {
            const auto part = line.split(' ');
            if (part[1] == "app" && !blessed.contains(part[2]))
                return "the app merged work it hadn't called safe";
            last = part[0];
        }
        if (const auto tip = git(hub(), {"rev-parse", "main"});
            tip != last &&
            lines == QString::fromUtf8(read(here + "/mains")).split('\n', Qt::SkipEmptyParts))
            return "main changed on GitHub without a merge";
        const auto all = pulls();
        for (const auto &value : jobs()) {
            const auto it = value.toMap();
            const auto name = "job " + it["id"].toString();
            const int how = it["ending"].toInt();
            int open = 0;
            for (const auto &pull : all)
                open += pull[u"state"].toString() == "OPEN" &&
                        pull[u"body"].toString().contains("### " + it["title"].toString() + "\n");
            if (open > 1 && how != int(Ending::accepted))
                return name + " is in two open pull requests";
            if (how == int(Ending::proposed) && it["link"].toString().isEmpty())
                return name + " was sent, but its pull request is lost";
        }
        if (!git(shop, {"status", "--porcelain"}).isEmpty())
            return "files were left in the project";
        return {};
    }
    QString finish() {
        QFile::remove(here + "/mood");
        crew->hold(false);
        open();
        if (!calm())
            return "it never settled";
        crew->deliver(true);
        for (int round = 0; round < 4; ++round) {
            if (!calm())
                return "it never settled";
            const auto merged = crew->state()["merged"].toMap();
            if (merged.isEmpty())
                break;
            if (round == 3)
                return "finished work can't be sent: " + trouble();
            crew->offer();
        }
        open();
        QTest::qWait(500);
        if (!calm())
            return "it never settled";
        for (const auto &value : jobs()) {
            const auto it = value.toMap();
            ++reached[QString::number(it["ending"].toInt())];
            const auto file = it["title"].toString().section(' ', -1);
            if (it["ending"].toInt() == int(Ending::accepted) &&
                it["title"].toString().startsWith("Write ") &&
                git(hub(), {"log", "--format=%h", "main", "--", file}).isEmpty() &&
                git(shop, {"log", "--format=%h", "main", "--", file}).isEmpty())
                return "job " + it["id"].toString() + " is marked accepted, but its work isn't in main";
        }
        for (const auto &line : QString::fromUtf8(read(here + "/mains")).split('\n', Qt::SkipEmptyParts))
            reached["app merged"] += line.section(' ', 1, 1) == "app";
        return wrong();
    }
    void copy(const QString &from, const QString &to) {
        QVERIFY(QFile::copy(QStringLiteral(QT_TESTCASE_SOURCEDIR "/tests/") + from, here + "/" + to));
        QVERIFY(QFile::setPermissions(here + "/" + to,
                                      QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }
    void prepare() {
        crew.reset();
        dir = std::make_unique<QTemporaryDir>();
        here = QFileInfo(dir->path()).canonicalFilePath();
        shop = here + "/shop";
        blessed.clear();
        number = 0;
        others = 0;
        QVERIFY(Workspaces::sample(shop, "README.md", "Mine\n"));
        QVERIFY(QDir().mkpath(hub()));
        git(hub(), {"init", "-q", "--bare", "--initial-branch", "main"});
        git(shop, {"remote", "add", "origin", "file://" + hub()});
        git(shop, {"push", "-q", "origin", "main"});
        main = git(hub(), {"rev-parse", "main"});
        write(here + "/mains", "");
        copy("fake_hub.py", "gh");
        copy("fake_codex.sh", "codex");
        write(here + "/codex",
              read(here + "/codex")
                  .replace("echo Open > hours.md",
                           "echo Open > \"$(printf '%s' \"$ask\" | grep -o 'note-[0-9]*[.]md' | "
                           "head -1)\""));
        write(here + "/work", "write");
        office::Store db(here + "/offline.sqlite");
        db.enroll({"shop", "Shop", shop, false});
        policy::Draft draft;
        draft[policy::Id::tests] = {policy::Mode::guide, policy::Check::none};
        QVERIFY(db.activate("shop", 0, draft, "Start"));
    }
    QString weather(const std::vector<Press> &presses) {
        prepare();
        open();
        crew->deliver(true);
        for (const auto &one : presses)
            if (const auto why = press(one); !why.isEmpty())
                return why;
        return finish();
    }
    static QString told(const std::vector<Press> &presses) {
        QStringList all;
        for (const auto &one : presses)
            all.append(one.what + " " + QString::number(one.which));
        return all.join(',');
    }
    static std::vector<Press> heard(const QString &text) {
        std::vector<Press> all;
        for (const auto &one : text.split(',', Qt::SkipEmptyParts))
            all.push_back({one.section(' ', 0, 0), one.section(' ', 1, 1).toInt()});
        return all;
    }
    static std::vector<Press> squall(unsigned seed) {
        std::mt19937 dice(seed);
        const QStringList kinds{"add",     "add",    "wait",   "wait",      "wait",  "rest",   "rest",
                                "offer",   "send",   "merge",  "merge",     "renew", "undo",   "hold",
                                "bless",   "bless",  "quit",   "crash",     "crash", "lose",   "refuse",
                                "offline", "online", "online", "elsewhere", "edit",  "theirs", "deliver",
                                "combine", "redo",   "vanish", "accept",    "drop"};
        std::vector<Press> all;
        const auto gust = [&](int count) {
            for (int i = 0; i < count; ++i) {
                const auto kind = kinds[static_cast<qsizetype>(dice() % size_t(kinds.size()))];
                all.push_back({kind, static_cast<int>(dice() % 40)});
            }
        };
        all.push_back({"add"});
        gust(14);
        for (const auto &one :
             heard("online 0,rest 0,hold 1,deliver 1,add 0,rest 0,bless 0,merge 0,rest 0,"
                   "vanish 0,add 0,rest 0,redo 39,drop 39,wait 9,online 0,offer 0,rest 0,"
                   "bless 0,bless 1,bless 2,edit 0,edit 1,edit 2,merge 0,rest 0,"
                   "merge 1,rest 0,merge 2,rest 0"))
            all.push_back(one);
        gust(14);
        return all;
    }
    std::vector<Press> shortest(std::vector<Press> presses) {
        const QDeadlineTimer limit(90000);
        for (size_t size = presses.size() / 2; size > 0; size /= 2)
            for (size_t at = 0; at + size <= presses.size() && !limit.hasExpired();) {
                auto fewer = presses;
                fewer.erase(fewer.begin() + long(at), fewer.begin() + long(at + size));
                if (weather(fewer).isEmpty())
                    at += size;
                else
                    presses = fewer;
            }
        return presses;
    }
  private slots:
    void cleanupTestCase() {
        crew.reset();
        for (const auto &[how, count] : reached)
            qInfo() << "ending" << how << "reached" << count << "times";
    }
    void safeWorkReallyMerges() {
        QCOMPARE(weather(heard("add 0,rest 0,bless 0,merge 0,rest 0")), QString());
        QCOMPARE(ending(1), int(Ending::accepted));
        QVERIFY(read(here + "/mains").contains(" app "));
        QVERIFY(!git(hub(), {"log", "--format=%h", "main", "--", "note-1.md"}).isEmpty());
    }
    void anyOrderIsSafe_data() {
        QTest::addColumn<QString>("presses");
        if (const auto again = qEnvironmentVariable("STORM"); !again.isEmpty()) {
            QTest::newRow("again") << again;
            return;
        }
        const int from = qEnvironmentVariableIntValue("STORM_FROM");
        const int count =
            qEnvironmentVariableIsSet("STORM_COUNT") ? qEnvironmentVariableIntValue("STORM_COUNT") : 3;
        for (int seed = from; seed < from + count; ++seed)
            QTest::addRow("seed %d", seed) << told(squall(unsigned(seed)));
    }
    void anyOrderIsSafe() {
        QFETCH(QString, presses);
        const auto why = weather(heard(presses));
        if (why.isEmpty())
            return;
        const auto fewer = told(shortest(heard(presses)));
        QFAIL(qPrintable(why + ". Repeat it with STORM=\"" + fewer + "\""));
    }
};
QTEST_GUILESS_MAIN(SquallTest)
#include "squall.moc"
