#include "workspace.hpp"
#include <QProcess>
#include <QTcpServer>
#include <QtTest>
using namespace live;
class WorkspaceTest final : public QObject {
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> dir;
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
    static void write(const QString &path, const QByteArray &text) {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }
    static QByteArray read(const QString &path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("missing");
    }
    QString root() const {
        return dir->path() + "/spaces";
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        repo = QFileInfo(dir->path()).canonicalFilePath() + "/my repo";
        QVERIFY(QDir().mkpath(repo));
        git(repo, {"init", "-q", "-b", "main"});
        write(repo + "/shared.txt", "original\n");
        write(repo + "/.gitignore", "build\n");
        git(repo, {"add", "."});
        git(repo, {"commit", "-q", "-m", "first"});
    }
    void changesAreReadLineByLine() {
        write(repo + "/shared.txt", "a\nb\nc\nd\ne\nf\ng\nh\ni\nj\n");
        write(repo + "/old.txt", "bye\n");
        git(repo, {"add", "."});
        git(repo, {"commit", "-q", "-m", "more"});
        const Workspaces all(root());
        Space one;
        QCOMPARE(all.prepare(repo, "one", one), Refusal::none);
        write(one.tree + "/shared.txt", "a\nB\nc\nd\ne\nf\ng\nh\ni\nJ\n");
        QVERIFY(QFile::remove(one.tree + "/old.txt"));
        write(one.tree + "/new file.txt", "x\ny\n");
        write(one.tree + "/logo.png", QByteArray("\x89PNG\0\xff", 6));
        write(one.tree + "/keys.js", "const k = 'sk-ant-api03-" + QByteArray(90, 'a') + "'\n");
        write(one.tree + "/empty.txt", "");
        const auto pages = all.pages(one.tree, one.base);
        QVERIFY(pages);
        QStringList names;
        for (const auto &page : *pages)
            names.append(page.file);
        QCOMPARE(names, (QStringList{"empty.txt", "keys.js", "logo.png", "new file.txt", "old.txt",
                                     "shared.txt"}));
        QVERIFY((*pages)[0].made && (*pages)[0].lines.empty() && !(*pages)[0].unreadable);
        QVERIFY(!(*pages)[1].lines[0].text.contains("sk-ant"));
        QVERIFY((*pages)[2].unreadable);
        QCOMPARE((*pages)[3].lines[1], (Line{'+', 0, 2, "y"}));
        QVERIFY((*pages)[4].gone);
        QCOMPARE((*pages)[4].lines[0], (Line{'-', 1, 0, "bye"}));
        const auto &last = (*pages)[5];
        QCOMPARE(last.added, 2);
        QCOMPARE(last.removed, 2);
        QCOMPARE(last.lines[1], (Line{'-', 2, 0, "b"}));
        QCOMPARE(last.lines[2], (Line{'+', 0, 2, "B"}));
        QVERIFY(std::ranges::find(last.lines, '~', &Line::kind) != last.lines.end());
        QCOMPARE(last.lines.back(), (Line{'+', 0, 10, "J"}));
        git(one.tree, {"add", "."});
        git(one.tree, {"commit", "-q", "-m", "work"});
        const auto later = all.pages(repo, one.base + "..." + one.branch);
        QVERIFY(later);
        QCOMPARE(later->size(), pages->size());
        QCOMPARE(later->back().lines, last.lines);
        QVERIFY(!all.pages(repo, "--output=/tmp/x") && !all.pages(repo, "nothing..here"));
    }
    void sameFileTwice() {
        const Workspaces all(root());
        Space one, two;
        QCOMPARE(all.prepare(repo, "one", one), Refusal::none);
        QCOMPARE(all.prepare(repo, "two", two), Refusal::none);
        QVERIFY(one.tree != two.tree && one.data != two.data && one.port != two.port);
        write(one.tree + "/shared.txt", "from one\n");
        write(two.tree + "/shared.txt", "from two\n");
        QCOMPARE(read(repo + "/shared.txt"), QByteArray("original\n"));
        QCOMPARE(git(repo, {"status", "--porcelain"}), QString());
        QCOMPARE(git(repo, {"branch", "--show-current"}), QString("main"));
        QCOMPARE(*all.changed(one), QStringList{"shared.txt"});
        QVERIFY(all.fingerprint(one) != all.fingerprint(two));
        QCOMPARE(all.release(one), Refusal::leftovers);
        QCOMPARE(read(one.tree + "/shared.txt"), QByteArray("from one\n"));
        git(two.tree, {"checkout", "-q", "--", "shared.txt"});
        QCOMPARE(all.release(two), Refusal::none);
        QVERIFY(!QFileInfo::exists(two.tree));
        QCOMPARE(read(one.tree + "/shared.txt"), QByteArray("from one\n"));
        QCOMPARE(Workspaces(root()).find("one"), std::optional(one));
    }
    void undoesOnlyWhatOneMergeBrought_data() {
        QTest::addColumn<QString>("way");
        QTest::addColumn<QStringList>("files");
        QTest::newRow("merged") << "merge" << QStringList{"a.txt", "shared.txt"};
        QTest::newRow("squashed") << "squash" << QStringList{"a.txt", "shared.txt"};
        QTest::newRow("one by one") << "rebase" << QStringList{};
    }
    void undoesOnlyWhatOneMergeBrought() {
        QFETCH(QString, way);
        QFETCH(QStringList, files);
        const Workspaces all(root());
        git(repo, {"checkout", "-q", "-b", "work"});
        write(repo + "/a.txt", "new\n");
        git(repo, {"add", "."});
        git(repo, {"commit", "-qm", "one"});
        write(repo + "/shared.txt", "changed\n");
        git(repo, {"commit", "-qam", "two"});
        const auto sent = git(repo, {"rev-parse", "HEAD"});
        git(repo, {"checkout", "-q", "main"});
        QVERIFY(QDir().mkpath(repo + "/.factory/features"));
        write(repo + "/.factory/features/old.md", "# Old\n");
        write(repo + "/before.txt", "elsewhere\n");
        git(repo, {"add", "."});
        git(repo, {"commit", "-qm", "elsewhere"});
        if (way == "merge")
            git(repo, {"merge", "-q", "--no-ff", "-m", "joined", "work"});
        else if (way == "squash") {
            git(repo, {"merge", "-q", "--squash", "work"});
            git(repo, {"commit", "-qm", "joined"});
        } else
            git(repo, {"cherry-pick", "main..work"});
        const auto commit = git(repo, {"rev-parse", "HEAD"});
        QCOMPARE(all.brought(repo, commit, sent), files);
        QCOMPARE(all.brought(repo, "nothing", sent), QStringList{});
        if (files.isEmpty())
            return;
        write(repo + "/later.txt", "later\n");
        git(repo, {"add", "."});
        git(repo, {"commit", "-qm", "later"});
        QCOMPARE(all.reversible(repo, commit), Refusal::none);
        QCOMPARE(git(repo, {"status", "--porcelain"}), QString());
        Space space;
        QCOMPARE(all.prepare(repo, "undo", space), Refusal::none);
        QCOMPARE(all.reverse(space, commit), Refusal::none);
        QCOMPARE(read(space.tree + "/shared.txt"), QByteArray("original\n"));
        QVERIFY(!QFile::exists(space.tree + "/a.txt"));
        const auto undone = git(space.tree, {"rev-parse", "HEAD"});
        QVERIFY(!all.restored(repo, commit, undone));
        QVERIFY(!all.restored(repo, commit, "nothing"));
        git(repo, {"checkout", "-q", "-b", "exact", commit});
        git(repo, QStringList{"revert", "--no-edit"} +
                      (way == "merge" ? QStringList{"-m", "1"} : QStringList{}) + QStringList{commit});
        QVERIFY(all.restored(repo, commit, "exact"));
        write(repo + "/.factory/features/new.md", "# New\n");
        git(repo, {"add", "."});
        git(repo, {"commit", "-qm", "tried"});
        QVERIFY(all.restored(repo, commit, "exact"));
        write(repo + "/.factory/features/old.md", "# Changed\n");
        git(repo, {"commit", "-qam", "guide"});
        QVERIFY(!all.restored(repo, commit, "exact"));
        git(repo, {"revert", "--no-edit", "HEAD"});
        QVERIFY(all.restored(repo, commit, "exact"));
        write(repo + "/before.txt", "different\n");
        git(repo, {"commit", "-qam", "more"});
        QVERIFY(!all.restored(repo, commit, "exact"));
        git(repo, {"checkout", "-q", "main"});
        QVERIFY(QFile::exists(space.tree + "/before.txt") && QFile::exists(space.tree + "/later.txt"));
        write(repo + "/shared.txt", "later still\n");
        QCOMPARE(all.reversible(repo, commit), Refusal::unsaved);
        git(repo, {"commit", "-qam", "again"});
        QCOMPARE(all.reversible(repo, commit), Refusal::conflict);
        Space late;
        QCOMPARE(all.prepare(repo, "late", late), Refusal::none);
        QCOMPARE(all.reverse(late, commit), Refusal::conflict);
        QCOMPARE(git(late.tree, {"status", "--porcelain"}), QString());
        QCOMPARE(read(late.tree + "/shared.txt"), QByteArray("later still\n"));
        QCOMPARE(all.reversible(repo, QString(40, QChar(48))), Refusal::moved);
    }
    void finderFilesDontCount() {
        const Workspaces all(root());
        Space space;
        QVERIFY(QDir().mkpath(repo + "/deep"));
        write(repo + "/.DS_Store", "one");
        write(repo + "/deep/.DS_Store", "two");
        QCOMPARE(all.prepare(repo, "one", space), Refusal::none);
        write(repo + "/deep/mine.DS_Store", "mine");
        QCOMPARE(all.prepare(repo, "two", space), Refusal::unsaved);
    }
    void refusesUnsavedBase() {
        const Workspaces all(root());
        Space space;
        write(repo + "/notes.txt", "mine");
        QCOMPARE(all.prepare(repo, "one", space), Refusal::unsaved);
        QVERIFY(QFile::remove(repo + "/notes.txt"));
        write(repo + "/shared.txt", "mine");
        QCOMPARE(all.prepare(repo, "one", space), Refusal::unsaved);
        QCOMPARE(read(repo + "/shared.txt"), QByteArray("mine"));
        QVERIFY(git(repo, {"branch", "--list", "factory/*"}).isEmpty());
        QVERIFY(space.tree.isEmpty());
    }
    void refusesBadInput() {
        const Workspaces all(root());
        Space space;
        for (const auto &id : {"", "../out", "a/b", "-f", "UPPER", "a b", "a\n"})
            QCOMPARE(all.prepare(repo, id, space), Refusal::badName);
        QVERIFY(QDir().mkpath(repo + "/build"));
        QCOMPARE(all.prepare(repo + "/build", "one", space), Refusal::notRepository);
        QCOMPARE(all.prepare(dir->path(), "one", space), Refusal::notRepository);
        QCOMPARE(all.prepare("/nowhere", "one", space), Refusal::notRepository);
        QCOMPARE(all.prepare(repo, "one", space), Refusal::none);
        QCOMPARE(all.prepare(repo, "one", space), Refusal::taken);
        git(repo, {"branch", "factory/two"});
        QCOMPARE(all.prepare(repo, "two", space), Refusal::taken);
    }
    void keepsEverythingUnfinished_data() {
        QTest::addColumn<QString>("file");
        QTest::newRow("new file") << "tree/new.txt";
        QTest::newRow("ignored file") << "tree/build";
        QTest::newRow("private data") << "data/.cache";
    }
    void keepsEverythingUnfinished() {
        QFETCH(QString, file);
        const Workspaces all(root());
        Space space;
        QCOMPARE(all.prepare(repo, "one", space), Refusal::none);
        const auto path = QFileInfo(space.tree).path() + "/" + file;
        write(path, "work");
        QCOMPARE(all.release(space), Refusal::leftovers);
        QCOMPARE(read(path), QByteArray("work"));
    }
    void committedWorkSurvivesRelease() {
        const Workspaces all(root());
        Space space;
        QCOMPARE(all.prepare(repo, "one", space), Refusal::none);
        write(space.tree + "/shared.txt", "better\n");
        const auto dirty = all.fingerprint(space);
        git(space.tree, {"commit", "-qam", "improve"});
        QCOMPARE(all.fingerprint(space), dirty);
        QCOMPARE(*all.changed(space), QStringList{"shared.txt"});
        QCOMPARE(all.release(space), Refusal::none);
        QCOMPARE(git(repo, {"show", "factory/one:shared.txt"}), QString("better"));
    }
    void combinesAndAccepts() {
        const Workspaces all(root());
        Space one, two, rival, both;
        QStringList clash;
        QCOMPARE(all.prepare(repo, "one", one), Refusal::none);
        QCOMPARE(all.prepare(repo, "two", two), Refusal::none);
        QCOMPARE(all.prepare(repo, "rival", rival), Refusal::none);
        write(one.tree + "/shared.txt", "from one\n");
        write(two.tree + "/new.txt", "from two\n");
        write(rival.tree + "/shared.txt", "from rival\n");
        QCOMPARE(all.combine(repo, "both", {one, two}, both, clash), Refusal::unsaved);
        for (const auto &space : {one, two, rival})
            QCOMPARE(all.commit(space, "work"), Refusal::none);
        QCOMPARE(all.commit(one, "nothing new"), Refusal::none);
        QCOMPARE(all.combine(repo, "both", {one, two, rival}, both, clash), Refusal::conflict);
        QCOMPARE(clash, QStringList{"shared.txt"});
        QVERIFY(!all.find("both"));
        QCOMPARE(read(rival.tree + "/shared.txt"), QByteArray("from rival\n"));
        QCOMPARE(all.combine(repo, "both", {one, two}, both, clash), Refusal::none);
        QCOMPARE(*all.changed(both), (QStringList{"new.txt", "shared.txt"}));
        QCOMPARE(read(repo + "/shared.txt"), QByteArray("original\n"));
        write(repo + "/mine.txt", "mine");
        QCOMPARE(all.accept(both), Refusal::unsaved);
        QVERIFY(QFile::remove(repo + "/mine.txt"));
        QCOMPARE(all.accept(both), Refusal::none);
        QCOMPARE(read(repo + "/shared.txt"), QByteArray("from one\n"));
        QCOMPARE(all.accept(both), Refusal::moved);
        QCOMPARE(git(repo, {"log", "-1", "--format=%ae"}), QString("factory@localhost"));
    }
    void onlyReleasesItsOwn() {
        const Workspaces all(root());
        const auto other = dir->path() + "/other";
        git(repo, {"worktree", "add", "-q", "-b", "mine", other});
        Space space;
        QCOMPARE(all.prepare(repo, "one", space), Refusal::none);
        auto forged = space;
        forged.tree = other;
        QCOMPARE(all.release(forged), Refusal::notOurs);
        QCOMPARE(all.release({}), Refusal::notOurs);
        git(space.tree, {"checkout", "-q", "-b", "elsewhere"});
        QCOMPARE(all.release(space), Refusal::notOurs);
        QVERIFY(QFileInfo::exists(other + "/shared.txt"));
        QVERIFY(QFileInfo::exists(space.tree + "/shared.txt"));
    }
    void fingerprintNoticesEverything() {
        const Workspaces all(root());
        Space space;
        QCOMPARE(all.prepare(repo, "one", space), Refusal::none);
        QStringList seen{all.fingerprint(space)};
        const auto fresh = [&] {
            const auto now = all.fingerprint(space);
            const bool different = !now.isEmpty() && !seen.contains(now);
            seen.append(now);
            return different;
        };
        write(space.tree + "/new.txt", "a");
        QVERIFY(fresh());
        write(space.tree + "/new.txt", "b");
        QVERIFY(fresh());
        QVERIFY(QFile::rename(space.tree + "/new.txt", space.tree + "/moved.txt"));
        QVERIFY(fresh());
        QVERIFY(QFile::setPermissions(space.tree + "/moved.txt",
                                      QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(fresh());
        QVERIFY(QFile::remove(space.tree + "/shared.txt"));
        QVERIFY(fresh());
        QCOMPARE(all.fingerprint(space), seen.last());
    }
    void neverRunsRepositoryHooks() {
        const auto hook = repo + "/.git/hooks/post-checkout";
        QVERIFY(QDir().mkpath(repo + "/.git/hooks"));
        write(hook, "#!/bin/sh\ntouch \"" + dir->path().toUtf8() + "/ran\"\n");
        QVERIFY(QFile::setPermissions(hook, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        const Workspaces all(root());
        Space space;
        QCOMPARE(all.prepare(repo, "one", space), Refusal::none);
        QVERIFY(!QFileInfo::exists(dir->path() + "/ran"));
    }
    void skipsBusyPorts() {
        const Workspaces all(root());
        Space first, second;
        QCOMPARE(all.prepare(repo, "one", first), Refusal::none);
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost, static_cast<quint16>(first.port + 10)) ||
                server.serverError() == QAbstractSocket::AddressInUseError);
        QCOMPARE(all.prepare(repo, "two", second), Refusal::none);
        QVERIFY(second.port > first.port + 10);
    }
};
QTEST_GUILESS_MAIN(WorkspaceTest)
#include "workspace.moc"
