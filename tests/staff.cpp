#include "bench.hpp"
#include "fence.hpp"
class StaffTest final : public Bench {
    Q_OBJECT
    QString shop;
    static QString name(const QString &id) {
        return id == "codex" ? "Codex" : "Claude Code";
    }
    QString tool(const QString &id) const {
        return dir->filePath(id);
    }
    void install(const QString &id) const {
        const auto place = tool(id);
        QFile::remove(place);
        QVERIFY(QFile::copy(QT_TESTCASE_SOURCEDIR "/tests/fake_" + id + ".sh", place));
        QVERIFY(QFile::setPermissions(place, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }
    void work(const QByteArray &how, const QByteArray &codex = {}) const {
        for (const auto &id : {"codex", "claude"}) {
            QDir(dir->path()).mkpath(QString("at-") + id);
            write(dir->filePath(QString("work-") + id),
                  QByteArray(id) == "codex" && !codex.isEmpty() ? codex : how);
        }
    }
    void begin(const QStringList &places = {}) {
        crew.reset();
        const auto agent = QCoreApplication::applicationDirPath() + "/hand_agent";
        std::vector<Maker> makers;
        for (const auto &id : {"codex", "claude"}) {
            Maker maker{id, name(id), "Company", {agent, {id, tool(id)}, true, 60000}};
            if (!places.isEmpty()) {
                maker.runtime = {dir->filePath("agent"), {id}, true, 60000};
                maker.places = [places] { return places; };
            }
            makers.push_back(maker);
        }
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {"0"}},
            dir->filePath("offline.sqlite"), makers);
        crew->choose("shop");
    }
    QVariantMap maker(const QString &id) const {
        for (const auto &m : crew->state()["makers"].toList())
            if (m.toMap()["id"] == id)
                return m.toMap();
        return {};
    }
    void agent(const QByteArray &fence) const {
        write(dir->filePath("fence"), fence);
        QFile::remove(dir->filePath("agent"));
        write(dir->filePath("agent"),
              "#!/bin/sh\nhere=$(dirname \"$0\")\nread -r task\ncase \"$task\" in\n"
              "*'\"ask\":\"fence\"'*) echo \"$1 $2\" >> \"$here/tried\"; cat \"$here/fence\" ;;\n"
              "*) echo \"$2\" >> \"$here/used\"; printf '%s\\n' \"$task\" | '" +
                  QCoreApplication::applicationDirPath().toUtf8() +
                  "/hand_agent' \"$1\" \"$here/$1\" ;;\nesac\n");
        QVERIFY(QFile::setPermissions(dir->filePath("agent"),
                                      QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }
    int count(const QString &file) const {
        const auto all = read(dir->filePath(file));
        return all == "missing" ? 0 : int(all.count('\n'));
    }
    QString events(int id) const {
        QStringList all;
        for (const auto &line : job(id)["story"].toList())
            all.append(line.toMap()["event"].toString());
        return all.join('|');
    }
    static QByteArray held() {
        return "{\"type\":\"fence\",\"worked\":true,\"tried\":60,\"holes\":[]}\n{\"type\":\"done\","
               "\"ok\":true}"
               "\n";
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        shop = QFileInfo(dir->path()).canonicalFilePath() + "/shop";
        QVERIFY(Workspaces::sample(shop, "README.md", "Mine\n"));
        office::Store db(dir->filePath("offline.sqlite"));
        db.enroll({"shop", "Shop", shop, false});
        policy::Draft draft;
        draft[Id::tests] = {Mode::guide, Check::none};
        QVERIFY(db.activate("shop", 0, draft, "Start"));
        install("codex");
        install("claude");
        write(dir->filePath("work"), "write");
        work("write");
    }
    void cleanup() {
        crew.reset();
    }
    void oneWorksTheOtherReviews() {
        begin();
        crew->hire({"codex", "claude"});
        QCOMPARE(crew->state()["project"].toMap()["maker"], QVariant("Codex and Claude Code"));
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["models"].toList().size(), 4, 30000);
        crew->add({{"title", "One"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}},
                   {"maker", "claude"},
                   {"model", "opus"},
                   {"effort", "high"}});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QCOMPARE(job(1)["maker"], QVariant("Claude Code"));
        QCOMPARE(job(1)["critic"], QVariant("Codex"));
        QCOMPARE(job(1)["apart"], QVariant(true));
        QVERIFY(events(1).contains("worked with Claude Code"));
        QVERIFY(events(1).contains("checked with Codex"));
        begin();
        QCOMPARE(job(1)["critic"], QVariant("Codex"));
        QCOMPARE(job(1)["apart"], QVariant(true));
    }
    void aloneTheSameProviderReviews() {
        begin();
        crew->hire({"claude"});
        crew->add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QCOMPARE(job(1)["critic"], QVariant("Claude Code"));
        QCOMPARE(job(1)["apart"], QVariant(false));
    }
    void chiefPicksFromBoth() {
        begin();
        crew->hire({"codex", "claude"});
        crew->propose("list the hours", {});
        QVERIFY(crew->state()["plan"].toMap()["thinking"].toBool());
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["plan"].toMap()["thinking"], QVariant(false), 30000);
        const auto jobs = crew->state()["plan"].toMap()["jobs"].toList();
        QCOMPARE(jobs.size(), 1);
        QCOMPARE(jobs[0].toMap()["model"], QVariant("big"));
        QCOMPARE(jobs[0].toMap()["maker"], QVariant("codex"));
        begin();
        QCOMPARE(crew->state()["plan"].toMap()["jobs"].toList()[0].toMap()["maker"], QVariant("codex"));
    }
    void correctingChiefMakesANewPlan() {
        begin();
        crew->hire({"codex"});
        const auto plan = [&] { return crew->state()["plan"].toMap(); };
        const auto settled = [&] { return !plan()["thinking"].toBool(); };
        crew->correct("nothing to correct yet");
        QVERIFY(settled());
        crew->propose("list the hours", {});
        crew->correct("too early");
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        const auto first = plan();
        crew->correct("   ");
        QVERIFY(settled());
        crew->correct("only weekend hours");
        QVERIFY(plan()["thinking"].toBool());
        QCOMPARE(plan()["jobs"], first["jobs"]);
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        QCOMPARE(plan()["number"].toInt(), first["number"].toInt() + 1);
        QCOMPARE(plan()["goal"], QVariant("list the hours"));
        const auto asked = read(dir->filePath("asked"));
        QVERIFY2(asked.contains("only weekend hours") && !asked.contains("too early"), asked);
        const auto second = plan();
        crew->correct("changed my mind");
        crew->dismiss();
        QVERIFY(settled());
        QCOMPARE(plan(), second);
        write(dir->filePath("work"), "away");
        crew->correct("and holidays");
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        QCOMPARE(plan()["jobs"], second["jobs"]);
        QVERIFY(plan()["trouble"].toString().isEmpty());
        QVERIFY(plan()["slip"].toString().contains("limit"));
        write(dir->filePath("work"), "write");
        begin();
        crew->correct("open late");
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        const auto last = read(dir->filePath("asked"));
        QVERIFY2(last.contains("only weekend hours") && last.contains("open late"), last);
        QVERIFY(!last.contains("changed my mind") && !last.contains("and holidays"));
        crew->dismiss();
        QVERIFY(plan()["jobs"].toList().isEmpty());
    }
    void showsWhatAJobUsed() {
        begin();
        crew->hire({"codex", "claude"});
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["models"].toList().size(), 4, 30000);
        crew->add({{"title", "One"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}},
                   {"maker", "claude"},
                   {"model", "opus"}});
        QVERIFY(job(1)["used"].toList().isEmpty());
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        const auto used = job(1)["used"].toList();
        QCOMPARE(used.size(), 2);
        QCOMPARE(used[0].toMap()["maker"], QVariant("Claude Code"));
        QCOMPARE(used[0].toMap()["what"], QVariant("work"));
        QCOMPARE(used[1].toMap()["maker"], QVariant("Codex"));
        QCOMPARE(used[1].toMap()["what"], QVariant("check"));
        QCOMPARE(used[0].toMap()["tokens"].toInt(), 1234);
        QCOMPARE(used[1].toMap()["tokens"].toInt(), 1234);
        QVERIFY(!events(1).contains("used: "));
        begin();
        QCOMPARE(job(1)["used"].toList(), used);
    }
    void usageAddsUpAndAdmitsGaps() {
        const auto line = [](const QString &maker, int seconds, int tokens) {
            return office::Note{"Ada", QString("used: {\"what\":\"work\",\"maker\":\"%1\","
                                               "\"seconds\":%2,\"tokens\":%3}")
                                           .arg(maker)
                                           .arg(seconds)
                                           .arg(tokens)};
        };
        const auto all = Crew::bill({line("Codex", 10, 500),
                                     {"Ada", "said: hi"},
                                     line("Codex", 5, -1),
                                     line("Claude Code", 7, 0)});
        QCOMPARE(all.size(), 2);
        QCOMPARE(all[0].toMap()["seconds"].toInt(), 15);
        QCOMPARE(all[0].toMap()["tokens"].toInt(), 500);
        QVERIFY(all[0].toMap()["unsure"].toBool());
        QVERIFY(!all[1].toMap()["unsure"].toBool());
    }
    void modelsStayWithTheirProvider() {
        begin();
        crew->hire({"codex", "claude"});
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["models"].toList().size(), 4, 30000);
        const auto put = [&](const QString &maker, const QString &model) {
            crew->add({{"title", "One"},
                       {"owner", "Ada"},
                       {"paths", QStringList{"a.md"}},
                       {"maker", maker},
                       {"model", model},
                       {"effort", "high"}});
        };
        put("codex", "opus");
        QCOMPARE(job(1)["maker"], QVariant("Claude Code"));
        put("claude", "gone");
        QCOMPARE(job(2)["maker"], QVariant("Claude Code"));
        QCOMPARE(job(2)["model"], QVariant(""));
        put("stranger", "");
        QCOMPARE(job(3)["maker"], QVariant("Codex"));
        crew->hire({"codex"});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["phase"].toInt() == int(Phase::ended), 30000);
        QCOMPARE(job(1)["maker"], QVariant("Codex"));
        QCOMPARE(job(1)["model"], QVariant(""));
        QVERIFY(events(1).contains("moved to Codex"));
    }
    void anotherTakesOverAtTheLimit() {
        write(dir->filePath("codex"), read(tool("codex")).replace("$here/work", "$here/work-codex"));
        work("write", "limit");
        begin();
        crew->hire({"codex", "claude"});
        for (const auto &title : {"One", "Two"})
            crew->add({{"title", title},
                       {"owner", "Ada"},
                       {"paths", QStringList{"hours.md"}},
                       {"maker", "codex"}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"], QVariant(int(Phase::paused)), 30000);
        QVERIFY(job(1)["why"].toString().contains("limit is used up"));
        const auto others = job(1)["others"].toList();
        QCOMPARE(others.size(), 1);
        QCOMPARE(others[0].toMap()["name"], QVariant("Claude Code"));
        crew->shift(1, "stranger");
        QCOMPARE(phase(1), int(Phase::paused));
        crew->shift(1, "claude");
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QCOMPARE(job(1)["maker"], QVariant("Claude Code"));
        QVERIFY(events(1).contains("worked with Codex") &&
                events(1).contains("worked with Claude Code"));
        QCOMPARE(job(1)["apart"], QVariant(false));
        QTRY_VERIFY_WITH_TIMEOUT(job(2)["phase"].toInt() == int(Phase::ended), 30000);
        QCOMPARE(job(2)["maker"], QVariant("Claude Code"));
        QVERIFY(events(2).contains("moved to Claude Code"));
        QVERIFY(!events(2).contains("worked with Codex"));
    }
    void bothOutStopsEverything() {
        write(dir->filePath("work"), "limit");
        begin();
        crew->hire({"codex", "claude"});
        for (const auto &id : {"codex", "claude"})
            crew->add({{"title", id},
                       {"owner", "Ada"},
                       {"paths", QStringList{QString(id) + ".md"}},
                       {"maker", id}});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(!crew->state()["flowing"].toBool(), 30000);
        settle();
        QVERIFY(trouble().contains("limit is used up"));
        QVERIFY(job(1)["others"].toList().isEmpty());
        write(dir->filePath("work"), "write");
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["phase"].toInt() == int(Phase::ended), 30000);
    }
    void waitingBehindAPausedJobOffersContinue() {
        write(dir->filePath("work"), "limit");
        begin();
        crew->hire({"codex", "claude"});
        for (const auto &title : {"One", "Two"})
            crew->add({{"title", title}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(phase(1), int(Phase::paused), 30000);
        QCOMPARE(phase(2), int(Phase::queued));
        QCOMPARE(crew->state()["flowing"], QVariant(false));
        QCOMPARE(crew->state()["held"], QVariant(1));
    }
    void permissionCanBeTakenBackMidway() {
        write(tool("codex"),
              "#!/bin/sh\n[ \"$1\" = debug ] && exit 0\necho Half > hours.md\nsleep 300\n");
        begin();
        crew->hire({"codex"});
        crew->add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(phase(1), int(Phase::running), 30000);
        const auto half = job(1)["folder"].toString() + "/hours.md";
        QTRY_VERIFY_WITH_TIMEOUT(read(half) == "Half\n", 30000);
        crew->hire({"claude"});
        QTRY_COMPARE_WITH_TIMEOUT(phase(1), int(Phase::paused), 30000);
        QVERIFY(job(1)["why"].toString().contains("took back Codex's permission"));
        QCOMPARE(job(1)["welcome"], QVariant(false));
        crew->resume(1);
        QCOMPARE(phase(1), int(Phase::paused));
        QVERIFY(trouble().contains("isn't allowed"));
        crew->start();
        QCOMPARE(phase(1), int(Phase::paused));
        crew->shift(1, "claude");
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QCOMPARE(read(half), QByteArray("Open\n"));
    }
    void newVersionsAreTestedFirst() {
        const auto place = dir->filePath("claude");
        agent(held());
        begin({place});
        QCOMPARE(count("tried"), 0);
        crew->hire({"claude"});
        QCOMPARE(maker("claude")["fit"], QVariant("checking"));
        crew->add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        QCOMPARE(phase(1), int(Phase::queued));
        QVERIFY(crew->state()["flowing"].toBool());
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QCOMPARE(maker("claude")["fit"], QVariant("ready"));
        QCOMPARE(count("tried"), 1);
        begin({place});
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["models"].toList().size(), 3, 30000);
        QCOMPARE(count("tried"), 1);
        QFile file(place);
        QVERIFY(file.open(QFile::Append) && file.write("\n") == 1);
        file.close();
        crew->look();
        QCOMPARE(maker("claude")["fit"], QVariant("checking"));
        QTRY_COMPARE_WITH_TIMEOUT(maker("claude")["fit"], QVariant("ready"), 30000);
        QCOMPARE(count("tried"), 2);
    }
    void leakyVersionsAreNeverUsed() {
        const auto good = dir->filePath("claude");
        const auto bad = dir->filePath("newer");
        QVERIFY(QFile::copy(good, bad));
        {
            office::Store db(dir->filePath("jobs.sqlite"));
            db.setting("fence:" + fenceKey(good), "held");
        }
        agent("{\"type\":\"fence\",\"worked\":true,\"holes\":[\"use the internet\"]}\n"
              "{\"type\":\"done\",\"ok\":false}\n");
        begin({bad, good});
        crew->hire({"claude"});
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["models"].toList().size(), 3, 30000);
        QCOMPARE(maker("claude")["fit"], QVariant("ready"));
        crew->add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QVERIFY(!read(dir->filePath("used")).contains("newer"));
        QCOMPARE(count("tried"), 1);
        begin({bad});
        QCOMPARE(maker("claude")["fit"], QVariant("unsafe"));
        QVERIFY(maker("claude")["about"].toString().contains("use the internet"));
        crew->add({{"title", "Two"}, {"owner", "Bo"}, {"paths", QStringList{"b.md"}}});
        crew->start();
        QCOMPARE(phase(2), int(Phase::queued));
        QVERIFY(trouble().contains("use the internet"));
        crew->propose("hours", {});
        QVERIFY(crew->state()["plan"].toMap()["trouble"].toString().contains("use the internet"));
    }
    void untestableVersionsAreNeverUsed() {
        agent("{\"type\":\"fence\",\"worked\":false,\"holes\":[]}\n{\"type\":\"done\",\"ok\":false}\n");
        begin({dir->filePath("claude")});
        crew->hire({"claude"});
        crew->add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(maker("claude")["fit"], QVariant("broken"), 30000);
        QTRY_VERIFY_WITH_TIMEOUT(!crew->state()["flowing"].toBool(), 30000);
        QCOMPARE(phase(1), int(Phase::queued));
        QVERIFY(trouble().contains("couldn't be tested"));
        QCOMPARE(count("used"), 0);
        begin({dir->filePath("nowhere")});
        QVERIFY(maker("claude")["fit"] != QVariant("ready"));
    }
    void missingProgramsSaySo() {
        begin();
        crew.reset();
        const Maker maker{
            "claude", "Claude Code", "Company", {"/nowhere", {}}, [] { return QStringList{}; }};
        crew = std::make_unique<Crew>(dir->filePath("jobs.sqlite"), dir->filePath("root"),
                                      Runtime{"/nowhere"}, dir->filePath("offline.sqlite"),
                                      std::vector<Maker>{maker});
        crew->choose("shop");
        QCOMPARE(this->maker("claude")["fit"], QVariant("missing"));
        crew->hire({"stranger"});
        QCOMPARE(crew->state()["project"].toMap()["maker"], QVariant(""));
    }
};
QTEST_GUILESS_MAIN(StaffTest)
#include "staff.moc"
