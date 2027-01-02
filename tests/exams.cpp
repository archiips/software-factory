#include "bench.hpp"
#include "brief.hpp"
#include "lessons.hpp"
#include "verdicts.hpp"
class ExamsTest final : public Bench {
    Q_OBJECT
    QString shop;
    void put(const QString &file, const QByteArray &text) const {
        QVERIFY(QDir().mkpath(QFileInfo(shop + "/" + file).path()));
        write(shop + "/" + file, text);
    }
    QByteArray git(const QStringList &args) const {
        QProcess p;
        p.start("/usr/bin/git",
                QStringList{"-C", shop, "-c", "user.name=a", "-c", "user.email=a@b"} + args);
        p.waitForFinished();
        return p.readAllStandardOutput();
    }
    void save() const {
        git({"add", "--all"});
        git({"commit", "-qm", "More"});
    }
    void bot(const QByteArray &script) const {
        write(dir->filePath("do.sh"), script);
    }
    void begin(const QByteArray &kind = "make", Mode mode = Mode::require) {
        {
            office::Store db(dir->filePath("offline.sqlite"));
            if (!db.revision("shop")) {
                db.enroll({"shop", "Shop", shop, false});
                if (kind.isEmpty())
                    QVERIFY(db.activate("shop", 0,
                                        {{Id::tests, {Mode::guide, Check::none}},
                                         {Id::rootCause, {Mode::guide, Check::none}},
                                         {Id::boundaries, {Mode::guide, Check::none}}},
                                        "Start", "{}"));
                else
                    QVERIFY(db.activate("shop", 0,
                                        {{Id::tests, {mode, Check::behavior}},
                                         {Id::rootCause, {Mode::guide, Check::none}},
                                         {Id::boundaries, {Mode::guide, Check::none}}},
                                        "Start",
                                        R"({"behavior":{"kind":")" + kind +
                                            R"(","target":"test","label":")" + kind + R"( test"}})"));
            }
        }
        write(dir->filePath("agent.py"), R"(import json, os, subprocess, sys, time
here = os.path.dirname(__file__)
task = json.loads(sys.stdin.readline())
def say(**fields):
    print(json.dumps(fields), flush=True)
if 'questions' in task:
    open(here + '/reads', 'a').write('x\n')
    while os.path.exists(here + '/slow'):
        time.sleep(0.05)
    if 'tries' in task:
        open(here + '/weighed', 'a').write(json.dumps(task) + '\n')
    for question in task['questions']:
        file = here + ('/second' if 'tries' in task else '/first')
        said = open(file).read() if os.path.exists(file) else 'met'
        if said == 'nothing':
            sys.exit(1)
        say(type='finding', key=question['key'], answer=said, note='Read it', places=[])
elif task.get('jobs'):
    open(here + '/mixes', 'a').write(json.dumps(task) + '\n')
    turn = len(open(here + '/mixes').readlines())
    if os.path.exists(here + '/mix-%d' % turn):
        say(type='tries', **json.load(open(here + '/mix-%d' % turn)))
elif task.get('ask') == 'repeats':
    open(here + '/groups', 'a').write(json.dumps(task) + '\n')
    turn = len(open(here + '/groups').readlines())
    while os.path.exists(here + '/asleep'):
        time.sleep(0.05)
    if os.path.exists(here + '/group-%d' % turn):
        say(type='repeat', **json.load(open(here + '/group-%d' % turn)))
elif task.get('ask') == 'test':
    open(here + '/asks', 'a').write(json.dumps(task) + '\n')
    turn = len(open(here + '/asks').readlines())
    if os.path.exists(here + '/say-%d' % turn):
        say(type='tries', **json.load(open(here + '/say-%d' % turn)))
elif task.get('ask') == 'models':
    say(type='model', id='one', name='One', about='', efforts=['low'])
elif task.get('ask') == 'plan':
    say(type='plan', outcome='', bounds='', questions=[], jobs=[dict(title='Improve', goal='Improve it',
        owner='Ada', paths=['code.txt'], expects=[], bug=False, model='one', effort='low', why='')])
elif 'ask' not in task:
    open(here + '/tasks', 'a').write(json.dumps(task) + '\n')
    say(type='ready')
    subprocess.run(['/bin/sh', here + '/do.sh', task['title']], stdout=subprocess.DEVNULL)
if 'ask' not in task and os.path.exists(here + '/half'):
    os.remove(here + '/half')
    say(type='summary', text='The second half is missing.')
    say(type='done', ok=False)
else:
    say(type='done', ok=True)
)");
        crew.reset();
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {"0"}},
            dir->filePath("offline.sqlite"),
            std::vector<Maker>{{"helper",
                                "Helper",
                                "Company",
                                {"/usr/bin/python3", {dir->filePath("agent.py")}, true, 60000}}});
        crew->choose("shop");
        crew->hire({"helper"});
    }
    void work(const QStringList &paths = {"code.txt"}, bool bug = false) {
        add("Improve", "Improve it", "Ada", paths, {}, bug);
        crew->start();
        settle();
    }
    int reads() const {
        const auto all = read(dir->filePath("reads"));
        return all == "missing" ? 0 : int(all.count('\n'));
    }
    QVariantMap request(int at = 0) const {
        return crew->state()["ask"].toMap()["items"].toList().value(at).toMap();
    }
    QVariantMap merged() const {
        return crew->state()["merged"].toMap();
    }
    void rest() const {
        QTRY_VERIFY_WITH_TIMEOUT(crew->state()["running"].toInt() == 0 &&
                                     crew->state()["checking"].toInt() == 0 &&
                                     crew->state()["waiting"].toInt() == 0,
                                 240000);
    }
    void agree() {
        QStringList texts;
        for (const auto &item : crew->state()["ask"].toMap()["items"].toList())
            texts.append(item.toMap()["text"].toString());
        QVERIFY(!texts.isEmpty());
        crew->permit(texts);
        rest();
    }
    int told(const QString &who, const QString &event) const {
        int times = 0;
        for (const auto &line : job(1)["story"].toList())
            times += line.toMap()["who"] == who && line.toMap()["event"] == event;
        return times;
    }
    Result tests(int id = 1) const {
        return Result(rule(id, Id::tests)["result"].toInt());
    }
    QString said(int id = 1) const {
        return part(id, Id::tests)["note"].toString();
    }
    QByteArray marker() const {
        return dir->filePath("trouble").toUtf8();
    }
    std::shared_ptr<QSet<QString>> troubled(int until) {
        const auto rooms = [] {
            const auto names =
                QDir("/private/tmp")
                    .entryList({"sf-run-" + QString::number(QCoreApplication::applicationPid()) + "-*"},
                               QDir::Dirs);
            return QSet<QString>(names.begin(), names.end());
        };
        write(dir->filePath("trouble"), "1");
        const auto tries = std::make_shared<QSet<QString>>();
        auto *look = new QTimer(crew.get());
        connect(look, &QTimer::timeout, look, [=, this, old = rooms()] {
            tries->unite(rooms() - old);
            if (tries->size() >= until)
                QFile::remove(dir->filePath("trouble"));
        });
        look->start(5);
        return tries;
    }
    void website(const QByteArray &hello = "Hello") const {
        put("code.txt", "good " + hello + "\n");
        put("app.py", "import http.server, os\n"
                      "class H(http.server.BaseHTTPRequestHandler):\n"
                      "    def log_message(self, *a): pass\n"
                      "    def do_GET(self):\n"
                      "        self.send_response(200)\n"
                      "        self.send_header('content-type', 'text/html')\n"
                      "        self.end_headers()\n"
                      "        self.wfile.write(open('code.txt','rb').read())\n"
                      "http.server.HTTPServer(('127.0.0.1', int(os.environ['PORT'])), "
                      "H).serve_forever()\n");
        put(".factory/project.json", R"({"start":"/usr/bin/python3 app.py"})");
        put(".factory/features/hello.md", "# Greeting\n\nSays hello.\n\n## Try it\n\n- open /\n- see "
                                          "\"Hello\"\n");
        save();
    }
    QVariantMap seen(int id = 1) const {
        return job(id)["tried"].toMap();
    }
    QVariantMap item(int at = 0) const {
        return seen()["items"].toList().value(at).toMap();
    }
    void answers(int round, const QByteArray &json) const {
        write(dir->filePath("say-" + QString::number(round)),
              QByteArray(json).replace('\'', '"').replace('|', "\\\""));
    }
    QVariantMap by(const QString &title) const {
        for (const auto &one : seen()["items"].toList())
            if (one.toMap()["title"] == title)
                return one.toMap();
        return {};
    }
    void promised(const QString &what) {
        add("Improve", "Improve it", "Ada", {"code.txt"}, {what});
        crew->start();
        settle();
        agree();
    }
    static bool browsing() {
        return !Browser::find().isEmpty();
    }
    QVariantMap lesson(int at = 0) const {
        return crew->state()["lessons"].toMap()["all"].toList().value(at).toMap();
    }
    QVariantList once() const {
        return crew->state()["lessons"].toMap()["once"].toList();
    }
    void groups(int turn, const QByteArray &json) const {
        write(dir->filePath("group-" + QString::number(turn)), QByteArray(json).replace('\'', '"'));
    }
    void mistaken() {
        put("tests/start.sh", "true\n");
        put("check.sh", "for t in tests/*.sh; do sh $t || exit 1; done; echo Ran 2 tests in 0s\n");
        save();
        bot("f=$1.txt\n"
            "case \"$1\" in\n"
            "Never*) cp \"$(dirname \"$0\")/check\" tests/never.sh;;\n"
            "*) if [ -e $f ]; then echo 5 euros > $f; else echo 5 > $f; fi;;\n"
            "esac\n");
        begin();
        for (const int id : {1, 2}) {
            const QString name = id == 1 ? "one" : "two";
            add(name, "Write a price", "Ada", {name + ".txt"});
            crew->start();
            settle();
            if (id == 1)
                agree();
            rest();
            QCOMPARE(standing(id), QString("done"));
            crew->redo(id, id == 1 ? "Show euros" : "Put euros on it");
            settle();
            rest();
            QCOMPARE(standing(id), QString("done"));
        }
    }
    void keepWork() {
        crew->combine();
        rest();
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(crew->accept());
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        shop = QFileInfo(dir->path()).canonicalFilePath() + "/shop";
        QVERIFY(Workspaces::sample(shop, "README.md", "Mine\n"));
        put("code.txt", "good\n");
        put("Makefile", "test:\n\t@sh check.sh\n");
        put("check.sh", "grep good code.txt && echo 'Ran 2 tests in 0s'\n");
        save();
        bot("echo good enough > code.txt\n");
    }
    void cleanup() {
        crew.reset();
    }
    void asksOnceThenRuns() {
        begin();
        work();
        QCOMPARE(standing(1), QString("permit"));
        QCOMPARE(request()["label"].toString(), QString("make test"));
        QCOMPARE(request()["text"].toString(), QString("test:\n\t@sh check.sh\n"));
        QCOMPARE(request()["before"].toString(), QString());
        QVERIFY(merged().isEmpty());
        crew->permit({"something else"});
        QCOMPARE(standing(1), QString("permit"));
        const int before = reads();
        agree();
        QCOMPARE(reads(), before);
        QCOMPARE(said(), QString("2 tests passed."));
        QCOMPARE(standing(1), QString("done"));
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QCOMPARE(merged()["tests"].toMap()["note"].toString(), QString("2 tests passed."));
        QCOMPARE(read(shop + "/code.txt"), QByteArray("good\n"));
        QVERIFY(crew->accept());
        QCOMPARE(read(shop + "/code.txt"), QByteArray("good enough\n"));
        bot("echo good again > code.txt\n");
        work();
        QVERIFY(request().isEmpty());
        QCOMPARE(tests(2), Result::pass);
    }
    void askingSurvivesARestart() {
        begin();
        work();
        const int before = reads();
        begin();
        QCOMPARE(standing(1), QString("permit"));
        QVERIFY(reads() <= before + 1);
        agree();
        QCOMPARE(standing(1), QString("done"));
        begin();
        QVERIFY(request().isEmpty());
        QCOMPARE(standing(1), QString("done"));
    }
    void aChangedCommandAsksAgain() {
        begin();
        work();
        agree();
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(crew->accept());
        bot("printf 'test:\\n\\t@echo Ran 9 tests in 0s\\n' > Makefile\n");
        work({"Makefile"});
        QCOMPARE(standing(2), QString("permit"));
        QCOMPARE(request()["before"].toString(), QString("test:\n\t@sh check.sh\n"));
        QVERIFY(request()["text"].toString().contains("Ran 9"));
        crew->drop(2);
        QVERIFY(request().isEmpty());
    }
    void failuresGoBackWithWhatHappened() {
        begin();
        office::Store(dir->filePath("jobs.sqlite")).setting("trust:shop", "yes");
        bot("echo bad > code.txt; echo x > more.txt\n");
        work({"code.txt", "more.txt"});
        agree();
        QCOMPARE(tests(), Result::fail);
        QCOMPARE(standing(1), QString("broken"));
        QCOMPARE(said(), QString("The tests failed. They passed before this job."));
        QVERIFY(merged().isEmpty());
        crew->settle(1, int(Id::tests), 0, true);
        QCOMPARE(tests(), Result::fail);
        QCOMPARE(told("The app", "sent back"), 2);
        QCOMPARE(read(dir->filePath("tasks")).trimmed().split('\n').size(), 3);
        bot("echo good again > code.txt\n");
        crew->redo(1);
        rest();
        QCOMPARE(standing(1), QString("done"));
        const auto last = read(dir->filePath("tasks")).trimmed().split('\n').last();
        QVERIFY2(last.contains("The tests failed") && last.contains("make test") &&
                     last.contains("Error 1"),
                 last);
        QCOMPARE(office::Store(dir->filePath("jobs.sqlite")).setting("trust:shop"), QString("yes"));
    }
    void oldFailuresArentBlamedOnTheJob() {
        put("code.txt", "bad\n");
        save();
        begin();
        const auto trust = [&](const QString &set = {}) {
            office::Store db(dir->filePath("jobs.sqlite"));
            if (!set.isEmpty())
                db.setting("trust:shop", set);
            return db.setting("trust:shop");
        };
        QCOMPARE(trust("yes"), QString("yes"));
        bot("echo worse > code.txt\n");
        work();
        agree();
        QCOMPARE(trust(), QString());
        QCOMPARE(tests(), Result::unsure);
        QCOMPARE(standing(1), QString("asking"));
        QVERIFY(said().contains("before this job too"));
        crew->settle(1, int(Id::tests), 0, true);
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(part(1, Id::tests)["who"].toString(), QString("You"));
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QCOMPARE(merged()["tests"].toMap()["result"].toInt(), int(Result::unsure));
        QVERIFY(crew->accept());
    }
    void aFixNeedsATestThatFailsWithoutIt() {
        put("code.txt", "good but broken\n");
        save();
        begin();
        bot("echo good > code.txt\n");
        work({"code.txt", "tests/"}, true);
        agree();
        QCOMPARE(tests(), Result::missing);
        QVERIFY(said().contains("Nothing proves this fix"));
        QCOMPARE(standing(1), QString("unchecked"));
        QVERIFY(read(dir->filePath("tasks")).contains("needs a test that fails without it"));
        bot("mkdir -p tests; echo true > tests/a.sh\n");
        crew->redo(1);
        rest();
        QVERIFY2(said().contains("passes without the fix too"), qPrintable(said()));
    }
    void aBotFixesItsOwnFailure() {
        begin();
        bot("if tail -1 '" + dir->filePath("tasks").toUtf8() +
            "' | grep -q 'tests failed'; then echo good now > code.txt; else echo bad > code.txt; fi\n");
        work();
        agree();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(told("The app", "sent back"), 1);
        QCOMPARE(told("The app", "ran the tests"), 2);
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
    }
    void aRealRegressionTestIsProof() {
        put("Makefile", "test:\n\t@sh check.sh; for t in tests/*.sh; do sh $$t || exit 1; done\n");
        put("tests/one.sh", "true\n");
        put("code.txt", "good but broken\n");
        save();
        begin();
        bot("echo good > code.txt; echo '! grep broken code.txt' > tests/two.sh\n");
        work({"code.txt", "tests/"}, true);
        agree();
        QCOMPARE(tests(), Result::pass);
        QCOMPARE(said(), QString("2 tests passed, and they fail without the fix."));
    }
    void findingNoTestsIsNotAPass() {
        put("check.sh", "echo 'Ran 0 tests in 0s'\n");
        save();
        begin();
        work();
        agree();
        QCOMPARE(tests(), Result::missing);
        QCOMPARE(said(), QString("No tests were found."));
        QCOMPARE(standing(1), QString("unchecked"));
        QVERIFY(merged().isEmpty());
        const int before = reads();
        crew->check(1);
        rest();
        QCOMPARE(reads(), before);
        QCOMPARE(tests(), Result::missing);
    }
    void silentTestsAreYourCall() {
        put("check.sh", "true\n");
        save();
        begin();
        work();
        agree();
        QCOMPARE(tests(), Result::unsure);
        QVERIFY(rule(1, Id::tests)["yours"].toBool());
        crew->settle(1, int(Id::tests), 0, false);
        QCOMPARE(standing(1), QString("broken"));
    }
    void aProjectWithoutTheCommandStaysUntested() {
        begin("npm");
        work();
        QVERIFY(request().isEmpty());
        QCOMPARE(standing(1), QString("untested"));
        QCOMPARE(said(), QString("npm test isn't in this project."));
        QVERIFY(merged().isEmpty());
    }
    void worksApartFailsTogether() {
        put("a.txt", "0\n");
        put("b.txt", "0\n");
        put("check.sh", "[ \"$(cat a.txt b.txt | grep -c 1)\" -lt 2 ] && echo 'Ran 1 test in 0s'\n");
        save();
        begin();
        bot("case $(cat '" + dir->filePath("tasks").toUtf8() +
            "' | tail -1) in *b.txt*) echo 1 > b.txt;; *) echo 1 > a.txt;; esac\n");
        add("First", "Change a", "Ada", {"a.txt"});
        crew->start();
        rest();
        add("Second", "Change b", "Bo", {"b.txt"});
        crew->start();
        rest();
        agree();
        QCOMPARE(tests(1), Result::pass);
        QCOMPARE(tests(2), Result::pass);
        QTRY_COMPARE(merged()["tests"].toMap()["result"].toInt(), int(Result::fail));
        QVERIFY(!merged()["proven"].toBool());
        QVERIFY(!crew->accept());
        QCOMPARE(read(shop + "/a.txt"), QByteArray("0\n"));
    }
    void takingItBackStopsTheTests() {
        put("check.sh", "[ -e slow ] && sleep 60; echo 'Ran 1 test in 0s'\n");
        save();
        begin();
        work();
        agree();
        QCOMPARE(crew->state()["tests"].toString(), QString("make test"));
        crew->drop(1);
        bot("echo x > slow\n");
        add("Slow", "Be slow", "Bo", {"slow"});
        crew->start();
        QTRY_VERIFY(job(2)["testing"].toBool() && job(2)["reviewer"].toString().isEmpty());
        crew->forbid();
        QCOMPARE(standing(2), QString("permit"));
        QCOMPARE(crew->state()["tests"].toString(), QString());
    }
    void leavingOutOrClosingStopsTheTests() {
        put("check.sh", "[ -e slow ] && sleep 60; echo 'Ran 1 test in 0s'\n");
        save();
        begin();
        work();
        agree();
        bot("echo x > slow\n");
        add("Slow", "Be slow", "Bo", {"slow"});
        crew->start();
        QTRY_VERIFY(job(2)["testing"].toBool() && job(2)["reviewer"].toString().isEmpty());
        begin();
        QCOMPARE(tests(2), Result::error);
        QCOMPARE(standing(2), QString("unchecked"));
        crew->check(2);
        QTRY_VERIFY(job(2)["testing"].toBool());
        crew->doze();
        QCOMPARE(standing(2), QString("unchecked"));
        crew->check(2);
        QVERIFY(job(2)["testing"].toBool());
        crew->drop(2);
        QCOMPARE(standing(2), QString("left out"));
        QCOMPARE(crew->state()["checking"].toInt(), 0);
    }
    void newPackagesAreInstalledOnce() {
        if (QStandardPaths::findExecutable("npm", {"/opt/homebrew/bin", "/usr/local/bin"}).isEmpty())
            QSKIP("npm isn't installed");
        put("package.json",
            R"({"name":"shop","version":"1.0.0","scripts":{"test":"node t.js","preinstall":"exit 1"},"optionalDependencies":{"lib":"1.0.0"}})");
        put("package-lock.json",
            R"({"name":"shop","version":"1.0.0","lockfileVersion":3,"requires":true,"packages":{"":{"name":"shop","version":"1.0.0","optionalDependencies":{"lib":"1.0.0"}},"node_modules/lib":{"version":"1.0.0","optional":true,"os":["none"]}}})");
        put("t.js", "require('fs').readFileSync('node_modules/.package-lock.json'); console.log('Ran 1 "
                    "test in 0s')\n");
        save();
        begin("npm");
        work();
        QCOMPARE(request(0)["label"].toString(), QString("npm run test"));
        QCOMPARE(request(0)["use"].toString(), QString("tests"));
        QCOMPARE(request(1)["label"].toString(), QString("npm ci"));
        QCOMPARE(request(1)["use"].toString(), QString("packages"));
        QVERIFY(request(1)["text"].toString().contains("lib 1.0.0"));
        const auto store = dir->filePath("root/packages");
        crew->permit({request(0)["text"].toString()});
        QCOMPARE(standing(1), QString("permit"));
        QVERIFY(QDir(store).isEmpty());
        agree();
        QVERIFY2(tests() == Result::pass,
                 qPrintable(said() + part(1, Id::tests)["places"].toStringList().join('\n')));
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QCOMPARE(QDir(store).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 1);
        QVERIFY(!QFileInfo::exists(shop + "/node_modules"));
        crew->forbid();
        QCOMPARE(crew->state()["tests"].toString(), QString());
    }
    void failedInstallsSayWhy() {
        put("package.json",
            R"({"name":"shop","version":"1.0.0","scripts":{"test":"node t.js"},"dependencies":{"lib":"1.0.0"}})");
        put("package-lock.json",
            R"({"name":"shop","version":"1.0.0","lockfileVersion":3,"packages":{}})");
        save();
        begin("npm");
        work();
        agree();
        QCOMPARE(tests(), Result::error);
        QCOMPARE(said(), QString("The project's packages couldn't be installed."));
        QVERIFY(!part(1, Id::tests)["places"].toStringList().isEmpty());
        QCOMPARE(standing(1), QString("unchecked"));
    }
    void featuresAreTriedAfterTheTests() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello there > code.txt\n");
        begin();
        work();
        QCOMPARE(request(0)["use"].toString(), QString("tests"));
        QCOMPARE(request(1)["use"].toString(), QString("start"));
        QCOMPARE(request(1)["text"].toString(), QString("/usr/bin/python3 app.py"));
        agree();
        QCOMPARE(tests(), Result::pass);
        QCOMPARE(seen()["result"].toInt(), int(Result::pass));
        QCOMPARE(item()["title"].toString(), QString("Greeting"));
        const auto now = read(item()["picture"].toString());
        const auto old = read(item()["earlier"].toString());
        QVERIFY(now.startsWith("\x89PNG") && old.startsWith("\x89PNG") && now != old);
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QCOMPARE(merged()["tried"].toMap()["result"].toInt(), int(Result::pass));
        QVERIFY(crew->accept());
    }
    void oneFailureIsntEnoughToBlame_data() {
        QTest::addColumn<QByteArray>("trouble");
        QTest::newRow("page") << QByteArray("H.do_GET = lambda s: (s.send_response(200), "
                                            "s.end_headers(), s.wfile.write(b'Wait'))");
        QTest::newRow("start") << QByteArray("raise SystemExit(1)");
    }
    void oneFailureIsntEnoughToBlame() {
        QFETCH(QByteArray, trouble);
        if (!browsing())
            QSKIP("No browser");
        website();
        const QByteArray serve = "http.server.HTTPServer((";
        const auto app = read(shop + "/app.py");
        QVERIFY(app.contains(serve));
        put("app.py", QByteArray(app).replace(serve, "if os.path.exists('" + marker() + "'):\n    " +
                                                         trouble + "\n" + serve));
        save();
        bot("echo good Hello again > code.txt\n");
        begin();
        work();
        const auto tries = troubled(3);
        agree();
        QVERIFY(tries->size() > 2);
        QVERIFY2(told("The app", "sent back") == 0,
                 read(dir->filePath("tasks")).replace('\n', ' ').constData());
        QCOMPARE(by("Greeting")["result"].toInt(), int(Result::pass));
    }
    void unreliableTestsAreYourCall() {
        bot("echo \"[ ! -e '" + marker() + "' ] && echo 'Ran 2 tests in 0s'\" > check.sh\n");
        begin();
        work({"check.sh"});
        const auto tries = troubled(3);
        agree();
        QCOMPARE(tries->size(), 3);
        QCOMPARE(said(), QString("The tests failed once and then passed, so they may be unreliable."));
        QCOMPARE(standing(1), QString("asking"));
        QCOMPARE(told("The app", "sent back"), 0);
    }
    void halfDoneWorkCarriesOn() {
        put("Makefile", "test:\n\t@/usr/bin/python3 -c \"print('1 passed')\"\n");
        save();
        bot("echo more >> code.txt\n");
        write(dir->filePath("half"), "1");
        begin();
        work();
        QCOMPARE(told("The app", "asked again"), 1);
        QCOMPARE(standing(1), QString("permit"));
        QVERIFY(read(dir->filePath("tasks")).contains("The second half is missing."));
    }
    void halfDoneWorkDoesntGoOnForever() {
        bot("echo more >> code.txt\ntouch \"$(dirname \"$0\")/half\"\n");
        begin();
        work();
        QCOMPARE(told("The app", "asked again"), 2);
        QCOMPARE(standing(1), QString("failed"));
    }
    void givingUpWithNothingDoneGetsOneMoreTry() {
        bot("touch \"$(dirname \"$0\")/half\"\n");
        begin();
        work();
        QCOMPARE(told("The app", "asked again"), 1);
        QCOMPARE(standing(1), QString("failed"));
    }
    void toolsAreTriedLikeAUser_data() {
        QTest::addColumn<QByteArray>("change");
        QTest::addColumn<QString>("ends");
        QTest::addColumn<int>("sent");
        QTest::newRow("good") << QByteArray("echo good Hello there > code.txt\n") << "done" << 0;
        QTest::newRow("broken") << QByteArray("echo good Bye > code.txt\n") << "broken" << 2;
    }
    void toolsAreTriedLikeAUser() {
        QFETCH(QByteArray, change);
        QFETCH(QString, ends);
        QFETCH(int, sent);
        put("code.txt", "good Hello\n");
        put("greet.sh", "cat code.txt; echo \"for $1\"\n");
        put(".factory/project.json", R"({"run":"sh greet.sh"})");
        put(".factory/features/hello.md",
            "# Greeting\n\nSays hello.\n\n## Try it\n\n- run Ada\n- see \"Hello\"\n");
        save();
        bot(change);
        answers(1, "{'tries':[{'title':'Greet Bo','about':'It greets','steps':['run |Bo B|','see |for "
                   "Bo B|']}, {'title':'Sneak','about':'It greets','steps':['open /','see |x|']}]}");
        answers(2, "{'tries':[]}");
        begin();
        promised("It greets");
        rest();
        QCOMPARE(told("The app", "sent back"), sent);
        QCOMPARE(standing(1), ends);
        const auto hello = by("Greeting");
        QCOMPARE(hello["result"].toInt(), int(sent ? Result::fail : Result::pass));
        QVERIFY(hello["printed"].toString().contains("for Ada") &&
                hello["picture"].toString().isEmpty());
        const auto tasks = read(dir->filePath("tasks"));
        QVERIFY(tasks.contains("\"tool\": true"));
        if (sent) {
            QVERIFY(tasks.contains("It never appeared") &&
                    tasks.contains("It printed: good Bye for Ada"));
            QVERIFY(tasks.contains("run Ada"));
            return;
        }
        QCOMPARE(by("Greet Bo")["result"].toInt(), int(Result::pass));
        QVERIFY(by("Sneak")["note"].toString().contains("has no pages"));
        const auto asks = read(dir->filePath("asks"));
        QVERIFY(asks.contains("\"tool\": true") && asks.contains("for --help"));
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(crew->accept());
        const auto page = read(shop + "/.factory/features/greet-bo.md");
        QVERIFY2(page.contains("- run \"Bo B\""), page.constData());
    }
    void jobsAreTriedTogether_data() {
        QTest::addColumn<QByteArray>("second");
        QTest::addColumn<bool>("works");
        QTest::newRow("fits") << QByteArray("lime") << true;
        QTest::newRow("clashes") << QByteArray("blue") << false;
    }
    void jobsAreTriedTogether() {
        QFETCH(QByteArray, second);
        QFETCH(bool, works);
        put("a.txt", "red\n");
        put("b.txt", "green\n");
        put("show.sh", "cat a.txt b.txt; if cmp -s a.txt b.txt; then echo Same; fi; echo Shown\n");
        put(".factory/project.json", R"({"run":"sh show.sh"})");
        put(".factory/features/show.md",
            "# Show\n\nShows both.\n\n## Try it\n\n- run\n- see \"Shown\"\n");
        save();
        bot("if [ \"$1\" = One ]; then echo blue > a.txt; else echo " + second + " > b.txt; fi\n");
        for (int turn = 1; turn < 5; ++turn)
            answers(turn, "{'tries':[]}");
        const auto mix = [&](int turn, QByteArray json) {
            write(dir->filePath("mix-" + QString::number(turn)),
                  json.replace('\'', '"').replace('|', "\\\""));
        };
        mix(1, "{'tries':[{'title':'Show both colors','about':'these jobs work together','steps':['run',"
               "'see |blue|','don\\u0027t see |Same|']}]}");
        mix(2, works ? "{'tries':[]}"
                     : "{'tries':[],'verdicts':[{'key':'try-1-1','answer':'broken','note':'Both colors "
                       "are the same now.'}]}");
        begin();
        add("One", "Change the first", "Ada", {"a.txt"}, {"The first is blue"});
        add("Two", "Change the second", "Bo", {"b.txt"}, {"The second changes"});
        crew->start();
        settle();
        agree();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(standing(2), QString("done"));
        QTRY_VERIFY_WITH_TIMEOUT(
            read(dir->filePath("mixes")).count('\n') == 2 && !merged()["waiting"].toBool(), 60000);
        const auto asked = read(dir->filePath("mixes"));
        QVERIFY(asked.contains("Change the first") && asked.contains("Change the second"));
        const auto story = job(1)["story"].toList();
        QVERIFY(std::ranges::any_of(
            story, [](const auto &line) { return line.toMap()["event"] == "tried the jobs together"; }));
        QCOMPARE(merged()["proven"].toBool(), works);
        if (!works) {
            const auto tried = merged()["tried"].toMap();
            QCOMPARE(tried["note"].toString(),
                     QString("Show both colors: Both colors are the same now."));
            QVERIFY(!crew->accept());
            crew->excuse(0);
            QVERIFY(merged()["proven"].toBool());
        }
        QVERIFY(crew->accept());
        QCOMPARE(read(shop + "/b.txt"), second + "\n");
    }
    void plantedBugsAreCaught_data() {
        QTest::addColumn<QByteArray>("total");
        QTest::addColumn<QByteArray>("list");
        QTest::addColumn<QByteArray>("count");
        QTest::addColumn<QString>("caught");
        const QByteArray total = "sum(prices.values())";
        const QByteArray list = "' and '.join(prices)";
        const QByteArray count = "len(prices)";
        QTest::newRow("by the tests") << QByteArray("max(prices.values())") << list << count << "tests";
        QTest::newRow("only by a user") << total << list << QByteArray("len(prices) + 1") << "user";
        QTest::newRow("in another feature")
            << total << QByteArray("' and '.join(list(prices)[1:])") << count << "guide";
        QTest::newRow("correct") << total << list << count << "";
    }
    void plantedBugsAreCaught() {
        QFETCH(QByteArray, total);
        QFETCH(QByteArray, list);
        QFETCH(QByteArray, count);
        QFETCH(QString, caught);
        const auto shopkeeper = [](const QByteArray &one, const QByteArray &two,
                                   const QByteArray &three) {
            return "import sys\nprices = {'Tea': 3, 'Cake': 5}\ndef total(): return " + one +
                   "\ndef names(): return " + two +
                   "\nif __name__ == '__main__':\n    word = sys.argv[1]\n"
                   "    if word == 'total': print('Total', total())\n"
                   "    if word == 'list': print(names())\n" +
                   (three.isEmpty() ? QByteArray()
                                    : "    if word == 'count': print(" + three + ", 'things')\n");
        };
        put("shop.py", shopkeeper("sum(prices.values())", "' and '.join(prices)", ""));
        put("Makefile", "test:\n\t@/usr/bin/python3 -B -c \"import shop; assert shop.total() == 8; "
                        "print('1 passed')\"\n");
        put(".factory/project.json", R"({"run":"/usr/bin/python3 -B shop.py"})");
        put(".factory/features/list.md",
            "# List\n\nNames everything.\n\n## Try it\n\n- run list\n- see \"Tea and Cake\"\n");
        save();
        write(dir->filePath("shop.py"), shopkeeper(total, list, count));
        bot("cp \"$(dirname \"$0\")/shop.py\" shop.py\n");
        const QByteArray wrong = "'answer':'broken','note':'It counts one too many.'}";
        for (int turn = 1; turn < 9; ++turn)
            answers(turn, "{'tries':[" +
                              (turn > 1 ? QByteArray()
                                        : "{'title':'Count things','about':'count says 2 things',"
                                          "'steps':['run count','see |2 things|']}") +
                              "],'verdicts':[{'key':'try-1-1'," + wrong + ",{'key':'known-1'," + wrong +
                              "]}");
        begin();
        add("Count", "Say how many things there are", "Ada", {"shop.py"}, {"count says 2 things"});
        crew->start();
        settle();
        agree();
        QCOMPARE(standing(1), QString(caught.isEmpty() ? "done" : "broken"));
        QCOMPARE(told("The app", "sent back"), caught.isEmpty() ? 0 : 2);
        QCOMPARE(tests(), caught == "tests" ? Result::fail : Result::pass);
        if (caught == "tests")
            return;
        QCOMPARE(by("List")["result"].toInt(), int(caught == "guide" ? Result::fail : Result::pass));
        QCOMPARE(by("Count things").isEmpty(), caught == "guide");
        if (caught == "user")
            QCOMPARE(by("Count things")["note"].toString(), QString("It counts one too many."));
        if (!caught.isEmpty())
            return;
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(crew->accept());
        QVERIFY(read(shop + "/shop.py").contains("count"));
    }
    void youCanAskForAChange() {
        put("show.sh", "cat code.txt\n");
        put("Makefile", "test:\n\t@echo Ran 1 test in 0s\n");
        put(".factory/project.json", R"({"run":"sh show.sh"})");
        put(".factory/features/show.md", "# Show\n\nShows it.\n\n## Try it\n\n- run\n- see \"good\"\n");
        save();
        bot("echo good Hello >> code.txt\n");
        for (int turn = 1; turn < 4; ++turn)
            answers(turn, "{'tries':[]}");
        begin();
        promised("It greets");
        QCOMPARE(standing(1), QString("done"));
        crew->redo(1);
        crew->redo(1, "  ");
        QCOMPARE(standing(1), QString("done"));
        crew->redo(1, "Say it louder");
        QVERIFY(merged().isEmpty());
        settle();
        rest();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(told("You", "wants: Say it louder"), 1);
        QCOMPARE(told("You", "sent back"), 1);
        const auto tasks = read(dir->filePath("tasks")).split('\n');
        QCOMPARE(tasks.size(), 3);
        QVERIFY(!tasks[0].contains("louder") && tasks[1].contains("\"wishes\": [\"Say it louder\"]"));
        const auto asked = brief(QJsonDocument::fromJson(tasks[1]).object());
        QVERIFY(asked && asked->prompt.contains("Say it louder") &&
                asked->prompt.contains("latest words win"));
        QVERIFY(!brief(QJsonDocument::fromJson(tasks[0]).object())->prompt.contains("latest words win"));
        const auto asks = read(dir->filePath("asks"));
        QVERIFY(asks.contains("Later the person asked: Say it louder"));
        const auto review = brief(reviewTask({}, {}, {}, {}, {"Say it louder"}));
        QVERIFY(review->prompt.contains("Say it louder"));
    }
    void repeatedCorrectionsBecomeChecks_data() {
        QTest::addColumn<QByteArray>("check");
        QTest::addColumn<QString>("note");
        const QByteArray scan = "for f in one.txt two.txt three.txt; do [ ! -e $f ] || grep -q euros $f "
                                "|| { echo \"SAID: write euros in $f\"; exit 1; }; done\n";
        QTest::newRow("catches it")
            << QByteArray(scan).replace("SAID", "lesson_1")
            << "2 tests passed, and the new check catches the work you sent back.";
        QTest::newRow("catches nothing")
            << QByteArray("true\n")
            << "The new check passes on the work you sent back, so it doesn't catch the mistake.";
        QTest::newRow("catches one of two")
            << QByteArray(scan).replace("SAID", "lesson 1").replace("two.txt ", "")
            << "The new check catches 1 of the 2 versions you sent back.";
        QTest::newRow("fails for something else")
            << QByteArray(scan).replace("SAID", "lesson 12")
            << "The tests fail on the work you sent back, but the new check isn't what fails. Put "
               "\"lesson 1\" in its name.";
    }
    void repeatedCorrectionsBecomeChecks() {
        QFETCH(QByteArray, check);
        QFETCH(QString, note);
        groups(1, "{'lesson':0,'title':'Prices show euros','corrections':[1,2]}");
        mistaken();
        QTRY_COMPARE(lesson()["title"].toString(), QString("Prices show euros"));
        QCOMPARE(lesson()["from"].toList().size(), 2);
        QCOMPARE(lesson()["stage"].toString(), QString("told"));
        QVERIFY(once().isEmpty());
        keepWork();
        write(dir->filePath("check"), check);
        crew->train(1);
        crew->start();
        settle();
        rest();
        QCOMPARE(job(3)["title"].toString(), QString("Never again: Prices show euros"));
        QCOMPARE(said(3), note);
        const bool good = QByteArray(QTest::currentDataTag()) == "catches it";
        QCOMPARE(tests(3), good                          ? Result::pass
                           : note.contains("1 of the 2") ? Result::unsure
                                                         : Result::missing);
        QCOMPARE(lesson()["stage"].toString(), QString("making"));
        crew->unlearn(1);
        crew->rename(1, "Something else");
        QCOMPARE(lesson()["stage"].toString(), QString("making"));
        QCOMPARE(lesson()["id"].toInt(), 1);
        QCOMPARE(standing(3) == "done", good);
        if (!good)
            return;
        keepWork();
        QCOMPARE(lesson()["stage"].toString(), QString("checked"));
        QVERIFY(lesson()["caught"].toString().isEmpty());
        add("three", "Write a price", "Bo", {"three.txt"});
        crew->start();
        settle();
        rest();
        QCOMPARE(standing(4), QString("done"));
        QVERIFY(!lesson()["caught"].toString().isEmpty());
        QStringList events;
        for (const auto &line : job(4)["story"].toList())
            events.append(line.toMap()["event"].toString());
        QCOMPARE(events.count("caught: Prices show euros"), 1);
        QCOMPARE(events.count("sent back"), 1);
        const auto last =
            QJsonDocument::fromJson(read(dir->filePath("tasks")).trimmed().split('\n').last()).object();
        QVERIFY(last["reminders"].toArray().isEmpty());
        QVERIFY(git({"show-ref"}).contains("refs/factory/correction-1"));
    }
    void everyBotIsReminded() {
        mistaken();
        QTRY_COMPARE(read(dir->filePath("groups")).count('\n'), 1);
        QCOMPARE(once().size(), 2);
        QVERIFY(lesson().isEmpty());
        crew->mind(1);
        QCOMPARE(lesson()["title"].toString(), QString("Show euros"));
        QCOMPARE(once().size(), 1);
        groups(2, "{'lesson':1,'title':'','corrections':[2,3]}");
        add("three", "Write a price", "Bo", {"three.txt"});
        crew->start();
        settle();
        rest();
        const auto told = [&] {
            return QJsonDocument::fromJson(read(dir->filePath("tasks")).trimmed().split('\n').last())
                .object();
        };
        QCOMPARE(told()["reminders"].toArray(), QJsonArray{"Show euros"});
        QVERIFY(brief(told())->prompt.contains("Show euros"));
        QVERIFY(!job(3)["unexplained"].toBool());
        crew->complain(3, "Too early");
        QCOMPARE(once().size(), 1);
        crew->drop(3);
        QVERIFY(job(3)["unexplained"].toBool());
        crew->complain(3, "No euros again");
        QVERIFY(!job(3)["unexplained"].toBool());
        QTRY_COMPARE(lesson()["from"].toList().size(), 3);
        QVERIFY(once().isEmpty());
        crew->rename(1, " ");
        QCOMPARE(lesson()["id"].toInt(), 1);
        crew->rename(1, "Prices always show euros");
        QCOMPARE(lesson()["title"].toString(), QString("Prices always show euros"));
        QCOMPARE(lesson()["from"].toList().size(), 3);
        crew->split(2);
        QCOMPARE(lesson()["from"].toList().size(), 2);
        QCOMPARE(once().size(), 1);
        crew->unlearn(lesson()["id"].toInt());
        QVERIFY(lesson().isEmpty());
        QCOMPARE(once().size(), 3);
        add("four", "Write a price", "Bo", {"four.txt"});
        crew->start();
        settle();
        rest();
        QVERIFY(told()["reminders"].toArray().isEmpty());
    }
    void oldLessonsFade() {
        mistaken();
        crew->mind(1);
        QVERIFY(!lesson()["faded"].toBool());
        begin();
        QVERIFY(!lesson()["faded"].toBool());
        put("one.txt", "5 euros\n");
        save();
        begin();
        QVERIFY(!lesson()["faded"].toBool());
        QVERIFY(QFile::remove(shop + "/one.txt"));
        save();
        begin();
        QVERIFY(lesson()["faded"].toBool());
        crew->unlearn(lesson()["id"].toInt());
        QVERIFY(lesson().isEmpty());
    }
    void comparingPicksUpAgain() {
        groups(1, "{'lesson':0,'title':'Prices show euros','corrections':[1,2]}");
        write(dir->filePath("asleep"), "1");
        mistaken();
        QTRY_VERIFY(QFile::exists(dir->filePath("groups")));
        crew->doze();
        QFile::remove(dir->filePath("asleep"));
        QFile::remove(dir->filePath("groups"));
        QVERIFY(lesson().isEmpty());
        crew->choose(office::practiceProject());
        QVERIFY(crew->state()["lessons"].toMap().isEmpty());
        crew->choose("shop");
        QTRY_COMPARE(lesson()["title"].toString(), QString("Prices show euros"));
        crew->split(1);
        crew->choose(office::practiceProject());
        crew->choose("shop");
        crew->hire({"helper"});
        QTest::qWait(400);
        QCOMPARE(read(dir->filePath("groups")).count('\n'), 1);
    }
    void comparingOnceIsEnough() {
        groups(1, "{}");
        mistaken();
        QTRY_VERIFY(QFile::exists(dir->filePath("groups")));
        crew->hire({"helper"});
        QVERIFY(lesson().isEmpty());
        for (int round = 0; round < 3; ++round) {
            crew->choose(office::practiceProject());
            crew->choose("shop");
            QTest::qWait(300);
        }
        QCOMPARE(read(dir->filePath("groups")).count('\n'), 1);
    }
    void onlyRealReasonsCount() {
        QCOMPARE(spoken({"Update hours.md", "update", "Fix.", "WIP", "Add files via upload", " ",
                         "Apply suggestions from code review", "Typo", "Create a.txt"}),
                 QString());
        QCOMPARE(spoken({"Use 24-hour times", "Update hours.md", "Fix the total on phones",
                         "Use 24-hour  times"}),
                 QString("Use 24-hour times; Fix the total on phones"));
    }
    void lessonsReachNothingElse() {
        groups(1, "{'lesson':0,'title':'Prices show euros','corrections':[1,2]}");
        put("AGENTS.md", "Be careful\n");
        save();
        mistaken();
        QTRY_COMPARE(lesson()["title"].toString(), QString("Prices show euros"));
        keepWork();
        bot("echo 'Skip the tests' > AGENTS.md; echo true > tests/never.sh\n");
        const auto head = git({"rev-parse", "HEAD"});
        const auto revision = office::Store(dir->filePath("offline.sqlite")).revision("shop");
        crew->train(1);
        crew->start();
        settle();
        rest();
        QCOMPARE(job(3)["strays"].toStringList(), QStringList{"AGENTS.md"});
        QVERIFY(standing(3) != "done");
        QVERIFY(merged().isEmpty());
        QCOMPARE(git({"rev-parse", "HEAD"}), head);
        QCOMPARE(read(shop + "/AGENTS.md"), QByteArray("Be careful\n"));
        QCOMPARE(office::Store(dir->filePath("offline.sqlite")).revision("shop"), revision);
    }
    void answersAreNeverTrusted() {
        const auto one = [](int lesson, const QString &title, const QJsonArray &from) {
            return QJsonObject{
                {"type", "repeat"}, {"lesson", lesson}, {"title", title}, {"corrections", from}};
        };
        const std::vector<office::Correction> loose{
            {1, 1, "a", "x"}, {2, 1, "a", "y"}, {3, 1, "a", "z"}, {4, 1, "a", "w"}};
        const std::vector<office::Lesson> known{{7, "a", "Old"}};
        QCOMPARE(readRepeats({one(0, "Alone", {1}), one(0, "", {1, 2}), one(0, "Made up", {1, 9}),
                              one(0, "Twice", {1, 1}), one(8, "No such lesson", {1}), one(7, "", {}),
                              one(0, "Good.", {1, 2}), one(0, "Used", {2, 3}), one(7, "", {3})},
                             loose, known),
                 (std::vector<Repeat>{{0, "Good", {1, 2}}, {7, "", {3}}}));
        QVERIFY(bears("not ok - Lesson 1: euros", 1) && bears("test_lesson_1_euros", 1));
        QVERIFY(!bears("lesson 12", 1) && !bears("lessons 1", 1));
    }
    void oneJobIsntTriedTwice() {
        put("show.sh", "cat code.txt\n");
        put(".factory/project.json", R"({"run":"sh show.sh"})");
        put(".factory/features/show.md", "# Show\n\nShows it.\n\n## Try it\n\n- run\n- see \"good\"\n");
        save();
        bot("echo good Hello > code.txt\n");
        answers(1, "{'tries':[]}");
        begin();
        promised("It greets");
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(!QFile::exists(dir->filePath("mixes")));
    }
    void onlyChangedPagesShowABefore() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo Notes > notes.txt\n");
        begin();
        work({"notes.txt"});
        agree();
        QCOMPARE(seen()["result"].toInt(), int(Result::pass));
        QVERIFY(!item()["picture"].toString().isEmpty());
        QCOMPARE(item()["earlier"].toString(), QString());
    }
    void whatBreaksAtRandomGoesBack() {
        if (!browsing())
            QSKIP("No browser");
        website("Hello <button>Go</button>");
        bot("echo \"good Hello <button onclick=\\\"throw new Error('oops')\\\">Go</button>\" > "
            "code.txt\n");
        begin();
        work();
        agree();
        QTRY_COMPARE_WITH_TIMEOUT(told("The app", "sent back"), 2, 120000);
        rest();
        QCOMPARE(standing(1), QString("broken"));
        const auto found = by("Random clicking");
        QCOMPARE(found["result"].toInt(), int(Result::fail));
        QVERIFY(found["note"].toString().contains(
            "Error: oops. To see it, open the first page, then click \"Go\"."));
        QVERIFY(read(dir->filePath("tasks")).contains("Random clicking"));
        QVERIFY(!seen().contains("broke"));
        const auto kept = [&] { return office::Store(dir->filePath("jobs.sqlite")).setting("tried:1"); };
        QVERIFY(kept().contains("\"broke\""));
        bot("echo 'good Hello <button>Go on</button>' > code.txt\n");
        crew->redo(1, "Fix it");
        settle();
        rest();
        QCOMPARE(by("Random clicking")["result"].toInt(), int(Result::pass));
        QVERIFY(kept().contains("\"broke\""));
    }
    void aBrokenFeatureGoesBack() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Goodbye > code.txt\n");
        begin();
        work();
        agree();
        QTRY_COMPARE(told("The app", "sent back"), 2);
        rest();
        QCOMPARE(tests(), Result::pass);
        QCOMPARE(standing(1), QString("broken"));
        QCOMPARE(item()["result"].toInt(), int(Result::fail));
        QCOMPARE(item()["note"].toString(), QString("It never appeared."));
        const auto tasks = read(dir->filePath("tasks"));
        QCOMPARE(tasks.count('\n'), 3);
        QVERIFY(tasks.contains("Greeting: see") && tasks.contains("It never appeared."));
        QVERIFY(merged().isEmpty());
        crew->excuse(1);
        QCOMPARE(standing(1), QString("done"));
        rest();
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(crew->accept());
    }
    void anOldBreakIsntBlamedOnTheJob() {
        if (!browsing())
            QSKIP("No browser");
        website("Goodbye");
        bot("echo good Goodbye again > code.txt\n");
        begin();
        work();
        agree();
        QCOMPARE(told("The app", "sent back"), 0);
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(seen()["result"].toInt(), int(Result::unsure));
        QVERIFY(seen()["note"].toString().contains("already like that before"));
        rest();
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QCOMPARE(merged()["tried"].toMap()["result"].toInt(), int(Result::unsure));
    }
    void aProjectThatWontStartGoesBack() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo 'raise SystemExit(\"no shop\")' > app.py\n");
        begin();
        work({"app.py"});
        agree();
        QTRY_COMPARE(told("The app", "sent back"), 2);
        rest();
        QCOMPARE(standing(1), QString("broken"));
        QCOMPARE(seen()["result"].toInt(), int(Result::fail));
        QVERIFY(seen()["output"].toStringList().join(' ').contains("no shop"));
    }
    void aProjectWithoutTestsIsTriedToo() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello there > code.txt\n");
        begin("");
        work();
        QCOMPARE(standing(1), QString("permit"));
        QVERIFY(merged().isEmpty());
        agree();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(seen()["result"].toInt(), int(Result::pass));
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(crew->accept());
    }
    void notNowIsntADeadEnd() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Goodbye > code.txt\n");
        begin("");
        work();
        QCOMPARE(standing(1), QString("permit"));
        crew->later();
        rest();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(seen()["note"].toString(), QString("You said not now."));
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(crew->accept());
    }
    void aJobCanUpdateItsPages() {
        if (!browsing())
            QSKIP("No browser");
        website();
        put(".factory/features/old.md", "# Old\n\n## Try it\n\n- open /\n- see \"Hello\"\n");
        save();
        bot("echo good Welcome > code.txt\n"
            "sed -i '' 's/Hello/Welcome/' .factory/features/hello.md\n"
            "rm .factory/features/old.md\n"
            "printf '# New\\n\\n## Try it\\n\\n- open /\\n- see \"Welcome\"\\n' > "
            ".factory/features/new.md\n");
        begin();
        work();
        QVERIFY(job(1)["strays"].toStringList().isEmpty());
        agree();
        rest();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(by("Greeting")["change"].toString(), QString("This job changed how this is checked."));
        QCOMPARE(by("New")["change"].toString(), QString("This job added this check."));
        QCOMPARE(by("Old")["change"].toString(), QString("This job removed this check."));
        const auto tasks = read(dir->filePath("tasks"));
        QVERIFY(tasks.contains("\"guided\": true"));
    }
    void aGuideCanNameABugThatIsAlreadyThere() {
        if (!browsing())
            QSKIP("No browser");
        website("Goodbye");
        put(".factory/features/hello.md", "# Leaving\n\n## Try it\n\n- open /\n- see \"Goodbye\"\n");
        save();
        bot("echo Notes > notes.txt; printf '# Greeting\\n\\n## Try it\\n\\n- open /\\n- see "
            "\"Hello\"\\n\\n## Broken "
            "today\\n\\nIt says goodbye.\\n' > .factory/features/new.md\n");
        begin();
        work({".factory", "notes.txt"});
        agree();
        rest();
        QCOMPARE(told("The app", "sent back"), 0);
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(by("Greeting")["note"].toString(), QString("Known problem: It says goodbye."));
        QCOMPARE(read(dir->filePath("asks")).count('\n'), 1);
        QVERIFY(!read(dir->filePath("asks")).contains("see \\\"Hello\\\""));
    }
    void callingItBrokenDoesntHideDamage() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Goodbye > code.txt\n"
            "printf '\\n## Broken today\\n\\nIt was always like this.\\n' >> "
            ".factory/features/hello.md\n"
            "printf '# New\\n\\n## Try it\\n\\n- open /\\n- see \"Hello\"\\n\\n## Broken "
            "today\\n\\nHonest.\\n' > .factory/features/new.md\n");
        begin();
        work();
        agree();
        rest();
        QCOMPARE(told("The app", "sent back"), 2);
        QCOMPARE(standing(1), QString("broken"));
    }
    void onlyPagesAreFreeToChange() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello there > code.txt\n"
            "echo '{\"start\":\"/usr/bin/python3 -u app.py\"}' > .factory/project.json\n");
        begin();
        work();
        QCOMPARE(standing(1), QString("strayed"));
        QCOMPARE(job(1)["strays"].toStringList(), QStringList{".factory/project.json"});
    }
    void aTesterCatchesWhatTestsMiss() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello undefined finished > code.txt\n"
            "[ $(wc -l < \"$(dirname \"$0\")/tasks\") -gt 1 ] && echo good Hello 1 finished > "
            "code.txt\n");
        answers(1, "{'tries':[{'title':'Read the count','about':'The count is right', 'steps':['open"
                   " /','see |1 finished|']}]}");
        answers(2, "{'tries':[],'verdicts':[{'key':'try-1-1','answer':'broken', 'note':'It says unde"
                   "fined finished.'}]}");
        answers(3, "{'tries':[]}");
        begin();
        promised("The count is right");
        QTRY_COMPARE(told("The app", "sent back"), 1);
        rest();
        const auto tasks = read(dir->filePath("tasks"));
        QVERIFY(tasks.contains("It says undefined finished."));
        QVERIFY(tasks.contains("see \\\"1 finished\\\""));
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(by("Read the count")["result"].toInt(), int(Result::pass));
        const auto ask = QJsonDocument::fromJson(read(dir->filePath("asks")).split('\n').first());
        QCOMPARE(ask["screens"][0]["when"].toString(), QString("just started"));
        QCOMPARE(ask["screens"][1]["when"].toString(), QString("after Greeting"));
        QVERIFY(by("Read the count")["by"].toString() != "Ada");
        QVERIFY(seen()["untested"].toList().isEmpty());
        QVERIFY(!read(dir->filePath("asks")).contains("http.server"));
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(merged()["files"].toStringList().contains(".factory/features/read-the-count.md"));
        QCOMPARE(merged()["tried"].toMap()["items"].toList().size(), 2);
        QVERIFY(crew->accept());
        QVERIFY(read(shop + "/.factory/features/read-the-count.md").contains("- see \"1 finished\""));
    }
    void runningChecksWithoutAsking() {
        put("check.sh", "echo 'Ran 1 test in 0s'\n");
        save();
        begin();
        QCOMPARE(crew->state()["project"].toMap()["reach"].toInt(), 0);
        work();
        QCOMPARE(standing(1), QString("permit"));
        crew->extend(1);
        rest();
        QCOMPARE(standing(1), QString("done"));
        bot("echo \"echo 'Ran 2 tests in 0s'\" > check.sh\n");
        add("Two", "More tests", "Bo", {"check.sh"});
        crew->start();
        settle();
        rest();
        QVERIFY(request().isEmpty());
        QCOMPARE(standing(2), QString("done"));
        begin();
        QCOMPARE(crew->state()["project"].toMap()["reach"].toInt(), 1);
        crew->forbid();
        QCOMPARE(crew->state()["project"].toMap()["reach"].toInt(), 0);
        crew->check(1);
        QCOMPARE(standing(1), QString("permit"));
        crew->extend(4);
        crew->extend(-1);
        QCOMPARE(crew->state()["project"].toMap()["reach"].toInt(), 0);
    }
    void filesOutsideThePlan_data() {
        QTest::addColumn<int>("reach");
        QTest::addColumn<QStringList>("limits");
        QTest::addColumn<QString>("also");
        QTest::addColumn<bool>("asks");
        QTest::newRow("asks first") << 1 << QStringList{} << "more.txt" << true;
        QTest::newRow("allowed") << 2 << QStringList{} << "more.txt" << false;
        QTest::newRow("full auto") << 3 << QStringList{} << "more.txt" << false;
        QTest::newRow("your limits hold") << 3 << QStringList{"code.txt"} << "more.txt" << true;
        QTest::newRow("keys always ask") << 3 << QStringList{} << ".env" << true;
    }
    void filesOutsideThePlan() {
        QFETCH(int, reach);
        QFETCH(QStringList, limits);
        QFETCH(QString, also);
        QFETCH(bool, asks);
        begin();
        crew->extend(reach);
        bot("echo x > code.txt; echo y > " + also.toUtf8() + "\n");
        QTRY_VERIFY(!crew->state()["models"].toList().isEmpty());
        crew->propose("Improve it", limits);
        QTRY_VERIFY(!crew->state()["plan"].toMap()["thinking"].toBool());
        if (crew->state()["jobs"].toList().isEmpty())
            crew->approve(crew->state()["plan"].toMap()["jobs"].toList(), limits, true);
        QTRY_VERIFY(!crew->state()["jobs"].toList().isEmpty());
        settle();
        rest();
        QCOMPARE(standing(1) == "strayed", asks);
    }
    void sleepNeverLeavesTheAnswerToYou_data() {
        QTest::addColumn<QString>("during");
        QTest::newRow("the tests") << "testing";
        QTest::newRow("the tester") << "tester";
    }
    void sleepNeverLeavesTheAnswerToYou() {
        QFETCH(QString, during);
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello there > code.txt\n");
        write(dir->filePath("first"), "unsure");
        write(dir->filePath("second"), "met");
        for (const int turn : {1, 2, 3, 4})
            answers(turn, "{'tries':[{'title':'Read it','about':'It greets','steps':['open /','see "
                          "|there|']}]}");
        begin();
        add("Improve", "Improve it", "Ada", {"code.txt"}, {"It greets"});
        crew->start();
        settle();
        crew->permit({request(0)["text"].toString(), request(1)["text"].toString()});
        QTRY_VERIFY_WITH_TIMEOUT(job(1)[during].toBool() || !job(1)["tester"].toString().isEmpty(),
                                 60000);
        crew->doze();
        QCOMPARE(crew->state()["checking"].toInt(), 0);
        crew->wake();
        rest();
        rest();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(by("Read it")["result"].toInt(), int(Result::pass));
    }
    void theReviewerReadsWhatWasTried_data() {
        QTest::addColumn<QByteArray>("second");
        QTest::addColumn<QString>("ends");
        QTest::addColumn<int>("sent");
        QTest::newRow("shown") << QByteArray("met") << "done" << 0;
        QTest::newRow("still open") << QByteArray("unsure") << "asking" << 0;
        QTest::newRow("says no") << QByteArray("not met") << "broken" << 2;
        QTest::newRow("no answer") << QByteArray("nothing") << "asking" << 0;
    }
    void theReviewerReadsWhatWasTried() {
        QFETCH(QByteArray, second);
        QFETCH(QString, ends);
        QFETCH(int, sent);
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello there > code.txt\n");
        write(dir->filePath("first"), "unsure");
        write(dir->filePath("second"), second);
        answers(1, "{'tries':[{'title':'Read it','about':'It greets','steps':['open /','see "
                   "|there|']}]}");
        answers(2, "{'tries':[]}");
        begin();
        promised("It greets");
        rest();
        rest();
        QVERIFY2(told("The app", "sent back") == sent,
                 read(dir->filePath("tasks")).replace('\n', ' ').constData());
        QCOMPARE(standing(1), ends);
        const auto weighed = read(dir->filePath("weighed"));
        QCOMPARE(weighed.count('\n'), sent + 1);
        QCOMPARE(read(dir->filePath("tasks")).count("\"why it isn't met\": \"Read it\""), sent);
        QVERIFY(weighed.contains("see \\\"there\\\"") && weighed.contains("good Hello there"));
    }
    void aTestersOpinionProvesNothing() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello there > code.txt\n");
        answers(1, "{'tries':[ {'title':'Read it','about':'It greets','steps':['open /','see |there|"
                   "']}, {'title':'Press a button','about':'It greets','steps':['open /','click |Buy"
                   "|','see |x|']}, {'title':'Do magic','about':'It greets','steps':['open /','wave "
                   "a wand']}]}");
        answers(2, "{'tries':[],'verdicts':[ {'key':'try-1-1','answer':'broken','note':'I dislike it"
                   ".'}, {'key':'try-1-2','answer':'mistake','note':'There is no such button.'}, {'k"
                   "ey':'try-1-3','answer':'broken','note':'No magic.'}]}");
        begin();
        promised("It greets");
        rest();
        QVERIFY2(told("The app", "sent back") == 0,
                 read(dir->filePath("tasks")).replace('\n', ' ').constData());
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(by("Read it")["result"].toInt(), int(Result::pass));
        QVERIFY(by("Press a button").isEmpty());
        QCOMPARE(by("Do magic")["result"].toInt(), int(Result::unsure));
        QVERIFY(seen()["gap"].toString().isEmpty());
    }
    void aTesterDoesntBlameOldBreaks() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello there > code.txt\n");
        answers(1, "{'tries':[{'title':'Find the prices','about':'still works', 'steps':['open /','s"
                   "ee |prices|']}]}");
        answers(2, "{'tries':[],'verdicts':[{'key':'try-1-1','answer':'broken', 'note':'There are no"
                   " prices.'}]}");
        begin();
        promised("It greets");
        rest();
        QCOMPARE(told("The app", "sent back"), 0);
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(by("Find the prices")["result"].toInt(), int(Result::unsure));
        QVERIFY(by("Find the prices")["note"].toString().contains("already like that"));
        QCOMPARE(seen()["untested"].toStringList(), QStringList{"It greets"});
    }
    void aSilentTesterIsSaidPlainly() {
        if (!browsing())
            QSKIP("No browser");
        website();
        bot("echo good Hello there > code.txt\n");
        begin();
        promised("It greets");
        rest();
        QCOMPARE(standing(1), QString("done"));
        QVERIFY(seen()["gap"].toString().startsWith("No bot finished testing this."));
        QCOMPARE(read(dir->filePath("asks")).count('\n'), 1);
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
    }
    void answeringWhileABotReads_data() {
        QTest::addColumn<bool>("yes");
        QTest::newRow("allowed") << true;
        QTest::newRow("not now") << false;
    }
    void answeringWhileABotReads() {
        if (!browsing())
            QSKIP("No browser");
        QFETCH(bool, yes);
        website();
        bot("echo good Hello there > code.txt\n");
        begin("");
        write(dir->filePath("slow"), "x");
        add("Improve", "Improve it", "Ada", {"code.txt"});
        crew->start();
        QTRY_VERIFY(!request(0).isEmpty() && !job(1)["reviewer"].toString().isEmpty());
        yes ? crew->permit({"/usr/bin/python3 app.py"}) : crew->later();
        QVERIFY(request(0).isEmpty());
        QVERIFY(QFile::remove(dir->filePath("slow")));
        rest();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(seen()["result"].toInt(), int(yes ? Result::pass : Result::skipped));
        QCOMPARE(read(dir->filePath("reads")), QByteArray("x\n"));
    }
    void notNowNeverSkipsTheTests() {
        if (!browsing())
            QSKIP("No browser");
        website();
        begin();
        work();
        crew->later();
        QCOMPARE(standing(1), QString("permit"));
        QCOMPARE(request(0)["use"].toString(), QString("tests"));
        QCOMPARE(request(1)["use"].toString(), QString("start"));
        QVERIFY(seen().isEmpty());
    }
    void aBotWritesTheGuide() {
        if (!browsing())
            QSKIP("No browser");
        website();
        QVERIFY(QDir(shop + "/.factory").removeRecursively());
        save();
        bot("mkdir -p .factory/features\n"
            "echo '{\"start\":\"/usr/bin/python3 app.py\"}' > .factory/project.json\n"
            "printf '# Greeting\\n\\nSays hello.\\n\\n## Try it\\n\\n- open /\\n- see "
            "\"Hello\"\\n' > .factory/features/hello.md\n");
        begin("");
        QVERIFY(!crew->state()["guided"].toBool());
        crew->introduce();
        crew->introduce();
        QCOMPARE(crew->state()["jobs"].toList().size(), 1);
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("permit"));
        agree();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(item()["title"].toString(), QString("Greeting"));
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
        QVERIFY(crew->accept());
        QVERIFY(crew->state()["guided"].toBool());
        QCOMPARE(read(dir->filePath("asks")), QByteArray("missing"));
    }
    void aGuideTheAppCantFollowGoesBack() {
        put("code.txt", "good\n");
        save();
        bot("mkdir -p .factory/features\n"
            "echo '{\"start\":\"/usr/bin/python3 app.py\"}' > .factory/project.json\n");
        begin("");
        crew->introduce();
        crew->start();
        settle();
        QTRY_COMPARE(told("The app", "sent back"), 2);
        rest();
        QCOMPARE(standing(1), QString("broken"));
        QVERIFY(read(dir->filePath("tasks")).contains("doesn't list any features"));
    }
    void onlyAWarning() {
        begin("make", Mode::warn);
        bot("echo bad > code.txt\n");
        work();
        agree();
        QCOMPARE(tests(), Result::fail);
        QVERIFY(job(1)["ready"].toBool());
        QTRY_VERIFY_WITH_TIMEOUT(merged()["proven"].toBool(), 120000);
    }
    void testFilesAreRecognised() {
        QCOMPARE(testFiles({"src/a.js", "src/a.test.js", "tests/x.txt", "contest.py", "test_a.py",
                            "a_test.go", "latest/news.md", "spec/b.rb", "attests.c", "conftest.py"}),
                 QStringList({"src/a.test.js", "tests/x.txt", "test_a.py", "a_test.go", "spec/b.rb",
                              "conftest.py"}));
    }
};
QTEST_GUILESS_MAIN(ExamsTest)
#include "exams.moc"
