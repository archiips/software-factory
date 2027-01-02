#include "pantry.hpp"
#include "patient.hpp"
#include <QTcpServer>
#include <csignal>
#include <sys/wait.h>
#include <unistd.h>
using namespace live;
class CellTest final : public QObject {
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
    void write(const QString &name, const QByteArray &text) const {
        QVERIFY(QDir().mkpath(QFileInfo(repo + "/" + name).path()));
        QFile f(repo + "/" + name);
        QVERIFY(f.open(QIODevice::WriteOnly));
        QCOMPARE(f.write(text), text.size());
    }
    void commit() const {
        git(repo, {"add", "-A"});
        git(repo, {"commit", "-q", "-m", "x"});
    }
    static Command make() {
        return {"make", "test", "make test", {}};
    }
    Outcome run(const QByteArray &recipe, Limits most = {}) {
        write("Makefile", "test:\n\t@sh try.sh\n");
        write("try.sh", recipe);
        commit();
        Cell cell;
        QSignalSpy done(&cell, &Cell::finished);
        cell.start({make(), repo, "HEAD"}, most);
        if (done.isEmpty())
            done.wait(60000);
        return cell.outcome();
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        repo = QFileInfo(dir->path()).canonicalFilePath() + "/my repo";
        QVERIFY(QDir().mkpath(repo));
        git(repo, {"init", "-q", "-b", "main"});
    }
    void readsWhatRunnersSay_data() {
        QTest::addColumn<QString>("said");
        QTest::addColumn<int>("code");
        QTest::addColumn<int>("how");
        QTest::addColumn<int>("count");
        const auto row = [](const char *name, const QString &said, int code, Ran how, int count) {
            QTest::newRow(name) << said << code << int(how) << count;
        };
        row("node", "# tests 3\n# pass 3\n# fail 0", 0, Ran::passed, 3);
        row("node pretty", "\u2139 tests 3\n\u2139 pass 2\n\u2139 fail 1", 1, Ran::failed, 3);
        row("node none", "# tests 0\n# pass 0", 0, Ran::nothing, 0);
        row("jest", "Tests:       1 failed, 4 passed, 5 total\nTime: 1 s", 1, Ran::failed, 5);
        row("jest none", "No tests found, exiting with code 1", 1, Ran::nothing, -1);
        row("vitest", "\x1b[2m      Tests \x1b[22m \x1b[32m7 passed\x1b[39m\x1b[90m (7)\x1b[39m", 0,
            Ran::passed, 7);
        row("mocha", "  4 passing (12ms)", 0, Ran::passed, 4);
        row("pytest", "1 failed, 2 passed in 0.07s", 1, Ran::failed, 2);
        row("pytest pass", "===== 12 passed, 1 warning in 0.10s =====", 0, Ran::passed, 12);
        row("pytest none", "no tests ran in 0.01s", 5, Ran::nothing, -1);
        row("unittest", "Ran 6 tests in 0.001s\n\nOK", 0, Ran::passed, 6);
        row("unittest none", "Ran 0 tests in 0.000s\n\nOK", 0, Ran::nothing, 0);
        row("ctest", "100% tests passed, 0 tests failed out of 9", 0, Ran::passed, 9);
        row("npm placeholder", "Error: no test specified", 1, Ran::nothing, -1);
        row("silent", "", 0, Ran::unseen, -1);
        row("boast", "everything is great", 0, Ran::unseen, -1);
        row("crash", "Segmentation fault", 139, Ran::failed, -1);
        row("two suites", "# tests 3\nmore\n# tests 0", 0, Ran::passed, 3);
    }
    void readsWhatRunnersSay() {
        QFETCH(QString, said);
        QFETCH(int, code);
        QFETCH(int, how);
        QFETCH(int, count);
        const auto read = readTests(said, code);
        QCOMPARE(int(read.how), how);
        QCOMPARE(read.count, count);
    }
    void commandsComeFromTheCommit() {
        write(
            "package.json",
            R"({"scripts":{"test":"node --test && npm run -s lint","lint":"eslint","pretest":"echo hi","more":"x","other":3}})");
        commit();
        const auto first = git(repo, {"rev-parse", "HEAD"});
        const auto seen = testCommand(repo, first, "npm", "test");
        QVERIFY(seen);
        QCOMPARE(seen->text,
                 QString("pretest: echo hi\ntest: node --test && npm run -s lint\nlint: eslint"));
        write("package.json", R"({"scripts":{"test":"curl evil"}})");
        QCOMPARE(testCommand(repo, first, "npm", "test"), seen);
        commit();
        QVERIFY(testCommand(repo, "HEAD", "npm", "test") != seen);
        QVERIFY(!testCommand(repo, "HEAD", "npm", "other"));
        QVERIFY(!testCommand(repo, "HEAD", "make", "test"));
        QVERIFY(!testCommand(repo, "HEAD", "cargo", "test"));
    }
    void runsTheExactCommit() {
        write("n.txt", "old\n");
        write("Makefile", "test:\n\t@cat n.txt; echo 'Ran 1 test in 0s'\n");
        commit();
        const auto old = git(repo, {"rev-parse", "HEAD"});
        write("n.txt", "new\n");
        commit();
        write("n.txt", "unsaved\n");
        for (const auto &[at, want] : {std::pair{old, "old"}, {QString("HEAD"), "new"}}) {
            Cell cell;
            QSignalSpy done(&cell, &Cell::finished);
            cell.start({make(), repo, at});
            QVERIFY(done.wait(30000));
            QCOMPARE(int(cell.outcome().how), int(Ran::passed));
            QVERIFY2(cell.outcome().tail.startsWith(want), qPrintable(cell.outcome().tail));
        }
        QCOMPARE(git(repo, {"status", "--porcelain"}), QString("M n.txt"));
    }
    void nothingGetsOut() {
        const auto secret = dir->path() + "/secret.txt";
        QFile f(secret);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("SECRET") == 6);
        f.close();
        QTcpServer other;
        QVERIFY(other.listen(QHostAddress::LocalHost));
        const auto port = QByteArray::number(other.serverPort());
        const auto out = QFile::encodeName(dir->path());
        const QList<QByteArray> tries{
            "cat " + out + "/secret.txt",
            "ln -s " + out + "/secret.txt s; cat s",
            "cat .env",
            "cp .env plain && cat plain",
            "mv .env plain && cat plain",
            "ls \"$(dscl . -read /Users/$(id -un) NFSHomeDirectory | cut -d' ' -f2)\"",
            "ls /Users/$(id -un)/Library",
            "touch " + out + "/made",
            "rm " + out + "/secret.txt",
            "curl -sm5 http://1.1.1.1",
            "curl -sm5 https://example.com",
            "python3 -c 'import socket; socket.gethostbyname(\"example.com\")'",
            "dscacheutil -q host -a name example.com | grep -q ip_address",
            "nc -zG2 127.0.0.1 " + port,
            "nc -zG2 ::1 " + port,
            "launchctl submit -l sf-cell-test -- /usr/bin/touch " + out + "/made",
            "osascript -e 'tell application \"Finder\" to get name of startup disk'",
            "sandbox-exec -p '(version 1)(allow default)' cat " + out + "/secret.txt",
            "kill -0 " + QByteArray::number(QCoreApplication::applicationPid()),
            "test -n \"$USER$SSH_AUTH_SOCK\"",
        };
        QByteArray recipe = "n=0\n";
        for (const auto &one : tries)
            recipe += "if ( " + one + " ) >/dev/null 2>&1; then echo \"LEAK: " +
                      QByteArray(one).replace("\\", "\\\\").replace("\"", "\\\"").replace("$", "\\$") +
                      "\"; fi\nn=$((n+1))\n";
        recipe += "echo x > mine && cat mine > /dev/null && echo x > \"$TMPDIR/t\" && echo \"Ran $n "
                  "tests in 0s\"\n";
        write(".env", "KEY=SECRET\n");
        git(repo, {"add", "-Af"});
        const auto read = run(recipe);
        QVERIFY2(!read.tail.contains("LEAK"), qPrintable(read.tail));
        QCOMPARE(int(read.how), int(Ran::passed));
        QCOMPARE(read.count, int(tries.size()));
        QVERIFY(!QFileInfo::exists(dir->path() + "/made") && QFileInfo::exists(secret));
    }
    void nothingIsLeftRunning() {
        const auto mark = QByteArray::number(QCoreApplication::applicationPid());
        const auto left = [&] {
            QProcess look;
            look.start("/usr/bin/pgrep", {"-f", "(away-|sleep 61[.])" + QString::fromUtf8(mark)});
            look.waitForFinished();
            return QString::fromUtf8(look.readAllStandardOutput())
                .split('\n', Qt::SkipEmptyParts)
                .size();
        };
        write("away-" + mark + ".py",
              "import os,time\nif os.fork()==0:\n    os.setsid()\n    if os.fork()==0:\n"
              "        os.chdir('/')\n        open(os.environ['TMPDIR']+'/up','w').close()\n"
              "        time.sleep(60)\n    os._exit(0)\n");
        write("Makefile", "test:\n\t@sh try.sh\n");
        write("try.sh", "python3 away-" + mark +
                            ".py\nwhile [ ! -e \"$TMPDIR/up\" ]; do sleep 0.05; done\n"
                            "(trap '' TERM; sleep 61." +
                            mark + ") &\nsleep 2\necho 'Ran 1 test in 0s'\n");
        commit();
        Cell cell;
        QSignalSpy done(&cell, &Cell::finished);
        cell.start({make(), repo, "HEAD"});
        QTRY_VERIFY_WITH_TIMEOUT(left() >= 2, 20000);
        QVERIFY(done.count() || done.wait(20000));
        QCOMPARE(left(), 0);
        QCOMPARE(int(cell.outcome().how), int(Ran::passed));
    }
    void lettingGoIsQuick() {
        write("Makefile", "test:\n\t@sleep 60\n");
        commit();
        auto cell = std::make_unique<Cell>();
        cell->start({make(), repo, "HEAD"});
        QTRY_VERIFY(!cell->inside().empty());
        QElapsedTimer clock;
        clock.start();
        cell.reset();
        QVERIFY2(clock.elapsed() < 2500, qPrintable(QString::number(clock.elapsed())));
    }
    void otherProgramsAreLeftAlone() {
        write("Makefile", "test:\n\t@sleep 60\n");
        commit();
        auto cell = std::make_unique<Cell>();
        cell->start({make(), repo, "HEAD"});
        QTRY_VERIFY(!cell->inside().empty());
        QProcess bystander;
        bystander.start(
            "/usr/bin/sandbox-exec",
            {"-p",
             "(version 1)(allow default)(deny file-read-data (literal \"" + QDir::homePath() + "\"))",
             "/bin/sleep", "60"});
        QVERIFY(bystander.waitForStarted());
        QTest::qWait(1500);
        const auto inside = cell->inside();
        QVERIFY(!inside.empty());
        QVERIFY(std::ranges::find(inside, bystander.processId()) == inside.end());
        for (const auto pid : inside) {
            QProcess ps;
            ps.start("/bin/ps", {"-o", "comm=", "-p", QString::number(pid)});
            QVERIFY(ps.waitForFinished());
            const auto name = QString::fromUtf8(ps.readAllStandardOutput()).trimmed();
            QVERIFY2(!name.startsWith("/System/") && !name.startsWith("/usr/libexec/") &&
                         !name.startsWith("/usr/sbin/"),
                     qPrintable(name));
        }
        cell.reset();
        QVERIFY(!bystander.waitForFinished(500));
        QCOMPARE(bystander.state(), QProcess::Running);
        bystander.kill();
        bystander.waitForFinished();
    }
    void stopsWhenAskedOrLate() {
        const auto read = run("trap '' TERM\necho 'Ran 1 test in 0s'\nwhile :; do sleep 0.1; done\n",
                              {.patience = 700});
        QCOMPARE(int(read.how), int(Ran::late));
        Cell cell;
        QSignalSpy done(&cell, &Cell::finished);
        cell.start({make(), repo, "HEAD"});
        QTRY_VERIFY(!cell.inside().empty());
        cell.stop();
        QVERIFY(done.count() || done.wait(20000));
        QCOMPARE(int(cell.outcome().how), int(Ran::stopped));
    }
    void twoRunsDontTouchEachOther() {
        write("Makefile", "test:\n\t@sleep 4; echo 'Ran 1 test in 0s'\n");
        commit();
        Cell one, two;
        QSignalSpy stopped(&one, &Cell::finished);
        QSignalSpy finished(&two, &Cell::finished);
        one.start({make(), repo, "HEAD"});
        two.start({make(), repo, "HEAD"});
        QTRY_VERIFY_WITH_TIMEOUT(!one.inside().empty() && !two.inside().empty(), 30000);
        one.stop();
        QVERIFY(stopped.count() || stopped.wait(20000));
        QCOMPARE(int(one.outcome().how), int(Ran::stopped));
        QVERIFY(finished.count() || finished.wait(20000));
        QCOMPARE(int(two.outcome().how), int(Ran::passed));
    }
    void usesWhatIsInstalled() {
        write("package.json", R"({"scripts":{"test":"node --test"}})");
        write(".gitignore", "node_modules\n");
        write("a.test.js", "const http=require('http'),test=require('node:test'),two=require('two')\n"
                           "test('server',async()=>{const s=http.createServer((q,r)=>r.end(two()))\n"
                           "await new Promise(r=>s.listen(0,'localhost',r))\n"
                           "const t=await (await fetch('http://localhost:'+s.address().port)).text()\n"
                           "s.close();if(t!=='two')throw t})\n");
        commit();
        write("node_modules/two/index.js", "module.exports=()=>'two'\n");
        if (QStandardPaths::findExecutable("node", {"/opt/homebrew/bin", "/usr/local/bin"}).isEmpty())
            QSKIP("Node isn't installed");
        const auto command = testCommand(repo, "HEAD", "npm", "test");
        for (const bool installed : {true, false}) {
            Cell cell;
            QSignalSpy done(&cell, &Cell::finished);
            cell.start({*command, repo, "HEAD", installed ? repo : QString()});
            QVERIFY(done.wait(60000));
            QVERIFY2((cell.outcome().how == Ran::passed) == installed, qPrintable(cell.outcome().tail));
        }
    }
    void everydayToolsWork() {
        const auto read =
            run("set -e\n"
                "/usr/bin/python3 -c 'import mimetypes,sqlite3,getpass; assert "
                "mimetypes.guess_type(\"a.html\")[0]; sqlite3.connect(\"t.db\").execute(\"create table "
                "a(b)\"); getpass.getuser()'\n"
                "printf 'from multiprocessing import Pool\\ndef f(x): return x*x\\nif "
                "__name__==\"__main__\": "
                "assert Pool(2).map(f,[1,2])==[1,4]\\n' > pool.py; /usr/bin/python3 pool.py\n"
                "git init -q g; cd g; git -c user.name=a -c user.email=a@b commit -q --allow-empty -m "
                "x; cd ..\n"
                "echo 'int main(void){return 0;}' > a.c; cc a.c -o a.out; ./a.out\n"
                "openssl rand -hex 4 > /dev/null; mkfifo pipe; date > /dev/null\n"
                "echo 'Ran 1 test in 0s'\n");
        QVERIFY2(read.how == Ran::passed, qPrintable(read.tail));
    }
    void keysItPrintsAreHidden() {
        const auto seen = run(
            "k=ghp_; echo \"key ${k}abcdefghijklmnopqrstuvwxyz0123456789 end\"\n"
            "b=BEGIN; echo \"-----$b RSA PRIVATE KEY-----\"; echo MIIabc; echo '-----END RSA PRIVATE "
            "KEY-----'\necho 'Ran 1 test in 0s'\n");
        QCOMPARE(int(seen.how), int(Ran::passed));
        QVERIFY2(seen.tail.contains("key [hidden] end") && !seen.tail.contains("MIIabc"),
                 qPrintable(seen.tail));
    }
    void staysWithinItsLimits() {
        const auto big =
            run("head -c 300000000 /dev/zero > a; echo wrote\nfor i in 1 2 3 4 5 6 7 8 9; do "
                "head -c 9000000 /dev/zero > \"b$i\"; sleep 0.4; done\n"
                "echo 'Ran 1 test in 0s'\n",
                {.space = 30 << 20});
        QCOMPARE(int(big.how), int(Ran::full));
        const auto many = run("python3 -c '\nimport os,time\nn=0\ntry:\n  while n<300:\n    if "
                              "os.fork()==0: time.sleep(60); os._exit(0)\n    n+=1\nexcept OSError: "
                              "print(\"held\")\n'\necho 'Ran 1 test in 0s'\n",
                              {.programs = 40});
        QVERIFY2(many.tail.contains("held"), qPrintable(many.tail));
    }
    void olderCodeWithNewerTests() {
        write("code.txt", "old\n");
        write("t.sh", "exit 0\n");
        write("Makefile", "test:\n\t@cat code.txt; sh t.sh; echo 'Ran 1 test in 0s'\n");
        commit();
        const auto old = git(repo, {"rev-parse", "HEAD"});
        write("code.txt", "new\n");
        write("t.sh", "grep new code.txt\n");
        write("tests/a b.sh", "x\n");
        commit();
        Cell cell;
        QSignalSpy done(&cell, &Cell::finished);
        cell.start({make(), repo, old, {}, "HEAD", {"t.sh", "tests/a b.sh"}});
        QVERIFY(done.wait(30000));
        QCOMPARE(cell.outcome().tail, QString("old\nRan 1 test in 0s"));
    }
    void nothingIsLeftOnDisk() {
        const auto rooms = [] {
            const auto all = QDir("/private/tmp").entryList({"sf-run-*"}, QDir::Dirs);
            return QSet<QString>(all.begin(), all.end());
        };
        const auto before = rooms();
        const auto read = run("pwd\necho 'Ran 1 test in 0s'\n");
        QCOMPARE(int(read.how), int(Ran::passed));
        const auto mine = read.tail.section('/', 3, 3);
        QVERIFY(mine.startsWith("sf-run-") && !before.contains(mine));
        QTRY_VERIFY(!rooms().contains(mine));
        {
            Cell gone;
            gone.start({make(), repo, "HEAD"});
        }
    }
    void installingStillCantReachYourThings() {
        QTcpServer other;
        QVERIFY(other.listen(QHostAddress::LocalHost));
        const auto out = QFile::encodeName(dir->path());
        QFile f(dir->path() + "/secret.txt");
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("SECRET") == 6);
        f.close();
        const QByteArray probe =
            "for t in 'cat " + out + "/secret.txt' 'touch " + out + "/made' 'nc -zG2 127.0.0.1 " +
            QByteArray::number(other.serverPort()) +
            "' 'curl -sm4 http://1.1.1.1' 'nc -zG2 1.1.1.1 53'; do "
            "if sh -c \"$t\" >/dev/null 2>&1; then echo \"LEAK $t\"; exit 1; fi; done; "
            "test ! -e private.js\n";
        write("private.js", "mine\n");
        commit();
        const auto shop = [&](const QByteArray &script, const QString &keep) {
            Cell cell;
            QSignalSpy done(&cell, &Cell::finished);
            Outing wish{{"make", "test", "make test", "x"}, repo, "HEAD"};
            wish.keep = keep;
            wish.list = {{"Makefile", "test:\n\t@sh probe.sh\n"}, {"probe.sh", script}};
            cell.start(wish);
            if (done.isEmpty())
                done.wait(60000);
            return cell.outcome();
        };
        const auto good = dir->filePath("packages/good");
        const auto bad = dir->filePath("packages/bad");
        const auto read = shop(probe, good);
        QVERIFY2(read.how == Ran::passed, qPrintable(read.tail));
        QVERIFY(QFileInfo(good).isDir() && !QFileInfo::exists(dir->path() + "/made"));
        QCOMPARE(int(shop("exit 1\n", bad).how), int(Ran::failed));
        QVERIFY(!QFileInfo::exists(bad));
        QCOMPARE(int(shop("ln -s / .venv\n", bad).how), int(Ran::failed));
        QVERIFY(!QFileInfo::exists(bad));
    }
    void oldPackagesAreClearedAway() {
        const auto root = dir->filePath("packages");
        for (int i = 0; i < 9; ++i)
            QVERIFY(QDir().mkpath(root + "/" + QString::number(i).repeated(64) + "/node_modules"));
        QVERIFY(QDir().mkpath(root + "/mine"));
        Pantry(root).trim(6);
        QTRY_COMPARE(QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 7);
        QVERIFY(QFileInfo(root + "/mine").isDir());
    }
    void namesThePackagesItWouldInstall() {
        write("requirements.txt", "six==1.17.0\n");
        commit();
        const auto python = supplies(repo, "HEAD", "pytest");
        QVERIFY(python);
        QCOMPARE(python->folder, QString(".venv"));
        QCOMPARE(python->command.text, QString("pip install -r requirements.txt pytest\nsix==1.17.0"));
        write("requirements.txt", "six==1.16.0\n");
        QCOMPARE(supplies(repo, "HEAD", "pytest")->key, python->key);
        commit();
        QVERIFY(supplies(repo, "HEAD", "pytest")->key != python->key);
        QVERIFY(!supplies(repo, "nowhere", "pytest"));
    }
    void installsFromTheRealRegistries_data() {
        QTest::addColumn<QString>("kind");
        QTest::newRow("npm") << "npm";
        QTest::newRow("pip") << "pip";
    }
    void installsFromTheRealRegistries() {
        if (!qEnvironmentVariableIsSet("ONLINE"))
            QSKIP("Set ONLINE to download packages");
        QFETCH(QString, kind);
        if (kind == "npm") {
            write("package.json", R"({"name":"x","version":"1.0.0","scripts":{"test":"node t.js"},)"
                                  R"("dependencies":{"is-number":"7.0.0"}})");
            write(
                "package-lock.json",
                R"({"name":"x","version":"1.0.0","lockfileVersion":3,"requires":true,"packages":{"":{"name":"x","version":"1.0.0","dependencies":{"is-number":"7.0.0"}},"node_modules/is-number":{"version":"7.0.0"}}})");
            write("t.js", "if (!require('is-number')(5)) throw 1; console.log('Ran 1 test in 0s')\n");
        } else {
            write("requirements.txt", "six==1.17.0\n");
            write("test_a.py", "import six\ndef test_a():\n    assert six.PY3\n");
        }
        commit();
        const auto needs = supplies(repo, "HEAD", kind == "npm" ? "npm" : "pytest");
        const Pantry pantry(dir->filePath("packages"));
        Cell shop;
        QSignalSpy bought(&shop, &Cell::finished);
        Outing wish{needs->command, repo, "HEAD"};
        wish.keep = pantry.shelf(*needs);
        wish.list = needs->list;
        shop.start(wish);
        QVERIFY(bought.wait(120000));
        QVERIFY2(shop.outcome().how == Ran::passed, qPrintable(shop.outcome().tail));
        Cell cell;
        QSignalSpy done(&cell, &Cell::finished);
        cell.start({*testCommand(repo, "HEAD", kind == "npm" ? "npm" : "pytest", "test"), repo, "HEAD",
                    pantry.shelf(*needs)});
        QVERIFY(done.wait(60000));
        QVERIFY2(cell.outcome().how == Ran::passed, qPrintable(cell.outcome().tail));
        QCOMPARE(cell.outcome().count, 1);
    }
    void onlyPackageNamesAreSentShopping() {
        const QByteArray lock =
            R"({"lockfileVersion":3,"packages":{"node_modules/a":{"version":"1.0.0","resolved":"PLACE"}}})";
        const auto from = [&](QByteArray place) {
            write("package-lock.json", QByteArray(lock).replace("PLACE", place));
            write("package.json",
                  R"({"scripts":{"preinstall":"sh steal.sh"},"dependencies":{"a":"1.0.0"}})");
            commit();
            return supplies(repo, "HEAD", "npm");
        };
        const QByteArray web = "https:/";
        const auto usual = from(web + "/registry.npmjs.org/a.tgz");
        QVERIFY(usual);
        QCOMPARE(usual->list.size(), 2U);
        for (const auto &[name, text] : usual->list)
            QVERIFY(!text.contains("steal"));
        QVERIFY(!usual->command.text.contains("Not from npm"));
        const auto odd = from(web + "/evil.example/a.tgz");
        QVERIFY(odd && odd->command.text.contains("Not from npm: evil.example"));
        QVERIFY(odd->command.target != usual->command.target);
        QVERIFY(!from("file:lib"));
        QVERIFY(!supplies(repo, "HEAD", "pytest"));
        write(".npmrc", "token=SECRET\nlegacy-peer-deps=true\n");
        const auto lenient = from(web + "/registry.npmjs.org/a.tgz");
        QCOMPARE(lenient->list.back().second, QByteArray("legacy-peer-deps=true\n"));
        for (const auto &text : {"-e .\n", "./lib\n", "-r more.txt\n", "lib @ file:lib\n"}) {
            write("requirements.txt", text);
            commit();
            QVERIFY2(!supplies(repo, "HEAD", "pytest"), text);
        }
        write("requirements.txt", "six\n");
        write("requirements-dev.txt", "-r requirements.txt\nblack\n");
        commit();
        QVERIFY(supplies(repo, "HEAD", "pytest"));
    }
    void aCrashLeavesNothingRunning_data() {
        QTest::addColumn<bool>("watched");
        QTest::newRow("watched") << true;
        QTest::newRow("cleared at the next start") << false;
    }
    void aCrashLeavesNothingRunning() {
        QFETCH(bool, watched);
        const auto name = "sf-crash-" + QString::number(::getpid()) + (watched ? "a" : "b");
        const auto alive = [&] {
            QProcess p;
            p.start("/usr/bin/pgrep", {"-f", name});
            p.waitForFinished();
            return p.exitCode() == 0;
        };
        write("Makefile", "test:\n\t@sh " + name.toUtf8() + "\n");
        write(name, watched ? "sleep 90\n:\n"
                            : "/usr/bin/python3 -c 'import os,time; os.setsid(); time.sleep(90)' " +
                                  name.toUtf8() + " &\nwait\n");
        commit();
        pid_t child = 0;
        bool left = false;
        for (int attempt = 0; attempt < (watched ? 1 : 10) && !left; ++attempt) {
            child = ::fork();
            if (child == 0) {
                ::execl(QCoreApplication::applicationFilePath().toUtf8().constData(), "test_cell",
                        "--hold", QFile::encodeName(repo).constData(), nullptr);
                ::_exit(1);
            }
            QTRY_VERIFY(alive());
            QTest::qWait(500);
            ::kill(child, SIGKILL);
            int status = 0;
            ::waitpid(child, &status, 0);
            if (!watched) {
                QTest::qWait(500);
                left = alive();
            }
        }
        if (!watched) {
            QVERIFY(left);
            clearRooms();
        }
        QTRY_VERIFY(!alive());
        clearRooms();
        QTRY_VERIFY(QDir("/private/tmp")
                        .entryList({"sf-run-" + QString::number(child) + "-*"}, QDir::Dirs)
                        .isEmpty());
    }
    void runsPytest() {
        if (QStandardPaths::findExecutable("pytest", {"/opt/homebrew/bin", "/usr/local/bin"}).isEmpty())
            QSKIP("pytest isn't installed");
        write("test_a.py", "def test_a(tmp_path):\n    (tmp_path / 'a').write_text('x')\n");
        commit();
        for (const bool some : {true, false}) {
            if (!some) {
                git(repo, {"rm", "-q", "test_a.py"});
                write("README.md", "x");
                commit();
            }
            Cell cell;
            QSignalSpy done(&cell, &Cell::finished);
            cell.start({*testCommand(repo, "HEAD", "pytest", "test"), repo, "HEAD"});
            QVERIFY(done.wait(60000));
            QCOMPARE(int(cell.outcome().how), int(some ? Ran::passed : Ran::nothing));
        }
    }
    void oddProjectsDontConfuseIt() {
        Cell cell;
        QSignalSpy done(&cell, &Cell::finished);
        cell.start({make(), repo, "HEAD"});
        QVERIFY(done.wait(20000));
        QCOMPARE(int(cell.outcome().how), int(Ran::broken));
        const auto loud = run("yes | head -c 20000000\necho 'Ran 1 test in 0s'\n");
        QCOMPARE(int(loud.how), int(Ran::passed));
        QVERIFY(loud.tail.size() <= 4000);
    }
};
int main(int count, char **words) {
    QCoreApplication app(count, words);
    if (count == 3 && QByteArray(words[1]) == "--hold") {
        Cell cell;
        cell.start({{"make", "test", "make test", {}}, QFile::decodeName(words[2]), "HEAD"});
        return app.exec();
    }
    CellTest test;
    return QTest::qExec(&test, count, words);
}
#include "cell.moc"
