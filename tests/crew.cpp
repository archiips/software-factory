#include "bench.hpp"
#include <QProcess>
class CrewTest final : public Bench {
    Q_OBJECT
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        open();
    }
    void cleanup() {
        crew.reset();
    }
    void wholeStory() {
        crew->addPractice();
        crew->addPractice();
        QCOMPARE(crew->state()["jobs"].toList().size(), 5);
        QCOMPARE(job(3)["behind"], QVariant("Write the welcome note"));
        QCOMPARE(job(5)["hold"], QVariant(int(office::Hold::limit)));
        crew->start();
        QCOMPARE(phase(1), int(Phase::running));
        QCOMPARE(phase(2), int(Phase::running));
        QCOMPARE(phase(3), int(Phase::queued));
        settle();
        for (int id : {1, 2, 3, 4, 5})
            QCOMPARE(ending(id), int(Ending::finished));
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(standing(2), QString("strayed"));
        QCOMPARE(standing(4), QString("asking"));
        QCOMPARE(standing(5), QString("broken"));
        QCOMPARE(job(1)["verdict"], QVariant(int(Verdict::verified)));
        QCOMPARE(job(2)["strays"].toStringList(), QStringList{"README.md"});
        QVERIFY(!job(2)["ready"].toBool());
        QCOMPARE(read(home("welcome.md")), QByteArray("missing"));
        crew->combine();
        QCOMPARE(crew->state()["clash"].toStringList(), QStringList{"welcome.md"});
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        crew->drop(3);
        crew->drop(5);
        crew->settle(4, int(Id::evidence), 1, true);
        QCOMPARE(standing(4), QString("done"));
        crew->widen(2);
        QVERIFY(job(2)["ready"].toBool());
        crew->combine();
        const auto merged = crew->state()["merged"].toMap();
        QCOMPARE(merged["files"].toStringList(),
                 (QStringList{"README.md", "hours.md", "posts/first.md", "welcome.md"}));
        QCOMPARE(read(home("welcome.md")), QByteArray("missing"));
        open();
        QCOMPARE(crew->state()["merged"].toMap()["files"].toStringList(),
                 merged["files"].toStringList());
        const auto left = [&] {
            return QDir(dir->filePath("root/jobs")).entryList({"together-*"}, QDir::Dirs);
        };
        crew->combine();
        QCOMPARE(left(), QStringList{crew->state()["merged"].toMap()["space"].toString()});
        crew->accept();
        QVERIFY(left().isEmpty());
        QVERIFY2(trouble().isEmpty(), qPrintable(trouble()));
        QVERIFY(read(home("welcome.md")).startsWith("# Write the welcome note"));
        QCOMPARE(ending(1), int(Ending::accepted));
        QCOMPARE(ending(3), int(Ending::dropped));
        QVERIFY(job(1)["folder"].toString().isEmpty());
        QVERIFY(!job(3)["folder"].toString().isEmpty());
        crew->addPractice();
        QCOMPARE(crew->state()["jobs"].toList().size(), 10);
    }
    void pauseTouchesOneJob() {
        open("20000");
        add("One", "Say one", "Ada", {"one.md"});
        add("Two", "Say two", "Bo", {"two.md"});
        crew->start();
        QTRY_VERIFY(!job(1)["steps"].toStringList().isEmpty() &&
                    !job(2)["steps"].toStringList().isEmpty());
        crew->hand(1, "Cleo");
        QCOMPARE(job(1)["owner"], QVariant("Ada"));
        crew->pause(1);
        QTRY_COMPARE(phase(1), int(Phase::paused));
        QCOMPARE(phase(2), int(Phase::running));
        add("Again", "Say one again", "Bo", {"one.md"});
        QCOMPARE(phase(3), int(Phase::queued));
        crew->hand(1, "Cleo");
        QCOMPARE(job(1)["owner"], QVariant("Cleo"));
        const int revision = job(1)["revision"].toInt();
        office::Store(dir->filePath("jobs.sqlite")).activate("sample-practice", 2, {});
        crew.reset();
        open("0");
        QCOMPARE(phase(1), int(Phase::paused));
        QCOMPARE(phase(2), int(Phase::paused));
        crew->resume(2);
        crew->resume(1);
        QTRY_COMPARE(ending(1), int(Ending::finished));
        QTRY_COMPARE(ending(2), int(Ending::finished));
        QCOMPARE(job(1)["contributors"].toStringList(), (QStringList{"Ada", "Cleo"}));
        QCOMPARE(job(1)["revision"], QVariant(revision));
        settle();
    }
    void closingMidJobIsNotSuccess() {
        open("600");
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        QTRY_VERIFY(!job(1)["steps"].toStringList().isEmpty());
        open();
        QCOMPARE(phase(1), int(Phase::paused));
        QCOMPARE(ending(1), int(Ending::stopped));
        QVERIFY(job(1)["verdict"].toInt() != int(Verdict::verified));
        QCOMPARE(crew->state()["running"], QVariant(0));
        crew->resume(1);
        settle();
        QCOMPARE(job(1)["verdict"], QVariant(int(Verdict::verified)));
    }
    void keepsTheMacAwakeOnlyWhileBusy() {
        const auto held = [] {
            QProcess pmset;
            pmset.start("/usr/bin/pmset", {"-g", "assertions"});
            pmset.waitForFinished(20000);
            const auto mine = "pid " + QByteArray::number(QCoreApplication::applicationPid()) + "(";
            for (const auto &line : pmset.readAllStandardOutput().split('\n'))
                if (line.contains(mine) && line.contains("PreventUserIdleSystemSleep") &&
                    line.contains("Software Factory"))
                    return true;
            return false;
        };
        open("600");
        QVERIFY(!held());
        add("One", "Say one", "Ada", {"one.md"});
        QVERIFY(!held());
        crew->start();
        QVERIFY(crew->state()["awake"].toBool());
        QVERIFY(held());
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["checking"].toInt(), 1, 20000);
        QVERIFY(held());
        settle();
        QVERIFY(!crew->state()["awake"].toBool());
        QVERIFY(!held());
        crew->propose("say two", {});
        QVERIFY(held());
        crew->dismiss();
        QVERIFY(!held());
        add("Two", "Say two", "Ada", {"two.md"});
        crew->start();
        QVERIFY(held());
        crew->halt();
        QVERIFY(!held());
    }
    void sleepPausesAndSaysWhy() {
        open("600");
        add("One", "Say one", "Ada", {"one.md"});
        add("Two", "Say two", "Bo", {"two.md"});
        add("Three", "Reword one", "Cleo", {"one.md"});
        crew->start();
        QTRY_VERIFY(!job(1)["steps"].toStringList().isEmpty());
        crew->pause(2);
        crew->doze();
        QCOMPARE(crew->state()["running"], QVariant(0));
        QCOMPARE(crew->state()["awake"], QVariant(false));
        QCOMPARE(crew->state()["flowing"], QVariant(false));
        QCOMPARE(crew->state()["held"], QVariant(1));
        QVERIFY(trouble().contains("went to sleep"));
        QCOMPARE(job(1)["why"], QVariant("The Mac went to sleep."));
        QCOMPARE(standing(1), QString("held"));
        QCOMPARE(standing(2), QString("paused"));
        QCOMPARE(phase(3), int(Phase::queued));
        QTest::qWait(1500);
        QCOMPARE(crew->state()["running"], QVariant(0));
        open();
        QCOMPARE(job(1)["why"], QVariant("The Mac went to sleep."));
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(standing(2), QString("paused"));
        QCOMPARE(standing(3), QString("done"));
    }
    void wakingCarriesOn() {
        open("600");
        add("One", "Say one", "Ada", {"one.md"});
        add("Two", "Say two", "Bo", {"two.md"});
        crew->start();
        QTRY_VERIFY(!job(1)["steps"].toStringList().isEmpty());
        crew->pause(2);
        crew->doze();
        QCOMPARE(standing(1), QString("held"));
        crew->wake();
        QCOMPARE(trouble(), QString());
        settle();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(standing(2), QString("paused"));
        crew->wake();
        QCOMPARE(crew->state()["running"], QVariant(0));
    }
    void wakingFinishesTheCheck() {
        open("600");
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["checking"].toInt(), 1, 20000);
        crew->doze();
        QCOMPARE(standing(1), QString("unchecked"));
        crew->wake();
        settle();
        QCOMPARE(standing(1), QString("done"));
    }
    void sleepCutsChecksAndPlansShort() {
        open("600");
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["checking"].toInt(), 1, 20000);
        crew->propose("say two", {});
        crew->doze();
        QCOMPARE(crew->state()["checking"], QVariant(0));
        QCOMPARE(standing(1), QString("unchecked"));
        QVERIFY(!job(1)["ready"].toBool());
        const auto plan = crew->state()["plan"].toMap();
        QCOMPARE(plan["thinking"], QVariant(false));
        QCOMPARE(plan["goal"], QVariant("say two"));
        QVERIFY(plan["trouble"].toString().contains("went to sleep"));
        crew->check(1);
        settle();
        QCOMPARE(standing(1), QString("done"));
        crew->doze();
        QCOMPARE(trouble(), QString());
    }
    void slowBotsArePausedWithAReason() {
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {"5000"}, true, 700});
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        settle();
        QCOMPARE(phase(1), int(Phase::paused));
        QCOMPARE(job(1)["why"], QVariant("It took too long, so it was paused."));
    }
    void crashIsUnknown() {
        add("One", "Say one", "Ada", {"one.md"});
        {
            office::Store db(dir->filePath("jobs.sqlite"));
            auto w = db.works()[0];
            w.phase = Phase::running;
            w.revision = 1;
            db.save(w);
        }
        open();
        QCOMPARE(phase(1), int(Phase::paused));
        QCOMPARE(ending(1), int(Ending::unknown));
        QCOMPARE(job(1)["why"], QVariant("The app closed before it finished."));
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("done"));
    }
    void failureIsNeverReady() {
        add("Hard one", "Try, then give up", "Ada", {"one.md"});
        crew->start();
        settle();
        QCOMPARE(ending(1), int(Ending::failed));
        QVERIFY(!job(1)["ready"].toBool());
        crew->combine();
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
    }
    void laterEditsNeedANewCheck() {
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        settle();
        write(job(1)["folder"].toString() + "/one.md", "edited later\n");
        crew->combine();
        QVERIFY(trouble().contains("changed after"));
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        QCOMPARE(standing(1), QString("checking"));
        settle();
        QCOMPARE(standing(1), QString("done"));
        crew->combine();
        const auto tree =
            dir->filePath("root/jobs/" + crew->state()["merged"].toMap()["space"].toString() + "/tree");
        QCOMPARE(read(tree + "/one.md"), QByteArray("edited later\n"));
        write(tree + "/one.md", "sneaky\n");
        crew->accept();
        QVERIFY(trouble().contains("changed after"));
        QCOMPARE(read(home("one.md")), QByteArray("missing"));
        QCOMPARE(read(tree + "/one.md"), QByteArray("sneaky\n"));
    }
    void newRulesNeedANewCheck() {
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        settle();
        crew->combine();
        office::Store(dir->filePath("jobs.sqlite")).activate("sample-practice", 2, {});
        crew->accept();
        QVERIFY(trouble().contains("rules changed"));
        QCOMPARE(read(home("one.md")), QByteArray("missing"));
    }
    void yourOwnEditsStopIt() {
        write(home("mine.txt"), "mine");
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        QVERIFY(trouble().contains("unsaved"));
        QCOMPARE(phase(1), int(Phase::queued));
        QCOMPARE(read(home("mine.txt")), QByteArray("mine"));
    }
    void atMostThreeAtOnce() {
        open("300");
        for (const auto &name : {"a", "b", "c", "d"})
            add(name, "Write", "Ada", {QString(name) + ".md"});
        for (int wrong : {0, -1, 5})
            crew->allow(wrong);
        QCOMPARE(crew->state()["limit"], QVariant(3));
        crew->allow(1);
        crew->start();
        QCOMPARE(crew->state()["running"], QVariant(1));
        crew->allow(3);
        QCOMPARE(crew->state()["running"], QVariant(3));
        crew->allow(1);
        QCOMPARE(crew->state()["running"], QVariant(3));
        QCOMPARE(phase(4), int(Phase::queued));
        open();
        QCOMPARE(crew->state()["limit"], QVariant(3));
    }
    void widenWaitsForOthers() {
        add("Hours", "Write them and tidy up", "Ada", {"hours.md"});
        crew->start();
        settle();
        QCOMPARE(job(1)["strays"].toStringList(), QStringList{"README.md"});
        open("500");
        QCOMPARE(job(1)["strays"].toStringList(), QStringList{"README.md"});
        add("Readme", "Rewrite it", "Bo", {"readme.md"});
        crew->start();
        QCOMPARE(phase(2), int(Phase::running));
        crew->widen(1);
        QVERIFY(trouble().contains("right now"));
        QCOMPARE(job(1)["paths"].toStringList(), QStringList{"hours.md"});
        crew->pause(2);
        QTRY_COMPARE(phase(2), int(Phase::paused));
        crew->widen(1);
        QVERIFY(trouble().contains("right now"));
        crew->drop(2);
        crew->widen(1);
        QVERIFY(job(1)["ready"].toBool());
    }
    void badJobs() {
        for (const auto &path : {"../out", "/etc/hosts", ".git/config", ".GIT/config", "a/.git/config",
                                 "", " ", "a/../../b"}) {
            add("Bad", "", "Ada", {path});
            QVERIFY(!trouble().isEmpty());
        }
        add(" ", "", "Ada", {"a.md"});
        add("Bad", "", "Mallory", {"a.md"});
        add("Bad", "", "Ada", {});
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        for (int id : {0, -1, 99}) {
            crew->pause(id);
            crew->resume(id);
            crew->hand(id, "Bo");
            crew->widen(id);
            crew->drop(id);
            crew->check(id);
            crew->settle(id, 0, 0, true);
            crew->tick(id, 0, true);
            crew->redo(id);
        }
        crew->accept();
    }
    void missingAgent() {
        crew = std::make_unique<Crew>(dir->filePath("jobs.sqlite"), dir->filePath("root"),
                                      Runtime{"/nowhere/agent"});
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        settle();
        QCOMPARE(phase(1), int(Phase::paused));
        QCOMPARE(ending(1), int(Ending::unknown));
    }
    void facade() {
        crew.reset();
        {
            Jobs jobs(dir->filePath("jobs.sqlite"), dir->filePath("root"),
                      {QCoreApplication::applicationDirPath() + "/practice_agent", {"300"}});
            jobs.addPractice();
            jobs.start();
            QTRY_COMPARE(jobs.state()["running"].toInt(), 3);
            QTRY_VERIFY(!jobs.busy());
            QSignalSpy told(&jobs, &Jobs::told);
            for (const auto &place : {dir->path(), dir->path(), dir->filePath("nowhere")})
                jobs.tell("practice", place);
            QTRY_COMPARE(told.size(), 3);
            QCOMPARE(told[0][0].toUrl().fileName(), QString("Software Factory report.txt"));
            QCOMPARE(told[1][0].toUrl().fileName(), QString("Software Factory report 2.txt"));
            QVERIFY(told[2][0].toUrl().isEmpty());
            QVERIFY(QFileInfo(told[0][0].toUrl().toLocalFile()).size() > 0);
        }
        open();
        QCOMPARE(phase(1), int(Phase::paused));
        Jobs broken(dir->path(), dir->filePath("root"), {});
        QVERIFY(broken.state().isEmpty());
        broken.open();
        QTRY_VERIFY(!broken.state()["trouble"].toString().isEmpty());
        broken.start();
        QTRY_VERIFY(!broken.busy());
    }
};
QTEST_GUILESS_MAIN(CrewTest)
#include "crew.moc"
