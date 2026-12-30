#include "bench.hpp"
#include <QProcess>
class ProjectsTest final : public Bench {
    Q_OBJECT
    QString rulebook() const {
        return dir->filePath("offline.sqlite");
    }
    QString source(const QString &name) const {
        return QFileInfo(dir->path()).canonicalFilePath() + "/" + name;
    }
    void begin(const QString &pause = "0") {
        crew.reset();
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {pause}}, rulebook());
    }
    void enroll(const QString &id, bool rules = true, const policy::Draft &draft = {}) {
        QVERIFY(Workspaces::sample(source(id), "README.md", "Mine\n"));
        office::Store db(rulebook());
        db.enroll({id, id.toUpper(), source(id), false});
        if (rules)
            QVERIFY(
                db.activate(id, 0, draft, "Start",
                            R"({"behavior":{"kind":"npm","target":"test","label":"npm run test"}})"));
    }
    QByteArray git(const QString &name, const QStringList &args) const {
        QProcess p;
        p.start("/usr/bin/git", QStringList{"-C", source(name)} + args);
        p.waitForFinished();
        return p.readAllStandardOutput();
    }
    QVariantMap here() const {
        return crew->state()["project"].toMap();
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
    }
    void cleanup() {
        crew.reset();
    }
    void ignoreFileIsAllowed() {
        bool ok = false;
        QCOMPARE(tidyPaths({".gitignore"}, ok), QStringList{".gitignore"});
        QVERIFY(ok);
        for (const auto &name : {".git", ".git/config", ".GIT/hooks", ".gitmodules", ".gitattributes",
                                 ".gitignore/x", "a/.git/config"}) {
            tidyPaths({name}, ok);
            QVERIFY2(!ok, name);
        }
    }
    void deletionsAreNamed() {
        const auto from = source("small");
        QVERIFY(Workspaces::sample(from, "README.md", "Mine\n"));
        const Workspaces spaces(dir->filePath("spaces"));
        Space made;
        QCOMPARE(spaces.prepare(from, "job-1", made), Refusal::none);
        QVERIFY(QFile::remove(made.tree + "/README.md"));
        write(made.tree + "/new.md", "Hi\n");
        QCOMPARE(spaces.commit(made, "Swap"), Refusal::none);
        const auto files = spaces.changed(made);
        QVERIFY(files);
        QCOMPARE(files->size(), 2);
        for (const auto &file : spaces.added(made, *files)) {
            QCOMPARE(file.deleted, file.file == "README.md");
            QCOMPARE(file.lines.empty(), file.deleted);
            QCOMPARE(file.removed.size(), size_t(file.deleted));
        }
    }
    void removedLinesAreShown() {
        const auto from = source("small");
        QVERIFY(Workspaces::sample(from, "app.py", "def open():\n    check_password()\n    show()\n"));
        write(from + "/.env", "NAME=one\n");
        write(from + "/config.py", "a = 1\nkey = \"github_pat_" + QByteArray(30, 'a') + "\"\n");
        write(from + "/my-password.txt", "hunter2\n");
        write(from + "/long.txt", QByteArray("line\n").repeated(500));
        git("small", {"add", "--all", "--force"});
        git("small", {"-c", "user.name=a", "-c", "user.email=a@b", "commit", "-qm", "More"});
        const Workspaces spaces(dir->filePath("spaces"));
        Space made;
        QCOMPARE(spaces.prepare(from, "job-1", made), Refusal::none);
        write(made.tree + "/app.py", "def open():\n    show()\n");
        for (const auto *name : {"/.env", "/config.py", "/long.txt", "/my-password.txt"})
            QVERIFY(QFile::remove(made.tree + name));
        std::map<QString, Added> seen;
        for (const auto &file : spaces.added(made, *spaces.changed(made)))
            seen[file.file] = file;
        QCOMPARE(seen["app.py"].removed,
                 (std::vector<std::pair<int, QString>>{{2, "    check_password()"}}));
        QVERIFY(seen["app.py"].lines.empty() && !seen["app.py"].partial);
        QVERIFY(seen[".env"].removed.empty() && seen[".env"].partial);
        QCOMPARE(seen["config.py"].removed, (std::vector<std::pair<int, QString>>{{1, "a = 1"}}));
        QVERIFY(seen["config.py"].partial);
        QCOMPARE(seen["long.txt"].removed.size(), size_t(400));
        QVERIFY(seen["long.txt"].partial);
        QVERIFY(seen["my-password.txt"].removed.empty() && seen["my-password.txt"].partial);
        const auto change = reviewTask({}, {seen["app.py"]})["change"].toArray()[0].toObject();
        QCOMPARE(change["removed"].toArray()[0][u"text"].toString(), "    check_password()");
    }
    void samplesAreNotOffered() {
        {
            office::Store db(rulebook());
            db.enroll({"sample-help", "Help", "sample:help", false});
        }
        enroll("shop");
        begin();
        QCOMPARE(crew->state()["projects"].toList().size(), 2);
        QCOMPARE(here()["real"], QVariant(false));
        crew->choose("sample-help");
        QCOMPARE(here()["real"], QVariant(false));
        crew->choose("shop");
        QCOMPARE(here()["name"], QVariant("SHOP"));
        QVERIFY(here()["real"].toBool() && here()["ruled"].toBool());
        crew->addPractice();
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        begin();
        QCOMPARE(here()["id"], QVariant("shop"));
    }
    void yourFilesNeverChange() {
        enroll("shop", true, {{Id::tests, {Mode::off, Check::none}}});
        begin();
        crew->choose("shop");
        const auto head = git("shop", {"rev-parse", "HEAD"});
        add("Write hours", "Say when", "Ada", {"hours.md"}, {"It says when"});
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("warned"));
        QVERIFY(job(1)["folder"].toString().contains("/root/jobs/"));
        crew->combine();
        const auto merged = crew->state()["merged"].toMap();
        QCOMPARE(merged["check"].toInt(), 0);
        crew->accept();
        QVERIFY(trouble().contains("pretend"));
        QCOMPARE(crew->state()["merged"].toMap(), merged);
        QCOMPARE(git("shop", {"rev-parse", "HEAD"}), head);
        QVERIFY(git("shop", {"status", "--porcelain"}).isEmpty());
        QVERIFY(!QFileInfo::exists(source("shop") + "/hours.md"));
        crew->choose("sample-practice");
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        begin();
        crew->choose("shop");
        QCOMPARE(crew->state()["merged"].toMap()["fingerprint"], merged["fingerprint"]);
    }
    void testsThatDidNotRunNeverPass() {
        enroll("shop");
        begin();
        crew->choose("shop");
        add("Write hours", "Say when", "Ada", {"hours.md"}, {"It says when"});
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("untested"));
        QCOMPARE(rule(1, Id::tests)["result"].toInt(), int(Result::unsupported));
        QCOMPARE(crew->state()["complete"].toInt(), 0);
        crew->combine();
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
    }
    void projectsNeedTheirRules() {
        enroll("shop", false);
        enroll("blog");
        {
            office::Store db(rulebook());
            db.readOnly("blog", true);
        }
        begin();
        for (const auto &name : {"shop", "blog"}) {
            crew->choose(name);
            QVERIFY(!here()["ruled"].toBool());
            add("Hours", "", "Ada", {"hours.md"});
            crew->start();
            QVERIFY(trouble().contains("rules"));
            QCOMPARE(crew->state()["running"].toInt(), 0);
        }
        {
            office::Store db(rulebook());
            db.readOnly("blog", false);
        }
        crew->look();
        QVERIFY(here()["ruled"].toBool());
        crew->start();
        QCOMPARE(crew->state()["running"].toInt(), 1);
        settle();
    }
    void projectsKeepToThemselves() {
        enroll("shop", true, {{Id::tests, {Mode::off, Check::none}}});
        begin("300");
        add("Same", "", "Ada", {"same.md"});
        crew->propose("write a card", {});
        QTRY_VERIFY(!crew->state()["plan"].toMap()["thinking"].toBool());
        crew->choose("shop");
        QVERIFY(!crew->state()["plan"].toMap().contains("goal"));
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        add("Same", "", "Bo", {"same.md"});
        QCOMPARE(job(2)["hold"].toInt(), 0);
        crew->start();
        QCOMPARE(phase(2), int(Phase::running));
        crew->choose("sample-practice");
        QCOMPARE(phase(1), int(Phase::queued));
        QCOMPARE(crew->state()["running"].toInt(), 0);
        QCOMPARE(crew->state()["elsewhere"].toInt(), 1);
        QCOMPARE(crew->state()["plan"].toMap()["goal"], QVariant("write a card"));
        crew->start();
        QCOMPARE(phase(1), int(Phase::running));
        crew->ask();
        QTRY_VERIFY(!crew->state()["update"].toMap()["thinking"].toBool());
        QTRY_VERIFY(crew->state()["elsewhere"].toInt() == 0);
        settle();
        QCOMPARE(job(1)["revision"].toInt(), 2);
        crew->choose("shop");
        QCOMPARE(job(2)["revision"].toInt(), 1);
        QCOMPARE(standing(2), QString("warned"));
        crew->combine();
        QCOMPARE(crew->state()["merged"].toMap()["jobs"].toList(), QVariantList{2});
    }
    void unsavedWorkIsLeftAlone() {
        enroll("shop");
        write(source("shop") + "/notes.txt", "mine");
        QVERIFY(QDir().mkpath(source("bare")));
        {
            office::Store db(rulebook());
            db.enroll({"bare", "Bare", source("bare"), false});
            QVERIFY(db.activate("bare", 0, {}, "Start", "{}"));
        }
        begin();
        crew->choose("shop");
        add("Hours", "", "Ada", {"hours.md"});
        crew->start();
        QVERIFY(trouble().contains("unsaved changes"));
        QCOMPARE(phase(1), int(Phase::queued));
        QCOMPARE(read(source("shop") + "/notes.txt"), QByteArray("mine"));
        crew->choose("bare");
        QVERIFY(trouble().isEmpty());
        add("Hours", "", "Ada", {"hours.md"});
        crew->start();
        QVERIFY(trouble().contains("git project"));
        QVERIFY(QDir(source("bare")).isEmpty());
    }
};
QTEST_GUILESS_MAIN(ProjectsTest)
#include "projects.moc"
