#include "bench.hpp"
#include "brief.hpp"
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
    QVariantMap inbox() const {
        return crew->state()["inbox"].toMap();
    }
    QStringList needs() const {
        QStringList all;
        for (const auto &one : inbox()["needs"].toList()) {
            const auto need = one.toMap();
            all.append(need["project"].toString() + " " + need["kind"].toString() + " " +
                       need["title"].toString());
        }
        return all;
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
    void namesAreFound_data() {
        QTest::addColumn<QString>("line");
        QTest::addColumn<QString>("name");
        const auto row = [](const char *line, const char *name) {
            QTest::newRow(line) << QString(line) << QString(name);
        };
        row("def total(items):", "total");
        row("    async def fetch_all(self):", "fetch_all");
        row("export default function Card({ a }) {", "Card");
        row("export const price = (a) => a * 2", "price");
        row("  render(props) {", "render");
        row("int Shop::x() {", "");
        row("static int freePort(int wanted) {", "freePort");
        row("TAX = 0.2", "TAX");
        row("exports.sum = sum", "sum");
        row("class Basket:", "Basket");
        row("  if (ready(a)) {", "");
        row("  return total(items)", "");
        row("  total(items);", "");
        row("a == b", "");
        row("", "");
    }
    void namesAreFound() {
        QFETCH(QString, line);
        QFETCH(QString, name);
        QCOMPARE(defines(line), name);
    }
    void reviewersSeeWhatElseUsesIt() {
        const auto from = source("small");
        QVERIFY(Workspaces::sample(
            from, "price.py",
            "def total(items):\n    return sum(items)\n\n\ndef spare():\n    return 1\n"));
        write(from + "/shop.py", "from price import total\n\nprint(total([1]))\nsubtotal = 2\n");
        write(from + "/old.py", "print(spare())\n");
        write(from + "/both.py", "total([2])\ntotal([3])\n");
        write(from + "/token.txt", "total\n");
        write(from + "/leaky.py", "total(\"github_pat_" + QByteArray(30, 'a') + "\")\n");
        git("small", {"add", "--all", "--force"});
        git("small", {"-c", "user.name=a", "-c", "user.email=a@b", "commit", "-qm", "More"});
        const Workspaces spaces(dir->filePath("spaces"));
        Space made;
        QCOMPARE(spaces.prepare(from, "job-1", made), Refusal::none);
        write(made.tree + "/price.py",
              "def total(items):\n    return max(items)\n\n\ndef spare():\n    return 1\n");
        write(made.tree + "/both.py", "total([2])\ntotal([4])\n");
        QCOMPARE(spaces.commit(made, "Swap"), Refusal::none);
        const auto change = spaces.added(made, *spaces.changed(made));
        const auto uses = spaces.uses(made, change);
        QCOMPARE(uses, (std::vector<Use>{{"total", "both.py", 1, "total([2])"},
                                         {"total", "shop.py", 1, "from price import total"},
                                         {"total", "shop.py", 3, "print(total([1]))"}}));
        const auto task = reviewTask({}, change, {}, uses);
        QCOMPARE(task["elsewhere"].toArray().size(), 3);
        QVERIFY(brief(task)->prompt.contains("print(total([1]))"));
        QVERIFY(!reviewTask({}, change).contains("elsewhere"));
        QVERIFY(!brief(reviewTask({}, change))->prompt.contains("were not changed, but"));
        write(made.tree + "/shop.py", "from price import total\n\n# see old.py and leaky.py\n");
        write(made.tree + "/token.txt", "total old.py\n");
        QCOMPARE(spaces.commit(made, "More"), Refusal::none);
        const auto later = spaces.added(made, *spaces.changed(made));
        QStringList seen;
        for (const auto &[file, text] : spaces.around(made, later, spaces.uses(made, later)))
            seen.append(file);
        seen.sort();
        QCOMPARE(seen, (QStringList{"both.py", "old.py", "price.py", "shop.py"}));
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
        QCOMPARE(standing(1), QString("done"));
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
        QCOMPARE(standing(2), QString("done"));
        crew->combine();
        QCOMPARE(crew->state()["merged"].toMap()["jobs"].toList(), QVariantList{2});
    }
    void decisionsComeFromEveryProject() {
        const policy::Draft easy{{Id::tests, {Mode::off, Check::none}}};
        enroll("shop", true, easy);
        enroll("cafe", true, easy);
        begin("300");
        crew->choose("shop");
        QVERIFY(needs().isEmpty());
        crew->choose("sample-practice");
        crew->addPractice();
        QVERIFY(!crew->state()["jobs"].toList().isEmpty());
        QVERIFY(needs().isEmpty());
        QVERIFY(inbox()["moving"].toList().isEmpty());
        crew->choose("shop");
        add("Hours", "", "Ada", {"hours.md"});
        crew->start();
        crew->choose("cafe");
        const auto moving = inbox()["moving"].toList();
        QCOMPARE(moving.size(), 1);
        QCOMPARE(moving[0].toMap()["project"].toString(), QString("shop"));
        QCOMPARE(moving[0].toMap()["stage"].toInt(), 0);
        crew->propose("write a card", {});
        QVERIFY(!inbox()["free"].toBool());
        QTRY_VERIFY(!crew->state()["plan"].toMap()["thinking"].toBool());
        QTRY_VERIFY(inbox()["moving"].toList().isEmpty());
        QCOMPARE(needs(), (QStringList{"cafe plan write a card", "shop ready Hours"}));
        crew->choose("shop");
        QCOMPARE(needs(), (QStringList{"cafe plan write a card", "shop ready Hours"}));
        crew->combine();
        QCOMPARE(needs().last(), QString("shop combined Hours"));
        crew->choose("cafe");
        QCOMPARE(needs().last(), QString("shop combined Hours"));
        crew->dismiss();
        QCOMPARE(needs(), QStringList{"shop combined Hours"});
        begin();
        QCOMPARE(needs(), QStringList{"shop combined Hours"});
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
