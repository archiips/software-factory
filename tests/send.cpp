#include "bench.hpp"
#include "browser.hpp"
class SendTest final : public Bench {
    Q_OBJECT
    QString shop;
    QString here;
    static QByteArray git(const QString &folder, const QStringList &args) {
        QProcess process;
        process.start("/usr/bin/git",
                      QStringList{"-C", folder, "-c", "user.name=Me", "-c", "user.email=me@localhost"} +
                          args);
        process.waitForFinished(20000);
        return process.readAllStandardOutput().trimmed();
    }
    QString hub() const {
        return here + "/hub/me/shop.git";
    }
    QByteArray heads() const {
        return git(hub(), {"for-each-ref", "--format=%(refname:lstrip=2)", "refs/heads"});
    }
    QByteArray text(const QString &name) const {
        QFile file(here + "/" + name);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }
    QVariantMap github() const {
        return crew->state()["github"].toMap();
    }
    void copy(const QString &from, const QString &to) {
        QVERIFY(QFile::copy(QStringLiteral(QT_TESTCASE_SOURCEDIR "/tests/") + from, here + "/" + to));
        QVERIFY(QFile::setPermissions(here + "/" + to, QFile::ReadOwner | QFile::ExeOwner));
    }
    void open() {
        crew.reset();
        crew = std::make_unique<Crew>(
            here + "/jobs.sqlite", here + "/root",
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {"0"}},
            here + "/offline.sqlite",
            std::vector<Maker>{{"codex",
                                "Codex",
                                "OpenAI",
                                {QCoreApplication::applicationDirPath() + "/hand_agent",
                                 {"codex", here + "/codex"},
                                 true,
                                 60000}}},
            Post{here + "/gh", "file://" + here + "/hub/"});
        crew->choose("shop");
        crew->hire({"codex"});
    }
    void plan() {
        crew->add({{"title", "List the hours"},
                   {"goal", "Ask @someone, see #4"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}}});
        crew->start();
    }
    void work() {
        plan();
        QTRY_VERIFY_WITH_TIMEOUT(!crew->state()["merged"].toMap().isEmpty(), 30000);
    }
    void save(const QString &file, const QByteArray &what) {
        write(shop + "/" + file, what);
        git(shop, {"add", "-f", file});
        git(shop, {"commit", "-qm", "Mine"});
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        here = QFileInfo(dir->path()).canonicalFilePath();
        shop = here + "/shop";
        QVERIFY(Workspaces::sample(shop, "README.md", "Mine\n"));
        QVERIFY(QDir().mkpath(hub()));
        git(hub(), {"init", "-q", "--bare", "--initial-branch", "main"});
        git(shop, {"remote", "add", "origin", "file://" + hub()});
        git(shop, {"push", "-q", "origin", "main"});
        copy("fake_codex.sh", "codex");
        copy("fake_gh.sh", "gh");
        write(here + "/work", "write");
        office::Store db(here + "/offline.sqlite");
        db.enroll({"shop", "Shop", shop, false});
        policy::Draft draft;
        draft[policy::Id::tests] = {policy::Mode::guide, policy::Check::none};
        QVERIFY(db.activate("shop", 0, draft, "Start"));
        open();
    }
    void cleanup() {
        crew.reset();
    }
    void whatWasTriedIsInThePullRequest() {
        if (Browser::find().isEmpty())
            QSKIP("No browser");
        save("app.py", "import http.server, os\n"
                       "class H(http.server.SimpleHTTPRequestHandler):\n"
                       "    def log_message(self, *a): pass\n"
                       "http.server.HTTPServer(('127.0.0.1', int(os.environ['PORT'])), "
                       "H).serve_forever()\n");
        save("index.html", "<h1>Bread</h1>");
        QVERIFY(QDir().mkpath(shop + "/.factory/features"));
        save(".factory/project.json", R"({"start":"/usr/bin/python3 app.py"})");
        save(".factory/features/a.md", "# Bread\n\n## Try it\n\n- open /\n- see \"Bread\"\n");
        save(".factory/features/b.md", "# Cake @me\n\n## Try it\n\n- open /\n- see \"Cake\"\n");
        git(shop, {"push", "-q", "origin", "main"});
        crew->deliver(true);
        plan();
        QTRY_VERIFY(!crew->state()["ask"].toMap()["items"].toList().isEmpty());
        QVERIFY(text("body").isEmpty());
        crew->permit({"/usr/bin/python3 app.py"});
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 90000);
        const auto body = text("body");
        QVERIFY2(body.contains("- [x] Tried like a user: Bread\n"), body.constData());
        QVERIFY2(body.contains("- [ ] Tried like a user: Cake"), body.constData());
        QVERIFY(body.contains("already like that before"));
        QVERIFY(!body.contains("@me"));
        QVERIFY(body.contains("The app tried this like a user would."));
        QVERIFY(!body.contains("Checked by The app"));
    }
    void whatAJobSaysIsCheckedToo() {
        const QString key = "ghp_" + QString(36, 'b');
        crew->deliver(true);
        crew->add({{"title", "List the hours"},
                   {"goal", "Use " + key + " to look them up"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}}});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(!trouble().isEmpty(), 30000);
        QVERIFY2(trouble().contains("password or key in what a job says"), qPrintable(trouble()));
        QVERIFY(!trouble().contains(key));
        QVERIFY(!heads().contains("software-factory/"));
    }
    void endToEnd() {
        const auto before = git(hub(), {"rev-parse", "main"});
        const auto mine = git(shop, {"rev-parse", "HEAD"});
        QCOMPARE(github()["repo"], QVariant("me/shop"));
        QCOMPARE(github()["chosen"], QVariant(false));
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        QCOMPARE(trouble(), QString());
        QVERIFY(job(1)["link"].toString().endsWith("/pull/1"));
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        QCOMPARE(git(hub(), {"rev-parse", "main"}), before);
        QCOMPARE(git(shop, {"rev-parse", "HEAD"}), mine);
        QVERIFY(!QFile::exists(shop + "/hours.md"));
        QVERIFY(heads().contains("software-factory/list-the-hours-"));
        const auto body = text("body");
        QVERIFY(body.contains("Checked by") && body.contains("- [x]") && body.contains("Ada"));
        QVERIFY(!body.contains("@someone") && !body.contains("#4"));
        QVERIFY(body.contains("Nobody has run this."));
        QCOMPARE(github()["advice"].toMap().value(job(1)["link"].toString()).toString(),
                 QString("Nobody has run this. Try it yourself first."));
        QVERIFY(!body.contains("Look closely") && !body.contains("Look at all of it"));
        const auto branch = heads().split('\n').last();
        git(hub(), {"update-ref", "refs/heads/main", "refs/heads/" + branch});
        write(here + "/pull", "MERGED");
        write(shop + "/.DS_Store", "Finder");
        open();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        QVERIFY(QFile::exists(shop + "/hours.md"));
        QVERIFY(github()["news"].toString().contains("up to date"));
        QVERIFY(github()["links"].toStringList().isEmpty());
        crew->add({{"title", "Again"},
                   {"owner", "Bo"},
                   {"paths", QStringList{"empty.txt", "README.md", "logo.png"}}});
        write(here + "/work", "mixed");
        write(here + "/pull", "OPEN");
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(ending(2), int(Ending::proposed), 30000);
        QVERIFY(QFile::exists(shop + "/README.md"));
    }
    void closedWorkIsLeftOut() {
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        write(here + "/pull", "CLOSED");
        open();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::dropped), 30000);
        QVERIFY(!QFile::exists(shop + "/hours.md"));
        QVERIFY(job(1)["unexplained"].toBool());
        crew->complain(1, "Not needed");
        crew.reset();
        const auto all = office::Store(here + "/jobs.sqlite").corrections("shop");
        QCOMPARE(all.size(), size_t(1));
        QVERIFY(!all.front().commit.isEmpty());
        QCOMPARE(all.front().files, QStringList{"hours.md"});
    }
    void adviceIsWithdrawnWhenItChanges() {
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        const auto advice = [&] {
            return github()["advice"].toMap().value(job(1)["link"].toString()).toString();
        };
        QVERIFY(advice().startsWith("Nobody has run this."));
        const auto branch = QString::fromUtf8(heads().split('\n').last());
        const auto mine = here + "/mine";
        git(here, {"clone", "-q", "-b", branch, "file://" + hub(), mine});
        git(mine, {"commit", "-q", "--allow-empty", "-m", "More"});
        git(mine, {"push", "-q", "origin", "HEAD:refs/heads/" + branch});
        open();
        QTRY_VERIFY_WITH_TIMEOUT(advice().startsWith("It changed on GitHub"), 30000);
        QCOMPARE(ending(1), int(Ending::proposed));
        open();
        QVERIFY(advice().startsWith("It changed on GitHub"));
    }
    void yourEditsAreNoticed_data() {
        QTest::addColumn<QStringList>("subjects");
        QTest::addColumn<QString>("why");
        QTest::addColumn<bool>("rewritten");
        QTest::newRow("said why") << QStringList{"Update hours.md", "Use 24-hour times"}
                                  << "Use 24-hour times" << false;
        QTest::newRow("said nothing") << QStringList{"Update hours.md"} << "" << false;
        QTest::newRow("untouched") << QStringList{} << "" << false;
        QTest::newRow("updated from main") << QStringList{} << "" << false;
        QTest::newRow("rewritten") << QStringList{"Start over"} << "" << true;
    }
    void yourEditsAreNoticed() {
        QFETCH(QStringList, subjects);
        QFETCH(QString, why);
        QFETCH(bool, rewritten);
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        const auto branch = QString::fromUtf8(heads().split('\n').last());
        const auto sent = git(hub(), {"rev-parse", branch});
        const auto mine = here + "/mine";
        git(here, {"clone", "-q", "file://" + hub(), mine});
        if (QByteArray(QTest::currentDataTag()) == "updated from main") {
            write(mine + "/other.md", "Someone else's\n");
            git(mine, {"add", "-A"});
            git(mine, {"commit", "-qm", "Something else"});
            git(mine, {"checkout", "-q", branch});
            git(mine, {"merge", "-q", "--no-edit", "main"});
        }
        git(mine, {"checkout", "-q", rewritten ? "main" : branch});
        for (const auto &subject : subjects) {
            write(mine + "/hours.md", subject.toUtf8());
            git(mine, {"add", "-A"});
            git(mine, {"commit", "-qm", subject});
        }
        git(mine, {"push", "-q", "origin", "HEAD:refs/pull/1/head", "HEAD:refs/heads/main"});
        write(here + "/pull", "MERGED");
        open();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        const bool noticed = !subjects.isEmpty() && !rewritten;
        QCOMPARE(job(1)["unexplained"].toBool(), noticed && why.isEmpty());
        if (noticed && why.isEmpty()) {
            crew->complain(1, "Times need to be clearer");
            QVERIFY(!job(1)["unexplained"].toBool());
        }
        crew.reset();
        office::Store db(here + "/jobs.sqlite");
        const auto how = QJsonDocument::fromJson(db.setting("outcomes:shop").toUtf8()).array();
        QCOMPARE(how.size(), 1);
        QCOMPARE(how[0]["how"].toString(), QString(noticed || rewritten ? "edited" : "merged"));
        QVERIFY(!how[0]["safe"].toBool());
        const auto all = db.corrections("shop");
        QCOMPARE(all.size(), size_t(noticed ? 1 : 0));
        if (!noticed)
            return;
        QCOMPARE(all.front().words, why.isEmpty() ? QString("Times need to be clearer") : why);
        QCOMPARE(all.front().commit, QString::fromUtf8(sent));
        QCOMPARE(all.front().files, QStringList{"hours.md"});
    }
    void unsavedFilesAreLeftAlone() {
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        git(hub(), {"update-ref", "refs/heads/main", "refs/heads/" + heads().split('\n').last()});
        write(here + "/pull", "MERGED");
        write(shop + "/README.md", "Half written\n");
        open();
        QTRY_VERIFY_WITH_TIMEOUT(github()["news"].toString().contains("git pull"), 30000);
        QCOMPARE(read(shop + "/README.md"), QByteArray("Half written\n"));
    }
    void asksFirst() {
        crew->deliver(false);
        work();
        QVERIFY(!text("ghcalls").contains("pr "));
        QCOMPARE(ending(1), int(Ending::finished));
        write(here + "/pull", "OFFLINE");
        crew->offer();
        QTRY_VERIFY_WITH_TIMEOUT(trouble().contains("didn't answer"), 30000);
        QCOMPARE(ending(1), int(Ending::finished));
        write(here + "/pull", "OPEN");
        crew->offer();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
    }
    void earlierRequestsAreKept() {
        crew.reset();
        office::Store(here + "/jobs.sqlite")
            .setting("sent:shop", "{\"head\":\"x\",\"link\":\"file:///a/pull/9\"}");
        open();
        QCOMPARE(github()["links"], QVariant(QStringList{"file:///a/pull/9"}));
    }
    void moreWorkJoinsTheOpenRequest() {
        save("a.md", "One\n");
        open();
        crew->send();
        QTRY_VERIFY_WITH_TIMEOUT(github()["sent"].toBool(), 30000);
        save("b.md", "Two\n");
        open();
        QVERIFY(!github()["sent"].toBool());
        crew->send();
        QTRY_VERIFY_WITH_TIMEOUT(github()["sent"].toBool(), 30000);
        QCOMPARE(heads().split('\n').size(), 2);
        QCOMPARE(text("ghcalls").count("pr create"), 1);
    }
    void undoPutsThingsBack_data() {
        QTest::addColumn<QString>("why");
        QTest::newRow("clean") << "";
        QTest::newRow("later work") << "Later work changed the same lines";
        QTest::newRow("not here yet") << "git pull";
        QTest::newRow("unsaved") << "unsaved changes";
    }
    void undoPutsThingsBack() {
        QFETCH(QString, why);
        const QByteArray row = QTest::currentDataTag();
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        const auto merge = [&] {
            const auto branch = QString::fromUtf8(heads().split('\n').last());
            const auto tip = git(hub(), {"rev-parse", branch});
            const auto made =
                git(hub(), {"commit-tree", tip + "^{tree}", "-p", "main", "-p", tip, "-m", "Merge"});
            git(hub(), {"update-ref", "refs/heads/main", made});
            write(here + "/pull", "MERGED");
        };
        merge();
        if (row == "not here yet")
            save("mine.md", "Mine\n");
        open();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        const auto offered = [&] {
            QList<int> ids;
            for (const auto &one : github()["undo"].toList())
                ids.append(one.toMap()["job"].toInt());
            return ids;
        };
        QCOMPARE(offered(), QList<int>{1});
        QVERIFY(!job(1)["unexplained"].toBool());
        if (row == "later work")
            save("hours.md", "Closed\n");
        if (row == "unsaved")
            write(shop + "/hours.md", "Half done");
        const auto before = git(shop, {"rev-parse", "HEAD"});
        crew->undo(7);
        crew->undo(1);
        if (!why.isEmpty()) {
            QVERIFY2(crew->state()["trouble"].toString().contains(why),
                     qPrintable(crew->state()["trouble"].toString()));
            QCOMPARE(crew->state()["jobs"].toList().size(), 1);
            QCOMPARE(offered(), QList<int>{1});
            QCOMPARE(git(shop, {"rev-parse", "HEAD"}), before);
            return;
        }
        QCOMPARE(crew->state()["trouble"].toString(), QString());
        QVERIFY(offered().isEmpty());
        crew->undo(1);
        QCOMPARE(crew->state()["jobs"].toList().size(), 2);
        QCOMPARE(job(2)["title"].toString(), QString("Undo List the hours"));
        git(hub(), {"update-ref", "-d", "refs/heads/" + heads().split('\n').last()});
        write(here + "/pull", "OPEN");
        QTRY_COMPARE_WITH_TIMEOUT(ending(2), int(Ending::proposed), 30000);
        QVERIFY(text("body").contains("Undo List the hours"));
        QVERIFY(text("body").contains("Done by the app."));
        QVERIFY(QFile::exists(shop + "/hours.md"));
        merge();
        open();
        QTRY_COMPARE_WITH_TIMEOUT(ending(2), int(Ending::accepted), 30000);
        QVERIFY(!QFile::exists(shop + "/hours.md"));
        QVERIFY(offered().isEmpty());
        QVERIFY(job(1)["unexplained"].toBool());
        crew.reset();
        office::Store db(here + "/jobs.sqlite");
        const auto how = QJsonDocument::fromJson(db.setting("outcomes:shop").toUtf8()).array();
        QCOMPARE(how[0]["how"].toString(), QString("undone"));
    }
    void provenWorkIsCalledSafe() {
        if (Browser::find().isEmpty())
            QSKIP("No browser");
        crew.reset();
        {
            using namespace policy;
            office::Store db(here + "/offline.sqlite");
            policy::Draft wanted;
            wanted[Id::tests] = {Mode::require, Check::behavior};
            QVERIFY(db.activate("shop", db.revision("shop"), wanted, "Tests",
                                R"({"behavior":{"kind":"make","target":"test","label":"make test"}})"));
        }
        save("Makefile", "test:\n\t@grep -q . README.md && echo '# tests 1' && echo '# pass 1'\n");
        save("app.py", "import http.server, os\n"
                       "class H(http.server.SimpleHTTPRequestHandler):\n"
                       "    def log_message(self, *a): pass\n"
                       "http.server.HTTPServer(('127.0.0.1', int(os.environ['PORT'])), "
                       "H).serve_forever()\n");
        save("index.html", "<h1>Bread</h1>");
        QVERIFY(QDir().mkpath(shop + "/.factory/features"));
        save(".factory/project.json", R"({"start":"/usr/bin/python3 app.py"})");
        save(".factory/features/a.md", "# Bread\n\n## Try it\n\n- open /\n- see \"Bread\"\n");
        git(shop, {"push", "-q", "origin", "main"});
        write(here + "/tester", "");
        open();
        crew->deliver(true);
        plan();
        QTRY_VERIFY(!crew->state()["ask"].toMap()["items"].toList().isEmpty());
        QStringList asked;
        for (const auto &item : crew->state()["ask"].toMap()["items"].toList())
            asked.append(item.toMap()["text"].toString());
        crew->permit(asked);
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 90000);
        const auto body = text("body");
        QVERIFY2(body.contains("- [x] The project's tests\n"), body.constData());
        QVERIFY2(!body.contains("- [x] \n") && !body.contains("- [ ]"), body.constData());
        QVERIFY2(body.contains("Safe to merge."), body.constData());
        QCOMPARE(github()["safe"].toStringList(), QStringList{job(1)["link"].toString()});
        crew->merge(job(1)["link"].toString());
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        const auto old = heads().split('\n').last();
        git(hub(), {"update-ref", "-d", "refs/heads/" + old});
        write(here + "/pull", "OPEN");
        crew->undo(1);
        QTRY_COMPARE_WITH_TIMEOUT(ending(2), int(Ending::proposed), 90000);
        const auto undone = text("body");
        QVERIFY2(undone.contains("Safe to merge. This puts the project back exactly as it was"),
                 undone.constData());
        QVERIFY2(!undone.contains("- [ ]"), undone.constData());
    }
    void mergingIsExact_data() {
        QTest::addColumn<QString>("how");
        QTest::addColumn<bool>("sound");
        QTest::addColumn<QString>("said");
        QTest::newRow("merged") << "" << true << "";
        QTest::newRow("not called safe") << "" << false << "";
        QTest::newRow("changed at the last moment") << "late" << true << "GitHub hasn't merged it";
        QTest::newRow("main moved") << "main" << true << "Your main branch changed";
        QTest::newRow("refused") << "refuse" << true << "GitHub hasn't merged it";
        QTest::newRow("answer lost") << "lost" << true << "GitHub stopped answering";
    }
    void mergingIsExact() {
        QFETCH(QString, how);
        QFETCH(bool, sound);
        QFETCH(QString, said);
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        const auto link = job(1)["link"].toString();
        const auto branch = QString::fromUtf8(heads().split('\n').last());
        const auto mine = here + "/mine";
        git(here, {"clone", "-q", "file://" + hub(), mine});
        if (how == "main") {
            git(mine, {"commit", "-q", "--allow-empty", "-m", "Elsewhere"});
            git(mine, {"push", "-q", "origin", "main"});
        }
        if (how == "late") {
            git(mine, {"checkout", "-q", branch});
            git(mine, {"commit", "-q", "--allow-empty", "-m", "Late"});
            git(mine, {"push", "-q", "origin", "HEAD:refs/heads/spare"});
            write(here + "/newer", git(mine, {"rev-parse", "HEAD"}));
        }
        write(here + "/merging", how.toUtf8());
        const auto before = git(hub(), {"rev-parse", "main"});
        crew.reset();
        if (sound) {
            office::Store db(here + "/jobs.sqlite");
            auto kept = QJsonDocument::fromJson(db.setting("sent:shop").toUtf8()).object();
            auto all = kept["pulls"].toArray();
            auto one = all[0].toObject();
            one["advice"] = "Safe to merge. Everything was tried.";
            all[0] = one;
            kept["pulls"] = all;
            db.setting("sent:shop", QJsonDocument(kept).toJson(QJsonDocument::Compact));
        }
        open();
        QCOMPARE(github()["safe"].toStringList(), sound ? QStringList{link} : QStringList{});
        crew->merge("https://elsewhere/pull/2");
        QVERIFY(!github()["merging"].toBool());
        crew->merge(link);
        QCOMPARE(github()["merging"].toBool(), sound);
        QVERIFY(!github()["sending"].toBool());
        QTRY_VERIFY_WITH_TIMEOUT(!github()["merging"].toBool(), 30000);
        const auto after = git(hub(), {"rev-parse", "main"});
        const auto asked = text("ghcalls").count("pr merge");
        if (!sound) {
            QCOMPARE(asked, 0);
            QCOMPARE(after, before);
            return;
        }
        QCOMPARE(asked, how == "main" ? 0 : 1);
        QCOMPARE(after != before, how.isEmpty() || how == "lost");
        if (how.isEmpty()) {
            QCOMPARE(ending(1), int(Ending::accepted));
            QVERIFY(github()["news"].toString().contains("up to date"));
            QCOMPARE(git(shop, {"rev-parse", "HEAD"}), after);
            return;
        }
        QVERIFY2(crew->state()["trouble"].toString().contains(said),
                 qPrintable(crew->state()["trouble"].toString()));
        QCOMPARE(ending(1), int(Ending::proposed));
        QCOMPARE(github()["safe"].toStringList().isEmpty(), how == "late" || how == "main");
        if (how == "lost") {
            open();
            QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
            QCOMPARE(text("ghcalls").count("pr merge"), 1);
        }
    }
    void mergedWorkIsNoticed() {
        save("a.md", "One\n");
        save("login.js", "go()\n");
        open();
        crew->send();
        QTRY_VERIFY_WITH_TIMEOUT(github()["sent"].toBool(), 30000);
        QVERIFY(text("body").contains("This changes sign-in or permissions (login.js)."));
        git(shop, {"push", "-q", "file://" + hub(), "main"});
        write(here + "/pull", "MERGED");
        open();
        QTRY_VERIFY_WITH_TIMEOUT(github()["news"].toString().contains("Merged"), 30000);
        QCOMPARE(github()["ahead"], QVariant(0));
    }
    void secretsStayHome_data() {
        QTest::addColumn<QString>("file");
        QTest::addColumn<QByteArray>("what");
        QTest::newRow("token") << "a.txt" << QByteArray("x = ghp_") + QByteArray(36, 'a');
        QTest::newRow("name") << "token.txt" << QByteArray("hello");
        QTest::newRow("value from .env") << "a.py" << QByteArray("p = 'correct horse'");
        QTest::newRow("database") << "b.py" << QByteArray("postgres://me:hunter2x@db/x");
    }
    void secretsStayHome() {
        QFETCH(QString, file);
        QFETCH(QByteArray, what);
        write(shop + "/.git/info/exclude", ".env\n");
        write(shop + "/.env", "DB_PASSWORD=\"correct horse\"\n");
        save(file, what);
        git(shop, {"rm", "-q", file});
        git(shop, {"commit", "-qm", "Gone"});
        save("fine.md", "Fine\n");
        open();
        crew->send();
        QTRY_VERIFY_WITH_TIMEOUT(!crew->state()["trouble"].toString().isEmpty(), 30000);
        const auto said = crew->state()["trouble"].toString();
        QVERIFY2(said.startsWith("Nothing was sent") && said.contains(file), qPrintable(said));
        QVERIFY(!said.contains(QString::fromUtf8(what)));
        QCOMPARE(heads(), QByteArray("main"));
        QVERIFY(!text("ghcalls").contains("pr "));
    }
    void offlineChangesNothing() {
        write(here + "/pull", "OFFLINE");
        save("a.md", "One\n");
        open();
        crew->send();
        QTRY_VERIFY_WITH_TIMEOUT(crew->state()["trouble"].toString().contains("didn't answer"), 30000);
        QCOMPARE(heads(), QByteArray("main"));
        QCOMPARE(github()["ahead"], QVariant(1));
    }
    void onlyRealAddressesCount() {
        const Post real{"gh"};
        for (const auto &[address, name] :
             std::vector<std::pair<QString, QString>>{{"https://github.com/me/shop.git", "me/shop"},
                                                      {"git@github.com:me/shop.git", "me/shop"},
                                                      {"https://key@github.com/me/shop", "me/shop"},
                                                      {"https://github.com.evil.example/me/shop", ""},
                                                      {"https://gitlab.com/me/shop", ""}}) {
            git(shop, {"remote", "set-url", "origin", address});
            const auto found = outgoing(shop, real);
            QCOMPARE(found ? found->repo : QString(), name);
        }
    }
};
QTEST_GUILESS_MAIN(SendTest)
#include "send.moc"
