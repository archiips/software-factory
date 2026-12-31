#include "bench.hpp"
#include <QProcess>
#include <random>
class StormTest final : public Bench {
    Q_OBJECT
    struct Press {
        QString what;
        int job = 0;
    };
    QString head;
    std::map<int, int> before;
    std::map<int, int> reached;
    static QString told(const std::vector<Press> &presses) {
        QStringList all;
        for (const auto &one : presses)
            all.append(one.what + " " + QString::number(one.job));
        return all.join(',');
    }
    static std::vector<Press> heard(const QString &text) {
        std::vector<Press> all;
        for (const auto &one : text.split(',', Qt::SkipEmptyParts))
            all.push_back({one.section(' ', 0, 0), one.section(' ', 1, 1).toInt()});
        return all;
    }
    static std::vector<Press> storm(unsigned seed) {
        std::mt19937 dice(seed);
        const auto roll = [&](size_t most) { return static_cast<int>(dice() % most); };
        const QStringList kinds{"start", "start",  "wait",     "wait",    "wait",    "wait",
                                "pause", "resume", "drop",     "redo",    "check",   "yes",
                                "no",    "widen",  "hand",     "combine", "combine", "accept",
                                "quit",  "crash",  "practice", "yes",     "accept"};
        std::vector<Press> all{{"practice"}, {"start"}};
        const auto gust = [&](int count) {
            for (int i = 0; i < count; ++i) {
                const auto &kind = kinds[roll(static_cast<size_t>(kinds.size()))];
                all.push_back({kind, kind == "wait" ? roll(250) : 1 + roll(5)});
            }
        };
        gust(18);
        for (const auto &one :
             heard("rest 0,drop 1,drop 2,drop 3,drop 4,drop 5,practice 0,start 0,rest 0,"
                   "yes 4,widen 2,drop 3,drop 5,combine 0,rest 0,drop 1,combine 0,rest 0,"
                   "accept 0,drop 2,drop 4,practice 0,start 0,crash 0,resume 1,start 0"))
            all.push_back(one);
        gust(18);
        return all;
    }
    QString git(const QStringList &args) const {
        QProcess p;
        p.start("/usr/bin/git", QStringList{"-C", dir->filePath("root/practice")} + args);
        p.waitForFinished();
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    }
    QVariantList jobs() const {
        return crew->state()["jobs"].toList();
    }
    std::map<int, int> endings() const {
        std::map<int, int> all;
        for (const auto &one : jobs())
            all[one.toMap()["id"].toInt()] = one.toMap()["ending"].toInt();
        return all;
    }
    QString busy() const {
        QStringList all;
        for (const auto &one : jobs())
            if (const auto it = one.toMap();
                it["phase"].toInt() == int(Phase::running) || it["standing"].toString() == "checking")
                all.append(it["id"].toString() + " " + it["standing"].toString());
        return all.isEmpty() ? "nothing it shows" : all.join(", ");
    }
    bool calm() const {
        return QTest::qWaitFor(
            [&] {
                const auto now = crew->state();
                return now["running"].toInt() == 0 && now["checking"].toInt() == 0;
            },
            90000);
    }
    QString press(const Press &one) {
        const auto newest = std::max(0, int(jobs().size()) - 5);
        const int id = newest + one.job;
        if (one.what == "practice")
            crew->addPractice();
        else if (one.what == "start")
            crew->start();
        else if (one.what == "wait")
            QTest::qWait(one.job);
        else if (one.what == "rest") {
            if (!calm())
                return "it never settled, busy with " + busy();
        } else if (one.what == "pause")
            crew->pause(id);
        else if (one.what == "resume")
            crew->resume(id);
        else if (one.what == "drop")
            crew->drop(id);
        else if (one.what == "redo")
            crew->redo(id);
        else if (one.what == "check")
            crew->check(id);
        else if (one.what == "yes" || one.what == "no")
            crew->settle(id, int(Id::evidence), 0, one.what == "yes");
        else if (one.what == "widen")
            crew->widen(id);
        else if (one.what == "hand")
            crew->hand(id, "Bo");
        else if (one.what == "combine")
            crew->combine();
        else if (one.what == "accept") {
            const auto merged = crew->state()["merged"].toMap()["jobs"].toList();
            if (crew->accept()) {
                if (merged.isEmpty())
                    return "accepted nothing";
                for (const auto &which : merged)
                    if (ending(which.toInt()) != int(Ending::accepted))
                        return "accepted work isn't marked accepted";
                head = git({"rev-parse", "HEAD"});
            }
        } else if (one.what == "quit" || one.what == "crash") {
            const auto had = jobs();
            const auto saved = read(dir->filePath("jobs.sqlite"));
            crew.reset();
            if (one.what == "crash")
                write(dir->filePath("jobs.sqlite"), saved);
            open();
            const auto now = jobs();
            if (now.size() != had.size())
                return "jobs were lost by a " + one.what;
            for (int i = 0; i < now.size(); ++i) {
                const auto was = had[i].toMap();
                const auto is = now[i].toMap();
                const bool cut = was["phase"].toInt() == int(Phase::running);
                if (is["phase"].toInt() != (cut ? int(Phase::paused) : was["phase"].toInt()) ||
                    (!cut && is["ending"] != was["ending"]))
                    return "job " + is["id"].toString() + " changed by a " + one.what;
            }
        }
        return wrong();
    }
    QString wrong() {
        int running = 0;
        for (const auto &one : jobs()) {
            const auto it = one.toMap();
            const auto name = "job " + it["id"].toString();
            const int how = it["ending"].toInt();
            running += it["phase"].toInt() == int(Phase::running);
            if (it["ready"].toBool() && how != int(Ending::finished))
                return name + " is ready but not finished";
            if (it["ready"].toBool() && it["verdict"].toInt() != int(Verdict::verified))
                return name + " is ready but not verified";
            if (it["ready"].toBool() && !it["strays"].toStringList().isEmpty())
                return name + " is ready but touched other files";
            const auto was = before.find(it["id"].toInt());
            if (was != before.end() && was->second == int(Ending::accepted) && was->second != how)
                return name + " was accepted, then changed";
        }
        if (running > 3)
            return QString::number(running) + " bots at once";
        for (const auto &which : crew->state()["merged"].toMap()["jobs"].toList())
            if (ending(which.toInt()) != int(Ending::finished))
                return "put together job " + which.toString() + ", which isn't finished";
        if (git({"rev-parse", "HEAD"}) != head)
            return "the project changed without you";
        if (!git({"status", "--porcelain"}).isEmpty())
            return "files were left in the project";
        before = endings();
        return {};
    }
    QString weather(const std::vector<Press> &presses) {
        crew.reset();
        dir = std::make_unique<QTemporaryDir>();
        before.clear();
        open();
        head = git({"rev-parse", "HEAD"});
        for (size_t i = 0; i < presses.size(); ++i)
            if (const auto why = press(presses[i]); !why.isEmpty())
                return why;
        if (!calm())
            return "it never settled, busy with " + busy();
        for (const auto &one : jobs())
            ++reached[one.toMap()["ending"].toInt()];
        return wrong();
    }
    std::vector<Press> shortest(std::vector<Press> presses) {
        const QDeadlineTimer limit(60000);
        for (size_t size = presses.size() / 2; size > 0; size /= 2)
            for (size_t at = 0; at + size <= presses.size() && !limit.hasExpired();) {
                auto fewer = presses;
                const auto from = fewer.begin() + static_cast<std::ptrdiff_t>(at);
                fewer.erase(from, from + static_cast<std::ptrdiff_t>(size));
                if (weather(fewer).isEmpty())
                    at += size;
                else
                    presses = std::move(fewer);
            }
        return presses;
    }
  private slots:
    void cleanup() {
        crew.reset();
    }
    void cleanupTestCase() {
        if (!qEnvironmentVariableIsEmpty("STORM"))
            return;
        for (const auto how : {Ending::accepted, Ending::dropped})
            QVERIFY2(reached[int(how)] > 0,
                     qPrintable("No storm reached ending " + QString::number(int(how))));
        for (const auto &[how, count] : reached)
            qInfo() << "ending" << how << "reached" << count << "times";
    }
    void anyOrderIsSafe_data() {
        QTest::addColumn<QString>("presses");
        if (const auto again = qEnvironmentVariable("STORM"); !again.isEmpty()) {
            QTest::newRow("again") << again;
            return;
        }
        const auto first = qEnvironmentVariableIntValue("STORM_FROM");
        const auto many = qEnvironmentVariableIntValue("STORM_COUNT");
        for (int seed = first; seed < first + (many ? many : 6); ++seed)
            QTest::addRow("seed %d", seed) << told(storm(static_cast<unsigned>(seed)));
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
QTEST_GUILESS_MAIN(StormTest)
#include "storm.moc"
