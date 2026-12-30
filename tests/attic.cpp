#include "bench.hpp"
#include <QProcess>
class AtticTest final : public Bench {
    Q_OBJECT
    QString repo;
    static QString git(const QString &folder, const QStringList &args) {
        QProcess p;
        p.start("/usr/bin/git",
                QStringList{"-C", folder, "-c", "user.name=Test", "-c",
                            "user.email=test@example.invalid", "-c", "commit.gpgsign=false"} +
                    args);
        p.waitForFinished();
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    }
    Workspaces shed() const {
        return Workspaces(dir->path() + "/spaces");
    }
    std::vector<Copy> all() const {
        return shed().copies(repo, [](const QString &) { return true; }).value();
    }
    Copy only(const QString &id) const {
        const auto found = shed().copies(repo, [&](const QString &one) { return one == id; }).value();
        return found.size() == 1 ? found[0] : Copy{};
    }
    Space make(const QString &id, const QString &file = {}, const QByteArray &text = "work\n") const {
        Space space;
        if (shed().prepare(repo, id, space) == Refusal::none && !file.isEmpty()) {
            write(space.tree + "/" + file, text);
            if (shed().commit(space, id) != Refusal::none)
                return {};
        }
        return space;
    }
    QStringList branches() const {
        return git(repo, {"for-each-ref", "--format=%(refname:short)", "refs/heads"})
            .split('\n', Qt::SkipEmptyParts);
    }
    QVariantMap copies() const {
        return crew->state()["copies"].toMap();
    }
    void run() {
        crew->start();
        settle();
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        repo = QFileInfo(dir->path()).canonicalFilePath() + "/my repo";
        QVERIFY(Workspaces::sample(repo, "README.md", "Mine\n"));
        write(repo + "/.gitignore", "build\n.env\n");
        git(repo, {"add", "."});
        git(repo, {"commit", "-q", "-m", "ignore"});
    }
    void cleanup() {
        crew.reset();
    }
    void mergedAndCleanIsSafe() {
        const auto space = make("one", "a.md");
        QVERIFY(!only("one").safe() && !only("one").kept);
        QCOMPARE(only("one").files, QStringList{"a.md"});
        git(repo, {"merge", "-q", "--ff-only", "factory/one"});
        const auto copy = only("one");
        QVERIFY(copy.safe() && copy.folder && copy.bytes > 0);
        QCOMPARE(shed().purge(repo, copy), Refusal::none);
        QVERIFY(!QFileInfo::exists(space.tree) && !shed().find("one"));
        QCOMPARE(branches(), QStringList{"main"});
        QCOMPARE(read(repo + "/a.md"), QByteArray("work\n"));
        QVERIFY(all().empty());
    }
    void leftoversAreNamed() {
        const auto space = make("one", "a.md");
        git(repo, {"merge", "-q", "--ff-only", "factory/one"});
        write(space.tree + "/.DS_Store", "finder");
        QVERIFY(only("one").safe());
        write(space.tree + "/notes.md", "unsaved");
        QCOMPARE(only("one").unsaved, QStringList{"notes.md"});
        QVERIFY(!only("one").safe());
        QVERIFY(QFile::remove(space.tree + "/notes.md"));
        QVERIFY(QDir().mkpath(space.tree + "/build/deep"));
        write(space.tree + "/build/deep/x", "x");
        write(space.tree + "/.env", "x");
        write(space.data + "/cache", "x");
        QCOMPARE(only("one").extras, (QStringList{".env", "build/", "cache"}));
        QVERIFY(!only("one").safe());
        const auto copy = only("one");
        QCOMPARE(shed().purge(repo, copy), Refusal::none);
        QVERIFY(!QFileInfo::exists(QFileInfo(space.tree).path()));
    }
    void changedSinceYouLookedIsKept() {
        const auto space = make("one", "a.md");
        const auto seen = only("one");
        write(space.tree + "/late.md", "late");
        QCOMPARE(shed().purge(repo, seen), Refusal::moved);
        const auto again = only("one");
        QCOMPARE(shed().commit(space, "more"), Refusal::none);
        QCOMPARE(shed().purge(repo, again), Refusal::moved);
        QCOMPARE(read(space.tree + "/late.md"), QByteArray("late"));
        QVERIFY(branches().contains("factory/one"));
    }
    void linksNeverLeadOutside() {
        const auto space = make("one", "a.md");
        const auto precious = dir->path() + "/precious";
        QVERIFY(QDir().mkpath(precious));
        write(precious + "/keep.txt", "keep");
        QVERIFY(QFile::link(precious, space.tree + "/door"));
        QVERIFY(QFile::link(precious, space.data + "/door"));
        QCOMPARE(shed().purge(repo, only("one")), Refusal::none);
        QCOMPARE(read(precious + "/keep.txt"), QByteArray("keep"));
        const auto two = make("two", "b.md");
        QVERIFY(QDir(two.data).removeRecursively());
        QVERIFY(QFile::link(precious, two.data));
        QVERIFY(only("two").stuck && !only("two").safe());
        QCOMPARE(shed().purge(repo, only("two")), Refusal::notOurs);
        QCOMPARE(read(precious + "/keep.txt"), QByteArray("keep"));
        QVERIFY(QFileInfo::exists(two.tree + "/b.md"));
    }
    void movedCopiesAreLeftAlone() {
        const auto space = make("one", "a.md");
        git(space.tree, {"checkout", "-q", "-b", "mine"});
        QVERIFY(only("one").stuck);
        QCOMPARE(shed().purge(repo, only("one")), Refusal::notOurs);
        QVERIFY(QFileInfo::exists(space.tree + "/a.md"));
        QVERIFY(branches().contains("factory/one") && branches().contains("mine"));
    }
    void branchOpenElsewhereIsKept() {
        const auto space = make("one", "a.md");
        QCOMPARE(shed().release(space), Refusal::none);
        QVERIFY(!only("one").folder && only("one").bytes == 0);
        git(repo, {"worktree", "add", "-q", dir->path() + "/mine", "factory/one"});
        QCOMPARE(shed().purge(repo, only("one")), Refusal::failed);
        QVERIFY(branches().contains("factory/one"));
        QVERIFY(QFileInfo::exists(dir->path() + "/mine/a.md"));
    }
    void onlyYourOwnBranchCounts() {
        make("one", "a.md");
        git(repo, {"merge", "-q", "--ff-only", "factory/one"});
        QVERIFY(only("one").safe());
        git(repo, {"checkout", "-q", "--detach"});
        QVERIFY(!only("one").safe());
        git(repo, {"checkout", "-q", "main"});
        git(repo, {"reset", "-q", "--hard", "HEAD~1"});
        QVERIFY(!only("one").safe());
    }
    void puttingTogetherAddsNothingNew() {
        const auto one = make("one", "a.md");
        const auto two = make("two", "b.md");
        Space both;
        QStringList clash;
        QCOMPARE(shed().combine(repo, "together-1", {one, two}, both, clash), Refusal::none);
        QVERIFY(only("together-1").safe());
        write(both.tree + "/c.md", "by hand");
        QCOMPARE(shed().commit(both, "by hand"), Refusal::none);
        QVERIFY(!only("together-1").safe());
        git(both.tree, {"reset", "-q", "--hard", "HEAD~1"});
        QVERIFY(only("together-1").safe());
        QCOMPARE(shed().purge(repo, only("one")), Refusal::none);
        QVERIFY(!only("together-1").safe());
    }
    void unreadableProjectsRemoveNothing() {
        make("one", "a.md");
        QVERIFY(!shed().copies(dir->path() + "/gone", [](const QString &) { return true; }));
        QCOMPARE(shed().purge(dir->path() + "/gone", only("one")), Refusal::failed);
        QVERIFY(QDir(repo + "/.git").rename("HEAD", "HEAD-away"));
        QVERIFY(!shed().copies(repo, [](const QString &) { return true; }));
        QVERIFY(QDir(repo + "/.git").rename("HEAD-away", "HEAD"));
        QVERIFY(branches().contains("factory/one"));
    }
    void wholeStory() {
        open();
        repo = home("");
        repo.chop(1);
        git(repo, {"branch", "factory/mine"});
        git(repo, {"branch", "factory/together-99"});
        QCOMPARE(copies()["old"].toInt(), 0);
        add("Keep", "", "Ada", {"keep.md"});
        add("Skip", "", "Bo", {"skip.md"});
        add("Wait", "", "Cleo", {"wait.md"});
        run();
        crew->drop(2);
        crew->browse();
        QCOMPARE(copies()["old"].toInt(), 1);
        QCOMPARE(copies()["safe"].toInt(), 0);
        QCOMPARE(copies()["asks"].toList().size(), 1);
        const auto ask = copies()["asks"].toList()[0].toMap();
        QCOMPARE(ask["title"], QVariant("Skip"));
        QVERIFY(ask["about"].toString().contains("skip.md"));
        crew->combine();
        crew->accept();
        QCOMPARE(ending(1), int(Ending::accepted));
        crew->browse();
        const int before = int(branches().size());
        QVERIFY(copies()["safe"].toInt() >= 2);
        crew->clear();
        QVERIFY2(trouble().isEmpty(), qPrintable(trouble()));
        QCOMPARE(copies()["safe"].toInt(), 0);
        QVERIFY(branches().size() < before);
        QVERIFY(branches().contains("factory/mine") && branches().contains("factory/together-99"));
        QVERIFY(branches().contains("factory/job-2") && !branches().contains("factory/job-1"));
        QCOMPARE(copies()["old"].toInt(), 1);
        crew->discard("job-2", "wrong");
        QVERIFY(!trouble().isEmpty() && branches().contains("factory/job-2"));
        crew->discard("job-3", "wrong");
        crew->discard("mine", only("mine").seal);
        QVERIFY(branches().contains("factory/mine"));
        const auto last = copies()["asks"].toList()[0].toMap();
        crew->discard("job-2", last["seal"].toString());
        QVERIFY2(trouble().isEmpty(), qPrintable(trouble()));
        QVERIFY(!branches().contains("factory/job-2"));
        QCOMPARE(job(2)["copy"], QVariant(false));
        QCOMPARE(copies()["old"].toInt(), 0);
        QVERIFY(QFileInfo::exists(home("keep.md")) && !QFileInfo::exists(home("skip.md")));
        open();
        QCOMPARE(copies()["old"].toInt(), 0);
    }
    void openJobsAreNeverListed() {
        open();
        repo = home("");
        repo.chop(1);
        add("One", "", "Ada", {"one.md"});
        add("Two", "", "Bo", {"two.md"});
        run();
        crew->browse();
        QVERIFY(copies()["asks"].toList().isEmpty() && copies()["safe"].toInt() == 0);
        crew->combine();
        crew->browse();
        QVERIFY(copies()["asks"].toList().isEmpty() && copies()["safe"].toInt() == 0);
        crew->clear();
        QCOMPARE(branches().filter("factory/").size(), 3);
        crew->accept();
        QCOMPARE(ending(1), int(Ending::accepted));
    }
    void branchesYouDeletedAreForgotten() {
        open();
        repo = home("");
        repo.chop(1);
        add("One", "", "Ada", {"one.md"});
        run();
        crew->combine();
        crew->accept();
        QCOMPARE(copies()["old"].toInt(), 1);
        git(repo, {"branch", "-D", "factory/job-1"});
        crew->browse();
        QCOMPARE(copies()["old"].toInt(), 0);
    }
};
QTEST_GUILESS_MAIN(AtticTest)
#include "attic.moc"
