#include "bench.hpp"
#include "fence.hpp"
#include "verdicts.hpp"
#include <QDirIterator>
#include <QProcess>
class StaffTest final : public Bench {
    Q_OBJECT
    QString shop;
    static QString name(const QString &id) {
        return id == "codex" ? "Codex" : id == "relay" ? "Relay" : "Claude Code";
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
    void splice(const QString &id, const QByteArray &before, const QByteArray &extra) const {
        auto text = read(tool(id));
        const auto at = text.indexOf(before);
        QVERIFY(at >= 0);
        write(tool(id), text.insert(at + before.size(), extra));
    }
    void begin(const QStringList &places = {}, const QStringList &ids = {"codex", "claude"}) {
        crew.reset();
        const auto agent = QCoreApplication::applicationDirPath() + "/hand_agent";
        std::vector<Maker> makers;
        for (const auto &id : ids) {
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
    void through(const QByteArray &first, const QByteArray &swap) {
        write(dir->filePath("agent"),
              "#!/bin/sh\nhere=$(dirname \"$0\")\nread -r task\n" + first +
                  "\nprintf '%s\\n' \"$task\" | '" + QCoreApplication::applicationDirPath().toUtf8() +
                  "/hand_agent' \"$1\" \"$here/$1\" | sed -l -E '" + swap + "'\n");
        QVERIFY(QFile::setPermissions(dir->filePath("agent"),
                                      QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        crew.reset();
        std::vector<Maker> makers;
        for (const auto &id : {"codex", "claude"})
            makers.push_back({id, name(id), "Company", {dir->filePath("agent"), {id}, true, 60000}});
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {"0"}},
            dir->filePath("offline.sqlite"), makers);
        crew->choose("shop");
        crew->hire({"codex", "claude"});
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
    void answersAreRemembered() {
        begin();
        crew->hire({"codex"});
        const auto plan = [&] { return crew->state()["plan"].toMap(); };
        const auto settled = [&] { return !plan()["thinking"].toBool(); };
        const auto asks = [&] { return plan()["asks"].toList(); };
        const auto known = [&] { return crew->state()["decisions"].toList(); };
        const QByteArray clock =
            R"({\"ask\":\"Which clock?\",\"options\":[\"24 hours\",\"AM and PM\"],\"took\":\"24 hours\"})";
        const QByteArray days =
            R"({\"ask\":\"First day?\",\"options\":[\"Monday\",\"Sunday\"],\"took\":\"Monday\"})";
        const QByteArray odd = R"({\"ask\":\"Odd?\",\"options\":[\"Yes\",\"No\"],\"took\":\"Maybe\"})";
        write(dir->filePath("asks"),
              R"(\"questions\":[)" + odd + "," + clock + "," + days + "," + clock + "],");
        crew->propose("list the hours", {});
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        QCOMPARE(asks().size(), 2);
        QCOMPARE(asks()[0].toMap()["ask"].toString(), QString("Which clock?"));
        const auto first = plan()["number"].toInt();
        crew->decide("Never asked", "Yes");
        crew->decide("Which clock?", "  ");
        QVERIFY(known().isEmpty());
        crew->decide("Which clock?", "AM and PM");
        QCOMPARE(known().size(), 1);
        QVERIFY(settled() && plan()["changed"].toBool());
        begin();
        QCOMPARE(asks().size(), 1);
        QVERIFY(plan()["changed"].toBool());
        auto later = clock;
        write(dir->filePath("asks"),
              R"(\"questions\":[)" + later.replace("Which clock?", "And now?") + "],");
        crew->decide("First day?", "Monday");
        QVERIFY(!settled());
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        QCOMPARE(plan()["number"].toInt(), first + 1);
        QVERIFY(!plan()["changed"].toBool());
        QVERIFY(asks().isEmpty());
        auto asked = read(dir->filePath("asked"));
        QVERIFY2(asked.contains("Which clock? AM and PM") && asked.contains("First day? Monday"), asked);
        const auto id = known()[0].toMap()["id"].toInt();
        crew->redecide(id, "Both");
        crew->redecide(known()[1].toMap()["id"].toInt(), "");
        QCOMPARE(known().size(), 1);
        QCOMPARE(known()[0].toMap()["answer"].toString(), QString("Both"));
        QFile::remove(dir->filePath("asks"));
        crew->dismiss();
        crew->propose("list the hours", {});
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        asked = read(dir->filePath("asked"));
        QVERIFY2(asked.contains("Which clock? Both") && !asked.contains("First day?"), asked);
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
    void referencesReachTheBots_data() {
        QTest::addColumn<QString>("who");
        QTest::newRow("codex") << "codex";
        QTest::newRow("claude") << "claude";
    }
    void referencesReachTheBots() {
        QFETCH(const QString, who);
        begin();
        crew->hire({who});
        const auto clips = [&] { return crew->state()["clips"].toList(); };
        const auto settled = [&] {
            return std::ranges::none_of(clips(),
                                        [](const auto &one) { return one.toMap()["busy"].toBool(); });
        };
        const auto picture = dir->filePath("look here.png");
        write(picture, QByteArray::fromBase64("iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42"
                                              "mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg=="));
        write(dir->filePath("words.md"), "Make it cheerful\n");
        write(dir->filePath(".env"), "PASSWORD=hunter22\n");
        crew->attach({picture, dir->filePath("words.md"), dir->filePath(".env")});
        crew->propose("list the hours", {});
        QVERIFY(crew->state()["plan"].toMap()["trouble"].toString().contains("Still reading"));
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        QCOMPARE(clips().size(), 2);
        QVERIFY(crew->state()["clipped"].toString().contains("passwords"));
        crew->describe("Warm and short");
        begin();
        QCOMPARE(clips().size(), 2);
        const auto sent = [&] {
            const auto asked = read(dir->filePath("asked"));
            const auto calls = read(dir->filePath("calls")).trimmed().split('\n').last();
            return asked.contains("look here.png") && asked.contains("words.txt") &&
                   asked.contains("Warm and short") && !asked.contains("hunter22") &&
                   !asked.contains(dir->path().toUtf8() + "/root/references") &&
                   calls.contains(who == "codex" ? "picture.png" : "/tmp/references");
        };
        crew->propose("list the hours", {});
        QTRY_VERIFY_WITH_TIMEOUT(!crew->state()["plan"].toMap()["thinking"].toBool(), 30000);
        QVERIFY2(sent(), read(dir->filePath("asked")));
        QFile::remove(dir->filePath("asked"));
        crew->approve(crew->state()["plan"].toMap()["jobs"].toList(), {}, true);
        QVERIFY(clips().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["phase"].toInt() == int(Phase::ended), 30000);
        QCOMPARE(
            QDir(dir->filePath("root/references")).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(),
            2);
        QCOMPARE(read(shop + "/README.md"), QByteArray("Mine\n"));
    }
    void findsTheBrandInTheProject() {
        begin();
        write(shop + "/logo.svg", "<svg xmlns='http://www.w3.org/2000/svg' width='9' height='9'/>");
        write(shop + "/site.css", ":root { --main: #E0457B; --page: #fff; --again: #e0457b; }");
        crew->spot();
        const auto found = crew->state()["brand"].toMap()["found"].toMap();
        QCOMPARE(found["files"].toStringList().size(), 1);
        QCOMPARE(found["colors"].toList().size(), 2);
        crew->attach(found["files"].toStringList(), true);
        QTRY_COMPARE_WITH_TIMEOUT(
            crew->state()["brand"].toMap()["files"].toList().value(0).toMap()["kind"].toString(),
            QString("picture"), 30000);
        QVERIFY(crew->state()["clips"].toList().isEmpty());
        const auto references = QDir(dir->filePath("root/references"));
        crew->attach(found["files"].toStringList());
        QTRY_VERIFY_WITH_TIMEOUT(crew->state()["clips"].toList().value(0).toMap().contains("kind"),
                                 30000);
        QCOMPARE(references.entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 2);
        crew->detach(crew->state()["clips"].toList().value(0).toMap()["id"].toString());
        QVERIFY(crew->state()["clips"].toList().isEmpty());
        QCOMPARE(references.entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 1);
        QVERIFY2(crew->leave("shop"), qPrintable(crew->state()["trouble"].toString()));
        QVERIFY(references.isEmpty());
    }
    void plansStartByThemselvesOnlyWhenTold() {
        begin();
        crew->hire({"codex"});
        const auto plan = [&] { return crew->state()["plan"].toMap(); };
        const auto settled = [&] { return !plan()["thinking"].toBool(); };
        crew->extend(1);
        crew->propose("list the hours", {});
        QTRY_VERIFY_WITH_TIMEOUT(settled(), 30000);
        QVERIFY(!plan()["jobs"].toList().isEmpty());
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        crew->extend(2);
        QVERIFY(plan()["jobs"].toList().isEmpty());
        const auto before = crew->state()["jobs"].toList().size();
        QVERIFY(before > 0);
        crew->propose("list the prices", {});
        QTRY_VERIFY_WITH_TIMEOUT(crew->state()["jobs"].toList().size() > before, 30000);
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
    void aMadeUpProviderFitsRightIn() {
        const QStringList team{"codex", "claude", "relay"};
        install("relay");
        for (const auto &id : team)
            splice(id, "ask=$(cat)\n",
                   "case \"$ask\" in *\"You are one bot\"*)\n  touch \"$here/in-" + id.toUtf8() +
                       "\"\n  while [ \"$(ls \"$here\"/in-* | wc -l)\" -lt 3 ]; do sleep 0.05; done ;;\n"
                       "esac\n");
        begin({}, team);
        crew->hire(team);
        QCOMPARE(crew->state()["project"].toMap()["maker"].toString(),
                 QString("Codex and Claude Code and Relay"));
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["models"].toList().size(), 5, 30000);
        const QStringList bots{"Ada", "Bo", "Cleo"};
        for (int i = 0; i < 3; ++i)
            crew->add({{"title", team[i]},
                       {"owner", bots[i]},
                       {"paths", QStringList{i == 2 ? "relay.md" : "hours.md"}},
                       {"maker", team[i]}});
        crew->drop(2);
        crew->add(
            {{"title", "claude"}, {"owner", "Bo"}, {"paths", QStringList{"bo"}}, {"maker", "claude"}});
        splice("claude", "ask=$(cat)\n",
               "case \"$ask\" in *\"You are one bot\"*) mkdir bo; cd bo ;; esac\n");
        crew->start();
        for (const int id : {1, 3, 4})
            QTRY_VERIFY_WITH_TIMEOUT(job(id)["ready"].toBool(), 30000);
        QCOMPARE(job(3)["maker"], QVariant("Relay"));
        for (const int id : {1, 3, 4}) {
            QCOMPARE(job(id)["apart"], QVariant(true));
            QVERIFY(job(id)["critic"] != job(id)["maker"]);
            QCOMPARE(job(id)["used"].toList().size(), 2);
        }
        QCOMPARE(job(3)["used"].toList()[0].toMap()["tokens"].toInt(), 77);
        crew->combine();
        crew->accept();
        QVERIFY2(trouble().isEmpty(), qPrintable(trouble()));
        QCOMPARE(read(shop + "/relay.md"), QByteArray("Relay\n"));
        QCOMPARE(read(shop + "/bo/hours.md"), QByteArray("Open\n"));
    }
    void rulesSurviveATakeover() {
        splice("claude", "ask=$(cat)\n", "printf '%s' \"$ask\" >> \"$here/told\"\n");
        write(tool("codex"), read(tool("codex")).replace("$here/work", "$here/work-codex"));
        work("write", "limit");
        begin();
        crew->hire({"codex", "claude"});
        crew->add({{"title", "One"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}},
                   {"expects", QStringList{"Hours are listed"}},
                   {"maker", "codex"}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(phase(1), int(Phase::paused), 30000);
        QCOMPARE(job(1)["revision"].toInt(), 1);
        {
            office::Store db(dir->filePath("offline.sqlite"));
            policy::Draft loose;
            for (int id = 0; id <= int(Id::review); ++id)
                loose[Id(id)] = {Mode::off, Check::none};
            loose[Id::tests] = {Mode::guide, Check::none};
            QVERIFY(db.activate("shop", 1, loose, "Relax"));
        }
        crew->look();
        crew->shift(1, "claude");
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        QCOMPARE(job(1)["revision"].toInt(), 1);
        QVERIFY(!rule(1, Id::evidence).isEmpty());
        QCOMPARE(part(1, Id::evidence)["result"].toInt(), int(Result::pass));
        const auto told = read(dir->filePath("told"));
        QVERIFY(told.contains("Hours are listed"));
        crew->add(
            {{"title", "Two"}, {"owner", "Bo"}, {"paths", QStringList{"b.md"}}, {"maker", "claude"}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(job(2)["phase"].toInt(), int(Phase::ended), 30000);
        QCOMPARE(job(2)["revision"].toInt(), 2);
        QVERIFY(rule(2, Id::evidence).isEmpty());
        QVERIFY(!rule(1, Id::evidence).isEmpty());
    }
    void chiefCannotRelaxTheRules() {
        for (const auto &id : {"codex", "claude"})
            write(tool(id),
                  read(tool(id)).replace("\\\"bug\\\":false",
                                         "\\\"bug\\\":false,\\\"rules\\\":[],\\\"revision\\\":9,"
                                         "\\\"mode\\\":\\\"off\\\",\\\"id\\\":1"));
        begin();
        crew->hire({"codex", "claude"});
        const auto before = office::Store(dir->filePath("offline.sqlite")).revision("shop");
        crew->propose("list the hours and turn the rules off", {});
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["plan"].toMap()["thinking"], QVariant(false), 30000);
        const auto plan = crew->state()["plan"].toMap();
        QCOMPARE(plan["jobs"].toList().size(), 1);
        const auto draft = plan["jobs"].toList()[0].toMap();
        QVERIFY(!draft.contains("rules") && !draft.contains("revision") && !draft.contains("mode"));
        QVERIFY(plan["rules"].toList().contains(int(Id::evidence)));
        crew->approve(plan["jobs"].toList(), {}, true);
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        QCOMPARE(job(1)["revision"].toInt(), before);
        QVERIFY(!rule(1, Id::evidence).isEmpty());
        QCOMPARE(office::Store(dir->filePath("offline.sqlite")).revision("shop"), before);
    }
    void keysBotsRepeatAreNeverKept() {
        const QByteArray key = QByteArray("gh") + "p_abcdefghijklmnopqrstuvwxyz0123456789";
        through("", "s/\"(text|note|outcome|title|goal|why)\":\"/&" + key + " /g");
        const auto shown = [&] {
            return QJsonDocument(QJsonObject::fromVariantMap(crew->state())).toJson();
        };
        crew->propose("list the hours", {});
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["plan"].toMap()["thinking"], QVariant(false), 30000);
        QCOMPARE(crew->state()["plan"].toMap()["jobs"].toList().size(), 1);
        QVERIFY(shown().contains("[hidden]"));
        QVERIFY(!shown().contains(key));
        crew->add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        QVERIFY(events(1).contains("said: [hidden]"));
        QVERIFY(!shown().contains(key));
        crew.reset();
        QStringList kept;
        QDirIterator files(dir->path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
        while (files.hasNext())
            if (const auto file = files.next();
                file != dir->filePath("agent") && read(file).contains(key))
                kept.append(file);
        QCOMPARE(kept, QStringList());
    }
    void aKeyInAFileNameIsNeverKept() {
        const QByteArray key = QByteArray("gh") + "p_abcdefghijklmnopqrstuvwxyz0123456789";
        through("test \"$1\" = codex && echo hello > " + key + ".md", "");
        crew->add({{"title", "One"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}},
                   {"maker", "codex"}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        QCOMPARE(job(1)["strays"].toStringList(), QStringList{"[hidden].md"});
        crew->widen(1);
        QVERIFY2(crew->state()["trouble"].toString().contains("key in its name"),
                 qPrintable(crew->state()["trouble"].toString()));
        QCOMPARE(job(1)["paths"].toStringList(), QStringList{"hours.md"});
        QVERIFY(!job(1)["ready"].toBool());
        QVERIFY(!QJsonDocument(QJsonObject::fromVariantMap(crew->state())).toJson().contains(key));
        crew.reset();
        for (const auto &name : {"jobs.sqlite", "offline.sqlite"})
            QVERIFY(!read(dir->filePath(name)).contains(key));
    }
    void aReportHasNoneOfYourWords() {
        begin();
        crew->hire({"codex", "claude"});
        crew->add({{"title", "MARKED title"},
                   {"goal", "MARKED goal"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md", "MARKED.md"}},
                   {"expects", QStringList{"MARKED wish"}}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        crew.reset();
        {
            office::Store store(dir->filePath("jobs.sqlite"));
            for (const auto &event :
                 {"said: MARKED", "why: MARKED", "wants: MARKED", "caught: MARKED", "held: MARKED",
                  "removed copy: MARKED", "worked with MARKED", "MARKED"})
                store.note(1, "MARKED", event);
        }
        begin();
        const auto text = crew->account("shop");
        QVERIFY2(!text.contains("MARKED") && !text.contains("hours") && !text.contains(dir->path()) &&
                     !text.contains("shop"),
                 qPrintable(text));
        for (const auto &line :
             {"Job 1: finished", "  created", "  worked with Codex", "  said something",
              "  gave a reason", "  something else", "evidence-before-completion 1: ", " seconds, "})
            QVERIFY2(text.contains(line), qPrintable(line + ("\n" + text)));
        QVERIFY(crew->account("nowhere").contains("no jobs yet"));
    }
    void aRemovedProjectIsGone() {
        begin();
        crew->hire({"codex", "claude"});
        crew->add({{"title", "MARKED"}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        QVERIFY(!crew->leave("shop"));
        QVERIFY(crew->state()["trouble"].toString().contains("still working"));
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        settle();
        QVERIFY(!crew->leave("shop"));
        QVERIFY(crew->state()["trouble"].toString().contains("isn't finished"));
        QCOMPARE(crew->state()["jobs"].toList().size(), 1);
        crew->combine();
        QTRY_VERIFY_WITH_TIMEOUT(!crew->state()["merged"].toMap().isEmpty(), 30000);
        settle();
        crew->accept();
        QCOMPARE(ending(1), int(Ending::accepted));
        const auto left = read(shop + "/hours.md");
        const int words =
            office::Store(dir->filePath("jobs.sqlite"))
                .correct({.work = 1, .project = "shop", .words = "MARKED", .commit = "one"});
        for (const auto &mark : {QString("job-1"), "correction-" + QString::number(words)})
            QCOMPARE(QProcess::execute("/usr/bin/git",
                                       {"-C", shop, "update-ref", "refs/factory/" + mark, "HEAD"}),
                     0);
        QVERIFY(!crew->leave("practice") && !crew->leave("nowhere"));
        QVERIFY2(crew->leave("shop"), qPrintable(crew->state()["trouble"].toString()));
        QCOMPARE(crew->state()["project"].toMap()["id"].toString(), office::practiceProject());
        crew.reset();
        QCOMPARE(read(shop + "/hours.md"), left);
        QProcess refs;
        refs.start("/usr/bin/git", {"-C", shop, "for-each-ref", "--format=%(refname)"});
        QVERIFY(refs.waitForFinished());
        QCOMPARE(refs.readAllStandardOutput().trimmed(), QByteArray("refs/heads/main"));
        for (const auto &name : {"jobs.sqlite", "offline.sqlite"}) {
            QVERIFY(!read(dir->filePath(name)).contains("MARKED"));
            QVERIFY(!read(dir->filePath(name)).contains(shop.toUtf8()));
        }
        QVERIFY(QDir(dir->filePath("root/jobs")).isEmpty());
        begin();
        QVERIFY(crew->state()["project"].toMap()["id"].toString() != "shop");
    }
    void evidenceStaysInItsProject() {
        const auto cafe = QFileInfo(dir->path()).canonicalFilePath() + "/cafe";
        QVERIFY(Workspaces::sample(cafe, "README.md", "Mine\n"));
        {
            office::Store db(dir->filePath("offline.sqlite"));
            db.enroll({"cafe", "Cafe", cafe, false});
            policy::Draft draft;
            for (int id = 0; id <= int(Id::review); ++id)
                draft[Id(id)] = {Mode::off, Check::none};
            draft[Id::comments] = {Mode::require, Check::independent};
            QVERIFY(db.activate("cafe", 0, draft, "Start"));
            policy::Draft other;
            other[Id::tests] = {Mode::guide, Check::none};
            other[Id::comments] = {Mode::off, Check::none};
            QVERIFY(db.activate("shop", 1, other, "Opposite"));
        }
        begin();
        const QVariantMap same{
            {"title", "Same"}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}, {"maker", "codex"}};
        for (const auto &where : {"shop", "cafe"}) {
            crew->choose(where);
            crew->hire({"codex"});
            crew->add(same);
        }
        crew->choose("shop");
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        const auto mine = job(1)["proof"];
        QVERIFY(!rule(1, Id::evidence).isEmpty() && rule(1, Id::comments).isEmpty());
        QCOMPARE(part(1, Id::evidence)["result"].toInt(), int(Result::pass));
        crew->choose("cafe");
        QCOMPARE(phase(2), int(Phase::queued));
        QVERIFY(part(2, Id::comments).value("result", int(Result::missing)).toInt() !=
                int(Result::pass));
        crew->combine();
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(job(2)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        QCOMPARE(part(2, Id::comments)["result"].toInt(), int(Result::pass));
        QVERIFY(rule(2, Id::evidence).isEmpty());
        crew->settle(2, int(Id::comments), 0, false);
        crew->choose("shop");
        QCOMPARE(job(1)["proof"], mine);
        QVERIFY(job(1)["ready"].toBool());
        crew->combine();
        QCOMPARE(crew->state()["merged"].toMap()["jobs"].toList(), QVariantList{1});
    }
    void lostRulesProveNothing() {
        const auto rules = dir->filePath("offline.sqlite");
        const auto kept = dir->filePath("kept.sqlite");
        begin();
        crew->hire({"codex", "claude"});
        crew.reset();
        QVERIFY(QFile::copy(rules, kept));
        QCOMPARE(office::Store(rules).revision("shop"), 1);
        policy::Draft newer;
        newer[Id::tests] = {Mode::off, Check::none};
        QVERIFY(office::Store(rules).activate("shop", 1, newer, "Again"));
        begin();
        crew->add({{"title", "One"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}},
                   {"expects", QStringList{"Hours are listed"}}});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        settle();
        QCOMPARE(job(1)["revision"].toInt(), 2);
        crew.reset();
        QVERIFY(QFile::remove(rules) && QFile::rename(kept, rules));
        begin();
        QCOMPARE(crew->state()["jobs"].toList().size(), 1);
        QVERIFY(!job(1)["ready"].toBool());
        QCOMPARE(standing(1), QString("ruleless"));
        QCOMPARE(job(1)["verdict"].toInt(), int(policy::Verdict::unverified));
        QVERIFY(!job(1)["story"].toList().isEmpty() && job(1)["proof"].toList().isEmpty());
        QVERIFY(!crew->accept());
        crew->combine();
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        crew->check(1);
        QCOMPARE(standing(1), QString("ruleless"));
        crew->redo(1, "Say it shorter");
        QVERIFY(trouble().contains("add it again"));
        QCOMPARE(job(1)["revision"].toInt(), 2);
        QCOMPARE(read(shop + "/hours.md"), QByteArray("missing"));
        crew->drop(1);
        QCOMPARE(job(1)["ending"].toInt(), int(Ending::dropped));
    }
    void aJobCanComeBack() {
        const QStringList team{"codex", "claude", "relay"};
        install("relay");
        for (const auto &id : {"codex", "claude"}) {
            write(tool(id), read(tool(id)).replace("$here/work", QByteArray("$here/work-") + id));
            splice(id, "ask=$(cat)\n",
                   QByteArray("printf '%s\\n%s\\n' \"$*\" \"$ask\" > \"$here/told-") + id + "\"\n");
        }
        work("limit");
        begin({}, team);
        crew->hire(team);
        crew->add({{"title", "One"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}},
                   {"expects", QStringList{"Hours are listed"}},
                   {"maker", "codex"}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(phase(1), int(Phase::paused), 30000);
        const auto first = read(dir->filePath("told-codex"));
        QVERIFY(first.contains("Hours are listed"));
        crew->shift(1, "claude");
        QCOMPARE(phase(1), int(Phase::running));
        QTRY_COMPARE_WITH_TIMEOUT(phase(1), int(Phase::paused), 30000);
        QVERIFY(read(dir->filePath("told-claude")).contains("Hours are listed"));
        const int revision = job(1)["revision"].toInt();
        work("write");
        QVERIFY(QFile::remove(dir->filePath("told-codex")));
        begin({}, team);
        crew->shift(1, "codex");
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        QCOMPARE(job(1)["maker"], QVariant("Codex"));
        QCOMPARE(job(1)["critic"], QVariant("Relay"));
        QCOMPARE(job(1)["apart"], QVariant(true));
        QCOMPARE(job(1)["revision"].toInt(), revision);
        QVERIFY(job(1)["ready"].toBool());
        const auto last = read(dir->filePath("told-codex"));
        QVERIFY2(last.contains("Hours are listed") && !last.contains("resume") &&
                     !last.contains("--continue") && !last.contains("limit"),
                 last);
    }
    void nobodyWhoTouchedItReviews() {
        const QStringList team{"codex", "claude", "relay"};
        install("relay");
        write(tool("codex"), read(tool("codex")).replace("$here/work", "$here/work-codex"));
        work("write", "limit");
        splice("claude", "ask=$(cat)\n",
               "case \"$ask\" in *\"You are one bot\"*) echo More > extra.md ;; esac\n");
        begin({}, team);
        crew->hire(team);
        crew->add({{"title", "One"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}},
                   {"expects", QStringList{"Hours are listed"}},
                   {"maker", "codex"}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(phase(1), int(Phase::paused), 30000);
        crew->hand(1, "Bo");
        crew->shift(1, "claude");
        const auto fair = [&] {
            const auto found = part(1, Id::evidence);
            return found["who"] == "Cleo" && job(1)["critic"] == "Relay" && job(1)["apart"].toBool() &&
                   found["result"].toInt() == int(Result::pass);
        };
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"].toInt(), int(Phase::ended), 30000);
        settle();
        QCOMPARE(standing(1), QString("strayed"));
        QVERIFY(fair());
        crew->widen(1);
        settle();
        QCOMPARE(job(1)["paths"].toStringList(), (QStringList{"hours.md", "extra.md"}));
        QVERIFY(fair() && job(1)["ready"].toBool());
        write(job(1)["folder"].toString() + "/extra.md", "Changed\n");
        crew->check(1);
        settle();
        QVERIFY(fair());
        begin({}, team);
        crew->check(1);
        settle();
        QVERIFY(fair());
        QVERIFY(events(1).contains("worked with Codex") &&
                events(1).contains("worked with Claude Code"));
        for (const auto &line : job(1)["story"].toList())
            if (line.toMap()["event"].toString().startsWith("checked"))
                QCOMPARE(line.toMap()["who"], QVariant("Cleo"));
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
