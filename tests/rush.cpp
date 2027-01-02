#include "exam.hpp"
#include "patient.hpp"
using namespace live;
using policy::Result;
class RushTest final : public QObject {
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> dir;
    QString repo;
    std::unique_ptr<Rush> rush;
    std::shared_ptr<Chrome> chrome;
    QString git(const QStringList &args) const {
        QProcess p;
        p.start("/usr/bin/git",
                QStringList{"-C", repo, "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                            "-c", "commit.gpgsign=false"} +
                    args);
        p.waitForFinished();
        return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    }
    void put(const QString &name, const QByteArray &text) const {
        QVERIFY(QDir().mkpath(QFileInfo(repo + "/" + name).path()));
        QFile f(repo + "/" + name);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(text) == text.size());
    }
    QString save() const {
        git({"add", "-A"});
        git({"commit", "-q", "--allow-empty", "-m", "x"});
        return git({"rev-parse", "HEAD"});
    }
    QString site(const QByteArray &body, const QByteArray &type = "text/html") const {
        put("page.html", body);
        put("app.py", "import http.server, os\n"
                      "count = 0\n"
                      "class H(http.server.BaseHTTPRequestHandler):\n"
                      "    def log_message(self, *a): pass\n"
                      "    def do_GET(self):\n"
                      "        global count\n"
                      "        if self.path == '/stop': os._exit(1)\n"
                      "        if self.path == '/count': count += 1\n"
                      "        self.send_response(500 if self.path == '/broken' else 200)\n"
                      "        self.send_header('content-type', '" +
                          type +
                          "')\n"
                          "        self.end_headers()\n"
                          "        self.wfile.write(str(count).encode() if self.path == '/count' else "
                          "open('page.html','rb').read())\n"
                          "http.server.ThreadingHTTPServer(('127.0.0.1', int(os.environ['PORT'])), "
                          "H).serve_forever()\n");
        put(".factory/project.json", R"({"start":"/usr/bin/python3 app.py"})");
        put(".factory/features/a.md",
            "# Books\n\nLists books.\n\n## Try it\n\n- open /\n- see \"Books\"\n\n## Traps\n\nNone.\n");
        return save();
    }
    static QByteArray books(const QByteArray &script, const QByteArray &more = {}) {
        return "<!doctype html><title>Books</title><h1>Books</h1><input id=n aria-label=Title>"
               "<button id=a>Add</button>" +
               more + "<p id=o></p><script>" + script + "</script>";
    }
    void go(int budget = 6000, std::vector<Act> replay = {}) {
        rush = std::make_unique<Rush>(
            Journey{{{}, repo, "HEAD"}, readGuide(repo, "HEAD"), {}, {}, 60000, 5000, false, chrome}, 7,
            budget, std::move(replay));
        QSignalSpy done(rush.get(), &Rush::finished);
        rush->start();
        QVERIFY(done.count() || done.wait(120000));
    }
    QStringList steps() const {
        QStringList all;
        if (rush->broke())
            for (const auto &act : rush->broke()->steps)
                all << act.line;
        return all;
    }
    Tryout examine(const QString &base, const QStringList &files, int budget = 6000,
                   std::vector<Act> replay = {}) {
        Subject subject{{{}, repo, git({"rev-parse", "HEAD"})}, base};
        subject.files = files;
        subject.guide = readGuide(repo, "HEAD");
        subject.tests = false;
        subject.rush = budget;
        subject.replay = std::move(replay);
        subject.chrome = chrome;
        Exam exam(std::move(subject));
        QSignalSpy done(&exam, &Exam::finished);
        exam.start();
        if (!done.count() && !done.wait(150000))
            QTest::qFail("The exam never finished", __FILE__, __LINE__);
        return exam.tryout();
    }
    static const inline QByteArray careful = "a.onclick=()=>{if(n.value.trim())o.textContent=n.value}";
    static const inline QByteArray careless =
        "a.onclick=()=>{if(!n.value)throw new TypeError('no title');o.textContent=n.value}";
  private slots:
    void initTestCase() {
        if (!Browser::find().isEmpty())
            chrome = std::make_shared<Chrome>();
    }
    void cleanupTestCase() {
        rush.reset();
        chrome.reset();
    }
    void init() {
        if (Browser::find().isEmpty())
            QSKIP("No browser");
        dir = std::make_unique<QTemporaryDir>();
        repo = QFileInfo(dir->path()).canonicalFilePath() + "/repo";
        QVERIFY(QDir().mkpath(repo));
        git({"init", "-q", "-b", "main"});
    }
    void cleanup() {
        rush.reset();
    }
    void findsTheShortestWay() {
        site(books(careless));
        go();
        QVERIFY(rush->ran() && rush->broke());
        QCOMPARE(steps(), QStringList{"click \"Add\""});
        QVERIFY(rush->broke()->note.contains("no title"));
    }
    void pressesTwiceInARow() {
        site(books("let busy=false;a.onclick=()=>{if(busy)throw new Error('twice');busy=true;"
                   "setTimeout(()=>busy=false,250)}"));
        go();
        QCOMPARE(steps(), (QStringList{"click \"Add\"", "click \"Add\""}));
    }
    void typesAwkwardThings() {
        site(books("a.onclick=()=>{if(n.value.length>1000)throw new Error('too long')}"));
        go(15000);
        QCOMPARE(steps(), (QStringList{"type 5000 letters into \"Title\"", "click \"Add\""}));
    }
    void aStoppedProjectIsAProblem() {
        site(books("a.onclick=()=>fetch('/stop')"));
        go();
        QCOMPARE(steps(), QStringList{"click \"Add\""});
        QCOMPARE(rush->broke()->note, QString("The project stopped."));
    }
    void aServerErrorIsAProblem() {
        site(books("a.onclick=()=>fetch('/broken')"));
        go();
        QCOMPARE(steps(), QStringList{"click \"Add\""});
        QCOMPARE(rush->broke()->note, QString("The project answered with error 500."));
    }
    void aBlankPageIsAProblem() {
        site(books("a.onclick=()=>document.body.replaceChildren()"));
        go();
        QCOMPARE(steps(), QStringList{"click \"Add\""});
        QCOMPARE(rush->broke()->note, QString("The page went blank."));
    }
    void aGoodSiteIsLeftAlone() {
        site(books(careful + ";setTimeout(()=>{throw new Error('always')},50)",
                   "<a href='https://example.com'>Away</a><a href=/>Home</a>"));
        go(5000);
        QVERIFY(rush->ran());
        QVERIFY2(!rush->broke(), qPrintable(rush->broke() ? rush->broke()->note : QString()));
        QVERIFY2(rush->presses() > 30, qPrintable(QString::number(rush->presses())));
    }
    void aProblemMustRepeat() {
        site(books("a.onclick=async()=>{const r=await fetch('/count');if(await r.text()==='60')"
                   "throw new Error('once')}"));
        go(12000);
        QVERIFY(rush->ran() && !rush->broke());
        QVERIFY(rush->presses() > 60);
    }
    void stepsCanBeTriedOnAnotherVersion() {
        const std::vector<Act> add{{Act::click, "Add", {}, "click \"Add\""}};
        site(books(careless));
        go(6000, add);
        QVERIFY(rush->broke());
        site(books(careful));
        go(6000, add);
        QVERIFY(rush->ran() && !rush->broke());
    }
    void staysOutOfTheWay_data() {
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<QByteArray>("type");
        QTest::addColumn<QByteArray>("guide");
        const QByteArray start = R"({"start":"/usr/bin/python3 app.py"})";
        QTest::newRow("nothing to press")
            << QByteArray("<h1>Books</h1>") << QByteArray("text/html") << start;
        QTest::newRow("an API") << QByteArray(R"({"books":[]})") << QByteArray("application/json")
                                << start;
        QTest::newRow("a command-line tool")
            << books(careless) << QByteArray("text/html") << QByteArray(R"({"run":"cat page.html"})");
        QTest::newRow("no guide") << books(careless) << QByteArray("text/html") << QByteArray();
    }
    void staysOutOfTheWay() {
        QFETCH(QByteArray, body);
        QFETCH(QByteArray, type);
        QFETCH(QByteArray, guide);
        site(body, type);
        if (guide.isEmpty())
            QVERIFY(QDir(repo + "/.factory").removeRecursively());
        else
            put(".factory/project.json", guide);
        save();
        go();
        QVERIFY(!rush->ran() && !rush->broke());
        QCOMPARE(rush->presses(), 0);
    }
    void aNewProblemGoesBack() {
        const auto base = site(books(careful));
        site(books(careless));
        const auto seen = examine(base, {"page.html"});
        QCOMPARE(seen.result, Result::fail);
        QCOMPARE(seen.tried.back().title, QString("Random clicking"));
        QVERIFY(seen.tried.back().note.endsWith(
            "no title. To see it, open the first page, then click \"Add\"."));
        QVERIFY(seen.output.join('\n').contains("no title"));
    }
    void anOldProblemDoesntBlock() {
        const auto base = site(books(careless));
        site(books(careless, "<b>New</b>"));
        const auto seen = examine(base, {"page.html"});
        QCOMPARE(seen.result, Result::pass);
        QCOMPARE(seen.tried.back().result, Result::skipped);
        QVERIFY(seen.tried.back().note.startsWith("This was there before this job. "));
    }
    void aCleanRunSaysHowMuchWasTried() {
        const auto base = site(books(careful));
        site(books(careful, "<b>New</b>"));
        const auto seen = examine(base, {"page.html"}, 3000);
        QCOMPARE(seen.result, Result::pass);
        QVERIFY(seen.tried.back().note.startsWith("Pressed and typed at random "));
    }
    void oldStepsAreTriedFirst() {
        const auto base = site(books(careful));
        site(books("a.onclick=()=>{if(n.value==='rare')throw new Error('still broken')}"));
        const std::vector<Act> rare{{Act::type, "rare", "Title", "type \"rare\" into \"Title\""},
                                    {Act::click, "Add", {}, "click \"Add\""}};
        const auto seen = examine(base, {"page.html"}, 1, rare);
        QCOMPARE(seen.result, Result::fail);
        QCOMPARE(seen.broke, rare);
        site(books(careful, "<b>Fixed</b>"));
        const auto fixed = examine(base, {"page.html"}, 1000, rare);
        QCOMPARE(fixed.result, Result::pass);
        QVERIFY(fixed.tried.back().note.startsWith("Pressed and typed at random "));
    }
    void onlyWordsChanged() {
        const auto base = site(books(careless));
        put("README.md", "Hi\n");
        save();
        const auto seen = examine(base, {"README.md"});
        QCOMPARE(seen.result, Result::pass);
        QCOMPARE(seen.tried.size(), size_t(1));
    }
};
QTEST_GUILESS_MAIN(RushTest)
#include "rush.moc"
