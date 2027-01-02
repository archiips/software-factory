#include "walk.hpp"
#include "patient.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QTcpServer>
#include <csignal>
#include <utility>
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
    std::shared_ptr<Chrome> freeze() {
        const auto usual = std::exchange(chrome, std::make_shared<Chrome>());
        bool answered = false;
        chrome->send({{"method", "Browser.getVersion"}}, [&](const QJsonObject &) { answered = true; });
        if (!QTest::qWaitFor([&] { return answered; }, 60000))
            QTest::qFail("The browser never started", __FILE__, __LINE__);
        else if (::kill(static_cast<pid_t>(chrome->pid()), SIGSTOP) != 0)
            QTest::qFail("The browser couldn't be frozen", __FILE__, __LINE__);
        return usual;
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
        row("post {\"title\": \"Emma to be\"} to /books", true);
        row("PUT [1, 2] to /books/1", true);
        row("delete /books/1", true);
        row("post {title: Emma} to /books", false);
        row("post Emma to /books", false);
        row("delete books", false);
        row("post {} to https:/"
            "/evil.example",
            false);
        row("delete /"
            "/evil.example",
            false);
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
        row("run", true);
        row("run add \"Buy milk\"", true);
        row("run add \"Buy milk", false);
        row("rm -rf /", false);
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
    void toolsAndPagesDontMix() {
        const auto steps = [](const char *text, bool tool) {
            return readFeature("a.md", page(text), tool).trouble;
        };
        QCOMPARE(steps("- run list\n- see \"none\"\n", true), QString());
        QVERIFY(steps("- run list\n- see \"none\"\n", false).contains("is a website"));
        QVERIFY(steps("- open /\n- see \"none\"\n", true).contains("has no pages"));
        QVERIFY(steps("- run list\n- click \"Go\"\n- see \"none\"\n", true).contains("has no pages"));
        QVERIFY(steps("- see \"none\"\n- run list\n", true).contains("first step"));
        QVERIFY(steps("- run list\n", true).contains("should see"));
        QCOMPARE(*spelled("add \"Buy  milk\" 'a \"b\"' x\"y z\" ''"),
                 (QStringList{"add", "Buy  milk", "a \"b\"", "xy z", ""}));
    }
    void aToolIsTriedToo() {
        put("todo.py",
            "import sys, os\n"
            "a = sys.argv[1:]\n"
            "if a == ['--help']: print('usage: add, list')\n"
            "elif a[0] == 'add': open('list.txt', 'a').write(a[1] + '\\n'); print('Added', a[1])\n"
            "elif a[0] == 'list': print(open('list.txt').read() if os.path.exists('list.txt') "
            "else 'Nothing yet')\n"
            "elif a[0] == 'ask': print('Got', repr(sys.stdin.read()))\n"
            "else: print('\\x1b[31mNo such thing\\x1b[0m', file=sys.stderr); sys.exit(3)\n");
        put(".factory/project.json", R"({"run":"/usr/bin/python3 todo.py"})");
        const auto one = [&](const QByteArray &name, const QByteArray &steps) {
            put(".factory/features/" + name + ".md", page(steps, name));
        };
        one("a", "- run list\n- see \"nothing yet\"\n- run add \"Buy; touch $(id) 'milk'\"\n- run list\n"
                 "- see \"Buy; touch $(id) 'milk'\"\n- don't see \"Added\"\n");
        one("b", "- run list\n- see \"Nothing yet\"\n- run ask\n- see \"Got ''\"\n");
        one("c", "- run list\n- see \"Cheese\"\n");
        one("d", "- run fly\n- see \"No such thing\"\n");
        go();
        QVERIFY2(walk->result() == Result::fail, qPrintable(story()));
        QCOMPARE(walk->opening()["text"].toString(), QString("usage: add, list"));
        const auto &all = walk->tried();
        QCOMPARE(all.size(), 4U);
        QVERIFY2(all[0].result == Result::pass, qPrintable(story()));
        QVERIFY2(all[1].result == Result::pass, qPrintable(story()));
        QCOMPARE(int(all[2].result), int(Result::fail));
        QCOMPARE(all[2].step, QString("see \"Cheese\""));
        QCOMPARE(all[2].note, QString("It never appeared."));
        QVERIFY2(all[3].result == Result::pass, qPrintable(story()));
        QCOMPARE(all[3].screen["ended"].toString(), QString("with error 3"));
        QVERIFY(all[0].picture.isEmpty());
    }
    void aToolThatHangsIsStopped() {
        put("wait.sh", "echo Hold on; [ \"$1\" = --help ] || sleep 60\n");
        put(".factory/project.json", R"({"run":"sh wait.sh"})");
        put(".factory/features/a.md", page("- run now\n- see \"Hold on\"\n"));
        git({"add", "-A"});
        git({"commit", "-q", "-m", "x"});
        Limits brief;
        brief.patience = 2000;
        walk = std::make_unique<Walk>(Journey{{{}, repo, "HEAD"}, readGuide(repo, "HEAD")}, brief);
        QSignalSpy done(walk.get(), &Walk::finished);
        walk->start();
        QVERIFY(done.count() || done.wait(30000));
        QCOMPARE(int(walk->tried()[0].result), int(Result::fail));
        QCOMPARE(walk->tried()[0].note, QString("It took too long, so it was stopped."));
        QVERIFY(walk->tried()[0].screen["text"].toString().contains("Hold on"));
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
        const auto tool = read(R"({"run":"node cli.js"})");
        QVERIFY(tool.tool && tool.trouble.isEmpty());
        QCOMPARE(tool.start->text, QString("node cli.js"));
        QVERIFY(!read(R"({"run":""})").trouble.isEmpty());
        put("Makefile", "cli:\n\techo hi\n");
        QVERIFY(read(R"({"run":"make cli"})").trouble.contains("pass words"));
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
    void anApiAddressReadsLikeAPage() {
        serve("x");
        const auto app = [&] {
            QFile f(repo + "/app.py");
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        }();
        put("app.py", QByteArray(app).replace("text/html", "application/json"));
        put("page.html", R"({"books":[{"title":"Dune","pages":412}]})");
        put(".factory/features/a.md", page("- open /books\n- see \"Emma\"\n"));
        put(".factory/features/b.md", page("- open /books\n- see \"Dune\"\n- don't see \"Emma\"\n"));
        go();
        QCOMPARE(int(walk->tried()[1].result), int(Result::pass));
        QCOMPARE(int(walk->tried()[0].result), int(Result::fail));
    }
    void anApiCanBeSentThings() {
        serve(
            "<h1>Shelf</h1><script>setInterval(() => { document.body.innerHTML = 'Mine' }, 20)</script>",
            "    def answer(self, code, value):\n"
            "        self.send_response(code)\n"
            "        self.send_header('content-security-policy', \"default-src 'none'\")\n"
            "        self.end_headers()\n"
            "        self.wfile.write(json.dumps(value).encode())\n"
            "    def do_POST(self):\n"
            "        if self.path == '/crash': return self.answer(500, {})\n"
            "        sent = json.loads(self.rfile.read(int(self.headers['content-length'])))\n"
            "        if self.headers['content-type'] != 'application/json': return self.answer(415, "
            "{})\n"
            "        if not sent.get('title'): return self.answer(400, {'error': 'It needs a title'})\n"
            "        books.append(sent['title'])\n"
            "        self.answer(201, {'title': sent['title'], 'books': len(books)})\n"
            "    def do_DELETE(self):\n"
            "        books.pop()\n"
            "        self.answer(200, {'books': len(books)})\n"
            "books = []\n"
            "import json\n");
        put(".factory/features/a.md",
            page("- post {\"title\": \"Emma to be\"} to /books\n- see \"Answered 201\"\n"
                 "- see \"title: Emma to be\"\n- post {\"title\": \"\"} to /books\n"
                 "- see \"Answered 400\"\n- see \"It needs a title\"\n- don't see \"Emma\"\n"
                 "- delete /books/1\n- see \"books: 0\"\n- open /\n- see \"Mine\"\n",
                 "Books"));
        put(".factory/features/b.md", page("- post {} to /crash\n- see \"Answered\"\n", "Crash"));
        go();
        QVERIFY2(walk->tried()[0].result == Result::pass, qPrintable(story()));
        QVERIFY(walk->tried()[0].complaints.isEmpty());
        QCOMPARE(walk->tried()[1].result, Result::fail);
        QCOMPARE(walk->tried()[1].note, QString("The project answered with error 500."));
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
    void aFrozenBrowserIsntTheProjectsFault() {
        serve("Hi");
        put(".factory/features/a.md", page("- open /\n- see \"Hi\"\n"));
        const auto usual = freeze();
        go(15000);
        auto frozen = std::exchange(chrome, usual);
        QVERIFY2(walk->result() == Result::pass, qPrintable(story()));
        QVERIFY(!frozen->alive());
        QElapsedTimer clock;
        frozen.reset();
        clock.start();
        walk.reset();
        QVERIFY2(clock.elapsed() < 8000, qPrintable(QString::number(clock.elapsed())));
    }
    void aBrowserClosedAtOnceIsGone() {
        auto brief = std::make_unique<Chrome>();
        const auto pid = static_cast<pid_t>(brief->pid());
        QCOMPARE(::kill(pid, SIGSTOP), 0);
        brief.reset();
        QTRY_VERIFY(::kill(pid, 0) != 0);
    }
    void aBrowserMayTakeLongToOpen() {
        serve("Hi");
        put(".factory/features/a.md", page("- open /\n- see \"Hi\"\n"));
        const auto usual = std::exchange(chrome, std::make_shared<Chrome>());
        const auto late = static_cast<pid_t>(chrome->pid());
        QCOMPARE(::kill(late, SIGSTOP), 0);
        QTimer::singleShot(24000, this, [late] { ::kill(late, SIGCONT); });
        go(15000);
        const auto slow = std::exchange(chrome, usual);
        QVERIFY2(walk->result() == Result::pass, qPrintable(story()));
        QVERIFY(slow->alive());
    }
    void aSlowBrowserDoesntUseUpTheProjectsTime() {
        serve("Hi", "import time\nslow = [8]\nusual = H.do_GET\n"
                    "def late(self):\n    time.sleep(slow.pop() if slow else 0)\n    usual(self)\n"
                    "H.do_GET = late\n");
        put(".factory/features/a.md", page("- open /\n- see \"Hi\"\n"));
        const auto usual = freeze();
        go(25000);
        const auto frozen = std::exchange(chrome, usual);
        QVERIFY2(walk->result() == Result::pass, qPrintable(story()));
        QVERIFY(!frozen->alive());
    }
    void itLeavesTheBrowsersUpdaterAlone() {
        QProcess ps;
        const auto listed = [&] {
            ps.start("/bin/ps", {"-o", "command=", "-p", QString::number(chrome->pid())});
            return ps.waitForFinished() ? ps.readAllStandardOutput() : QByteArray();
        };
        QTRY_VERIFY(listed().contains("--headless=new"));
        QVERIFY(listed().contains(" --disable-updater-scheduler "));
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
