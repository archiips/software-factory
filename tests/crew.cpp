#include "jobs.hpp"
#include <QtTest>
using namespace live;
using office::Ending;
using office::Phase;
using policy::Verdict;
class CrewTest final : public QObject {
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<Crew> crew;
    void open(const QString &pause = "0") {
        crew.reset();
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {pause}});
    }
    QVariantMap job(int id) const {
        for (const auto &j : crew->state()["jobs"].toList())
            if (j.toMap()["id"].toInt() == id)
                return j.toMap();
        return {};
    }
    int phase(int id) const {
        return job(id)["phase"].toInt();
    }
    int ending(int id) const {
        return job(id)["ending"].toInt();
    }
    QString trouble() const {
        return crew->state()["trouble"].toString();
    }
    QByteArray read(const QString &path) const {
        QFile f(path);
        return f.open(QFile::ReadOnly) ? f.readAll() : QByteArray("missing");
    }
    void write(const QString &path, const QByteArray &text) const {
        QFile f(path);
        QVERIFY(f.open(QFile::WriteOnly));
        f.write(text);
    }
    QString home(const QString &file) const {
        return dir->filePath("root/practice/" + file);
    }
    void settle() const {
        QTRY_VERIFY_WITH_TIMEOUT(crew->state()["running"].toInt() == 0, 8000);
    }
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
        QCOMPARE(crew->state()["jobs"].toList().size(), 4);
        QCOMPARE(job(3)["behind"], QVariant("Write the welcome note"));
        QCOMPARE(job(4)["hold"], QVariant(int(office::Hold::limit)));
        crew->start();
        QCOMPARE(phase(1), int(Phase::running));
        QCOMPARE(phase(2), int(Phase::running));
        QCOMPARE(phase(3), int(Phase::queued));
        settle();
        for (int id : {1, 2, 3, 4})
            QCOMPARE(ending(id), int(Ending::finished));
        QCOMPARE(job(1)["verdict"], QVariant(int(Verdict::verified)));
        QCOMPARE(job(2)["strays"].toStringList(), QStringList{"README.md"});
        QVERIFY(!job(2)["ready"].toBool());
        QCOMPARE(read(home("welcome.md")), QByteArray("missing"));
        crew->combine();
        QCOMPARE(crew->state()["clash"].toStringList(), QStringList{"welcome.md"});
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        crew->drop(3);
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
        QCOMPARE(crew->state()["jobs"].toList().size(), 8);
    }
    void pauseTouchesOneJob() {
        open("400");
        crew->add("One", "Say one", "Ada", {"one.md"});
        crew->add("Two", "Say two", "Bo", {"two.md"});
        crew->start();
        QTRY_VERIFY(!job(1)["steps"].toStringList().isEmpty() &&
                    !job(2)["steps"].toStringList().isEmpty());
        crew->hand(1, "Cleo");
        QCOMPARE(job(1)["owner"], QVariant("Ada"));
        crew->pause(1);
        QTRY_COMPARE(phase(1), int(Phase::paused));
        QCOMPARE(phase(2), int(Phase::running));
        crew->add("Again", "Say one again", "Bo", {"one.md"});
        QCOMPARE(phase(3), int(Phase::queued));
        crew->hand(1, "Cleo");
        QCOMPARE(job(1)["owner"], QVariant("Cleo"));
        const int revision = job(1)["revision"].toInt();
        office::Store(dir->filePath("jobs.sqlite")).activate("sample-practice", revision, {});
        crew->resume(1);
        QTRY_COMPARE(ending(1), int(Ending::finished));
        QTRY_COMPARE(ending(2), int(Ending::finished));
        QCOMPARE(job(1)["contributors"].toStringList(), (QStringList{"Ada", "Cleo"}));
        QCOMPARE(job(1)["revision"], QVariant(revision));
        settle();
    }
    void closingMidJobIsNotSuccess() {
        open("600");
        crew->add("One", "Say one", "Ada", {"one.md"});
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
    void crashIsUnknown() {
        crew->add("One", "Say one", "Ada", {"one.md"});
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
    }
    void failureIsNeverReady() {
        crew->add("Hard one", "Try, then give up", "Ada", {"one.md"});
        crew->start();
        settle();
        QCOMPARE(ending(1), int(Ending::failed));
        QVERIFY(!job(1)["ready"].toBool());
        crew->combine();
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
    }
    void laterEditsNeedANewCheck() {
        crew->add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        settle();
        write(job(1)["folder"].toString() + "/one.md", "edited later\n");
        crew->combine();
        QVERIFY(trouble().contains("changed after"));
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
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
        crew->add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        settle();
        crew->combine();
        office::Store(dir->filePath("jobs.sqlite")).activate("sample-practice", 1, {});
        crew->accept();
        QVERIFY(trouble().contains("rules changed"));
        QCOMPARE(read(home("one.md")), QByteArray("missing"));
    }
    void yourOwnEditsStopIt() {
        write(home("mine.txt"), "mine");
        crew->add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        QVERIFY(trouble().contains("unsaved"));
        QCOMPARE(phase(1), int(Phase::queued));
        QCOMPARE(read(home("mine.txt")), QByteArray("mine"));
    }
    void limitIsYours() {
        open("300");
        for (const auto &name : {"a", "b", "c", "d"})
            crew->add(name, "Write", "Ada", {QString(name) + ".md"});
        for (int wrong : {0, -1, 5})
            crew->allow(wrong);
        QCOMPARE(crew->state()["limit"], QVariant(2));
        crew->allow(1);
        crew->start();
        QCOMPARE(crew->state()["running"], QVariant(1));
        crew->allow(3);
        QCOMPARE(crew->state()["running"], QVariant(3));
        crew->allow(1);
        QCOMPARE(crew->state()["running"], QVariant(3));
        QCOMPARE(phase(4), int(Phase::queued));
        open();
        QCOMPARE(crew->state()["limit"], QVariant(1));
    }
    void widenWaitsForOthers() {
        crew->add("Hours", "Write them and tidy up", "Ada", {"hours.md"});
        crew->start();
        settle();
        QCOMPARE(job(1)["strays"].toStringList(), QStringList{"README.md"});
        open("500");
        QCOMPARE(job(1)["strays"].toStringList(), QStringList{"README.md"});
        crew->add("Readme", "Rewrite it", "Bo", {"readme.md"});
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
        for (const auto &path : {"../out", "/etc/hosts", ".git/config", "", " ", "a/../../b"}) {
            crew->add("Bad", "", "Ada", {path});
            QVERIFY(!trouble().isEmpty());
        }
        crew->add(" ", "", "Ada", {"a.md"});
        crew->add("Bad", "", "Mallory", {"a.md"});
        crew->add("Bad", "", "Ada", {});
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        for (int id : {0, -1, 99}) {
            crew->pause(id);
            crew->resume(id);
            crew->hand(id, "Bo");
            crew->widen(id);
            crew->drop(id);
        }
        crew->accept();
    }
    void missingAgent() {
        crew = std::make_unique<Crew>(dir->filePath("jobs.sqlite"), dir->filePath("root"),
                                      Runtime{"/nowhere/agent"});
        crew->add("One", "Say one", "Ada", {"one.md"});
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
            QTRY_COMPARE(jobs.state()["running"].toInt(), 2);
            QTRY_VERIFY(!jobs.busy());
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
