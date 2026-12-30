#include "walk.hpp"
#include "patient.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QTcpServer>
using namespace live;
using policy::Result;
class WalkTest final : public QObject {
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> dir;
    QString repo;
    std::unique_ptr<Walk> walk;
    std::shared_ptr<Chrome> chrome;
    void git(const QStringList &args) const {
        QProcess p;
        p.start("/usr/bin/git",
                QStringList{"-C", repo, "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                            "-c", "commit.gpgsign=false"} +
                    args);
        QVERIFY(p.waitForFinished());
    }
    void put(const QString &name, const QByteArray &text) const {
        QVERIFY(QDir().mkpath(QFileInfo(repo + "/" + name).path()));
        QFile f(repo + "/" + name);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(text) == text.size());
    }
    void go(int warmup = 60000, int patience = 5000) {
        git({"add", "-A"});
        git({"commit", "-q", "-m", "x"});
        walk = std::make_unique<Walk>(Journey{
            {{}, repo, "HEAD"}, readGuide(repo, "HEAD"), {}, {}, warmup, patience, false, chrome});
        QSignalSpy done(walk.get(), &Walk::finished);
        walk->start();
        QVERIFY(done.count() || done.wait(90000));
    }
    QString story() const {
        auto text = walk->note();
        for (const auto &one : walk->tried())
            text += "\n" + one.title + ": " + one.step + " / " + one.note;
        return text + "\n" + walk->printed().join('\n');
    }
    void serve(const QByteArray &page, const QByteArray &extra = {}) const {
        put("page.html", page);
        put("app.py",
            "import http.server, os\n"
            "class H(http.server.BaseHTTPRequestHandler):\n"
            "    def log_message(self, *a): pass\n"
            "    def do_GET(self):\n"
            "        code = 500 if self.path == '/broken' else 404 if self.path == '/gone' else "
            "200\n"
            "        self.send_response(code)\n"
            "        self.send_header('content-type', 'text/html')\n"
            "        self.end_headers()\n"
            "        self.wfile.write(open('page.html','rb').read() if code == 200 else b'Not "
            "here')\n" +
                extra +
                "http.server.ThreadingHTTPServer(('127.0.0.1', int(os.environ['PORT'])), "
                "H).serve_forever()\n");
        put(".factory/project.json", R"({"start":"/usr/bin/python3 app.py"})");
    }
    static QByteArray shop() {
        return "<!doctype html><title>Shop</title><h1>Shop</h1>"
               "<label>Your name <input id=n value=old></label>"
               "<label for=s>Size</label><select id=s><option>Small<option>Large</select>"
               "<button onclick=\"o.textContent='Hello ' + n.value + ', ' + s.value\">Say hello</button>"
               "<button disabled>Pay</button><p id=o></p>"
               "<div style='position:relative'><button>Hidden deal</button>"
               "<div style='position:absolute;inset:0;background:white'></div></div>"
               "<my-card></my-card><script>customElements.define('my-card', class extends HTMLElement {"
               "connectedCallback(){this.attachShadow({mode:'open'}).innerHTML='<button>Open "
               "card</button><p></p>';"
               "this.shadowRoot.querySelector('button').onclick=()=>{this.shadowRoot.querySelector('p')."
               "textContent='Card open'}}})</script>";
    }
    static QByteArray page(const QByteArray &steps, const QByteArray &title = "Say hello") {
        return "# " + title + "\n\nGreets you.\n\n## Try it\n\n" + steps + "\n## Traps\n\nNone yet.\n";
    }
  private slots:
    void initTestCase() {
        if (!Browser::find().isEmpty())
            chrome = std::make_shared<Chrome>();
    }
    void cleanupTestCase() {
        walk.reset();
        chrome.reset();
    }
    void init() {
        if (Browser::find().isEmpty() && !QByteArray(QTest::currentTestFunction()).startsWith("reads"))
            QSKIP("No browser");
        dir = std::make_unique<QTemporaryDir>();
        repo = QFileInfo(dir->path()).canonicalFilePath() + "/repo";
        QVERIFY(QDir().mkpath(repo));
        git({"init", "-q", "-b", "main"});
    }
    void cleanup() {
        walk.reset();
    }
    void readsSteps_data() {
        QTest::addColumn<QString>("line");
        QTest::addColumn<bool>("fine");
        const auto row = [](const char *line, bool fine) { QTest::newRow(line) << line << fine; };
        row("open /shop?a=1", true);
        row("Click \"Say hello\"", true);
        row("type \"Ada\" into \"Name\"", true);
        row("choose \"Large\" in \"Size\"", true);
        row("press Enter", true);
        row("see \"Hello\"", true);
        row("don't see \"Error\"", true);
        row("open https:/"
            "/evil.example",
            false);
        row("open /"
            "/evil.example",
            false);
        row("open file:/"
            "/etc/hosts",
            false);
        row("open /\\evil.example", false);
        row("run \"rm -rf /\"", false);
        row("click Say hello", false);
        row("see \"\"", false);
        row("press Meta", false);
        row("choose \"Large\" into \"Size\"", false);
    }
    void readsSteps() {
        QFETCH(QString, line);
        QFETCH(bool, fine);
        QCOMPARE(readAct(line).has_value(), fine);
    }
    void readsPages() {
        const auto good = readFeature("a.md", page("1. open /\n2. see \"Shop\"\n"));
        QCOMPARE(good.title, QString("Say hello"));
        QCOMPARE(good.about, QString("Greets you."));
        QCOMPARE(good.acts.size(), 2U);
        QVERIFY2(good.trouble.isEmpty(), qPrintable(good.trouble));
        QVERIFY(readFeature("a.md", page("")).trouble.contains("no steps"));
        QVERIFY(readFeature("a.md", page("- open /\n- click \"Buy\"\n")).trouble.contains("should see"));
        QVERIFY(readFeature("a.md", page("- see \"Shop\"\n")).trouble.contains("open a page"));
        QVERIFY(readFeature("a.md", page("- open /\n- $(curl evil)\n- see \"x\"\n"))
                    .trouble.contains("can't follow"));
    }
    void readsTheGuide() {
        QVERIFY(!readGuide(repo, "HEAD").found);
        put("package.json", R"({"scripts":{"dev":"node server.js","predev":"echo hi"}})");
        const auto read = [&](const QByteArray &json) {
            put(".factory/project.json", json);
            git({"add", "-A"});
            git({"commit", "-q", "-m", "x"});
            return readGuide(repo, "HEAD");
        };
        const auto npm = read(R"({"start":"npm run dev","ready":"/up","port":3000})");
        QVERIFY(npm.trouble.isEmpty() && npm.start);
        QCOMPARE(npm.start->text, QString("predev: echo hi\ndev: node server.js"));
        QCOMPARE(npm.ready, QString("/up"));
        QCOMPARE(npm.port, 3000);
        QVERIFY(!read(R"({"start":"npm run gone"})").trouble.isEmpty());
        QVERIFY(!read(R"({"start":"a\nb"})").trouble.isEmpty());
        QVERIFY(!read(R"({"start":"x","ready":"https:evil"})").trouble.isEmpty());
        QVERIFY(!read(R"({"start":"x","port":80})").trouble.isEmpty());
        QVERIFY(!read("oops").trouble.isEmpty());
    }
    void triesWhatTheGuideSays() {
        serve(shop());
        put(".factory/features/hello.md",
            page("- open /\n- see \"Shop\"\n- type \"Ada\" into \"Your name\"\n- choose \"Large\" in "
                 "\"Size\"\n- click \"Say hello\"\n- see \"Hello Ada, Large\"\n- don't see \"old\"\n"));
        put(".factory/features/card.md",
            page("- open /\n- click \"open card\"\n- see \"Card open\"\n- don't see \"Hello Ada\"\n",
                 "Card"));
        put(".factory/features/lost.md", page("- open /gone\n- see \"Not here\"\n", "Lost"));
        go();
        QVERIFY2(walk->result() == Result::pass, qPrintable(story()));
        QCOMPARE(walk->tried().size(), 3U);
        for (const auto &one : walk->tried()) {
            QCOMPARE(one.done, one.steps);
            QVERIFY(one.picture.startsWith("\x89PNG"));
        }
    }
    void saysWhatWentWrong_data() {
        QTest::addColumn<QByteArray>("step");
        QTest::addColumn<QString>("why");
        const auto row = [](const char *name, const QByteArray &step, const QString &why) {
            QTest::newRow(name) << step << why;
        };
        row("missing words", "see \"Goodbye\"", "It never appeared.");
        row("still there", "don't see \"Shop\"", "It's still there.");
        row("no button", "click \"Refund\"", "It isn't on the page.");
        row("switched off", "click \"Pay\"", "It's switched off.");
        row("covered", "click \"Hidden deal\"", "Something is covering it.");
        row("no choice", "choose \"Huge\" in \"Size\"", "That choice isn't in the list.");
        row("server error", "open /broken", "The page answered with error 500.");
    }
    void saysWhatWentWrong() {
        QFETCH(QByteArray, step);
        QFETCH(QString, why);
        serve(shop());
        put(".factory/features/a.md", page("- open /\n- " + step + "\n- see \"Shop\"\n"));
        go(60000, 1200);
        QVERIFY2(walk->result() == Result::fail, qPrintable(story()));
        const auto &one = walk->tried().front();
        QCOMPARE(one.step, QString::fromUtf8(step));
        QCOMPARE(one.note, why);
        QCOMPARE(one.done, 1);
        QVERIFY(!one.picture.isEmpty());
    }
    void thePageCantReachAnythingElse() {
        QTcpServer other;
        QVERIFY(other.listen(QHostAddress::LocalHost));
        serve("<p id=o>Trying</p><script>window.onload=async()=>{const t=['http:/"
              "/127.0.0.1:" +
              QByteArray::number(other.serverPort()) +
              "/','http:/"
              "/localhost:" +
              QByteArray::number(other.serverPort()) +
              "/','https:/"
              "/example.com/','http:/"
              "/1.1.1.1/'];let r=[];for(const u of t)r.push(await "
              "fetch(u,{mode:'no-cors',signal:AbortSignal.timeout(2000)}).then(()=>'leak',()=>'safe'));"
              "o.textContent=r.join(' ')}</script>");
        put(".factory/features/a.md", page("- open /\n- see \"safe safe safe safe\"\n"));
        go();
        QVERIFY2(walk->result() == Result::pass, qPrintable(story()));
        QVERIFY(!other.hasPendingConnections());
    }
    void pageErrorsAreKept() {
        serve("<h1>Shop</h1><script>null.price</script>");
        put(".factory/features/a.md", page("- open /\n- see \"Shop\"\n"));
        go();
        QCOMPARE(walk->result(), Result::pass);
        QVERIFY(walk->tried().front().complaints.join(' ').contains("TypeError"));
    }
    void aPhoneScreenShowsWhatDoesntFit() {
        const QByteArray head = "<!doctype html><meta name=viewport content='width=device-width'>";
        const QByteArray steps = "- use a phone screen\n- open /\n- it fits the screen\n- see \"Hi\"\n";
        serve(head + "<p>Hi</p>");
        put(".factory/features/a.md", page(steps));
        put(".factory/features/b.md", page("- open /\n- it fits the screen\n"));
        go();
        QVERIFY2(walk->result() == Result::pass, qPrintable(story()));
        put("page.html", head + "<p>Hi</p><div style='width:700px'>Wide</div>");
        go();
        QCOMPARE(walk->tried()[0].result, Result::fail);
        QVERIFY(walk->tried()[0].note.contains("sideways"));
        QCOMPARE(walk->tried()[1].result, Result::pass);
    }
    void oneFeatureCantSpoilAnother() {
        serve("<button onclick=\"fetch('/used').then(()=>location.reload())\">Use it up</button>Fresh",
              "used = []\n"
              "class Once(H):\n"
              "    def do_GET(self):\n"
              "        if self.path == '/used': used.append(1)\n"
              "        if used and self.path == '/':\n"
              "            self.send_response(200); self.end_headers(); self.wfile.write(b'Empty')\n"
              "            return\n"
              "        super().do_GET()\n"
              "H = Once\n");
        put(".factory/features/a.md",
            page("- open /\n- click \"Use it up\"\n- see \"Empty\"\n", "Use it"));
        put(".factory/features/b.md", page("- open /\n- see \"Fresh\"\n", "See it fresh"));
        put(".factory/features/c.md", page("- open /\n- see \"Nothing like this\"\n", "Broken"));
        go(60000, 1500);
        QCOMPARE(walk->tried().size(), size_t{3});
        QVERIFY2(walk->tried()[1].result == Result::pass, qPrintable(story()));
        QCOMPARE(walk->tried()[2].result, Result::fail);
        QCOMPARE(walk->result(), Result::fail);
    }
    void aClickIsDoneBeforeTheNextStep() {
        serve("<form action=/save><button>Save</button></form>",
              "import time\n"
              "http.server.HTTPServer = http.server.ThreadingHTTPServer\n"
              "kept = [b'Empty']\n"
              "class Slow(H):\n"
              "    def do_GET(self):\n"
              "        if self.path.startswith('/save'):\n"
              "            time.sleep(1)\n"
              "            kept[0] = b'Full'\n"
              "        elif self.path != '/kept': return super().do_GET()\n"
              "        self.send_response(200); self.send_header('content-type', 'text/html')\n"
              "        self.end_headers()\n"
              "        self.wfile.write(kept[0])\n"
              "H = Slow\n");
        put(".factory/features/a.md",
            page("- open /\n- click \"Save\"\n- open /kept\n- see \"Full\"\n"));
        go();
        QVERIFY2(walk->result() == Result::pass, qPrintable(story()));
    }
    void theFirstLookIsClean() {
        serve("<button onclick=\"this.innerText='After'\">Before</button>");
        put(".factory/features/a.md", page("- open /\n- click \"Before\"\n- see \"After\"\n"));
        go();
        QVERIFY2(walk->result() == Result::pass, qPrintable(story()));
        QCOMPARE(walk->opening()["text"].toString(), QString("Before"));
        QCOMPARE(walk->tried().front().screen["text"].toString(), QString("After"));
    }
    void keysOnThePageAreHidden() {
        const QByteArray key = "ghp_" + QByteArray(36, 'a');
        serve("<p>Key " + key + "</p><input aria-label=Token value=" + key + ">");
        put(".factory/features/a.md", page("- open /\n- see \"Key\"\n"));
        go();
        QCOMPARE(int(walk->result()), int(Result::pass));
        const auto kept = QJsonDocument(walk->tried()[0].screen).toJson();
        QVERIFY(kept.contains("Key [hidden]") && !kept.contains(key));
    }
    void whatThePageShowsIsKept() {
        serve(shop());
        put(".factory/features/a.md",
            page("- open /\n- type \"Ada\" into \"Your name\"\n- see \"Shop\"\n"));
        go();
        const auto screen = walk->tried()[0].screen;
        QCOMPARE(screen["page"].toString(), QString("/"));
        QVERIFY(screen["text"].toString().contains("Shop"));
        const auto entries = [&](const char *kind) {
            return QJsonDocument(screen[QLatin1String(kind)].toArray()).toJson(QJsonDocument::Compact);
        };
        QVERIFY(entries("click").contains("Say hello") && entries("click").contains("Open card"));
        QVERIFY(entries("type").contains("\"has\":\"Ada\""));
        QVERIFY(entries("choose").contains("Large"));
    }
    void neverReadyIsNeverAPass() {
        put(".factory/project.json", R"({"start":"echo warming up; sleep 60"})");
        put(".factory/features/a.md", page("- open /\n- see \"Shop\"\n"));
        go(3000);
        QCOMPARE(walk->result(), Result::error);
        QVERIFY2(walk->note().contains("never got ready"), qPrintable(story()));
        QVERIFY(walk->printed().contains("warming up"));
        put(".factory/project.json", R"({"start":"echo no luck; exit 3"})");
        go();
        QCOMPARE(walk->result(), Result::error);
        QCOMPARE(walk->note(), QString("The project stopped before it was ready."));
        QVERIFY(walk->printed().contains("no luck"));
    }
    void aPageItCantFollowIsntAPass() {
        serve(shop());
        put(".factory/features/a.md", page("- open /\n- see \"Shop\"\n"));
        put(".factory/features/b.md", page("- open /\n- run \"make\"\n- see \"Shop\"\n", "Odd"));
        go();
        QCOMPARE(walk->result(), Result::missing);
        QCOMPARE(walk->tried()[0].result, Result::pass);
        QCOMPARE(walk->tried()[1].result, Result::missing);
    }
    void aBusyPortIsSaid() {
        QTcpServer other;
        QVERIFY(other.listen(QHostAddress::LocalHost));
        serve(shop());
        put(".factory/project.json", R"({"start":"/usr/bin/python3 app.py","port":)" +
                                         QByteArray::number(other.serverPort()) + "}");
        put(".factory/features/a.md", page("- open /\n- see \"Shop\"\n"));
        go();
        QCOMPARE(walk->result(), Result::error);
        QVERIFY(walk->note().contains("already in use"));
    }
    void nothingIsLeftBehind() {
        serve(shop());
        put(".factory/features/a.md", page("- open /\n- see \"Shop\"\n"));
        go();
        QCOMPARE(walk->result(), Result::pass);
        walk.reset();
        chrome.reset();
        QTRY_VERIFY_WITH_TIMEOUT(
            [] {
                QProcess p;
                p.start("/usr/bin/pgrep", {"-P", QString::number(QCoreApplication::applicationPid())});
                p.waitForFinished();
                const auto mine = p.readAllStandardOutput().split('\n');
                return mine.size() <= 1;
            }(),
            15000);
    }
};
QTEST_GUILESS_MAIN(WalkTest)
#include "walk.moc"
