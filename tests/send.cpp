#include "bench.hpp"
#include "browser.hpp"
#include "secrets.hpp"
class SendTest final : public Bench {
    Q_OBJECT
    QString shop;
    QString here;
    int calm = 0;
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
    void open(const QString &where = "shop") {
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
            Post{here + "/gh", "file://" + here + "/hub/", calm});
        crew->choose(where);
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
    void approve() const {
        office::Store db(here + "/jobs.sqlite");
        auto kept = QJsonDocument::fromJson(db.setting("sent:shop").toUtf8()).object();
        auto all = kept["pulls"].toArray();
        auto one = all[0].toObject();
        one["advice"] = "Safe to merge. Everything was tried.";
        all[0] = one;
        kept["pulls"] = all;
        db.setting("sent:shop", QJsonDocument(kept).toJson(QJsonDocument::Compact));
    }
    void remember(const QStringList &past) const {
        QJsonArray all;
        for (const auto &how : past)
            all.append(QJsonObject{{"link", "x"}, {"safe", true}, {"how", how}, {"by", "you"}});
        office::Store(here + "/jobs.sqlite")
            .setting("outcomes:shop", QJsonDocument(all).toJson(QJsonDocument::Compact));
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
    void namesAreCheckedToo() {
        const QByteArray key = "ghp_" + QByteArray(36, 'b');
        QCOMPARE(live::leaks("diff --git a/x b/x\n+++ b/x\n@@ -0,0 +1 @@\n+hi\ndiff --git a/" + key +
                                 " b/" + key + "\nnew file mode 100644\n",
                             {}),
                 QStringList{"a file name"});
        QCOMPARE(
            live::leaks("diff --git \"a/o\\\"k/.env\" \"b/o\\\"k/.env\"\n+++ \"b/o\\\"k/.env\"\n", {}),
            QStringList{"o\"k/.env"});
        QCOMPARE(
            live::leaks("+++ b/correct-horse.md\n@@ -0,0 +1 @@\n+correct-horse\n", {"correct-horse"}),
            QStringList{"[hidden].md"});
    }
    void whatAJobSaysIsCheckedToo_data() {
        QTest::addColumn<QString>("key");
        QTest::addColumn<bool>("known");
        QTest::newRow("looks like a key") << "ghp_" + QString(36, 'b') << true;
        QTest::newRow("only in your settings") << "correct-horse-battery" << false;
    }
    void whatAJobSaysIsCheckedToo() {
        QFETCH(QString, key);
        QFETCH(bool, known);
        save(".gitignore", ".env\n");
        git(shop, {"push", "-q", "origin", "main"});
        write(shop + "/.env", "API_PASSWORD=correct-horse-battery\n");
        crew->deliver(true);
        crew->add({{"title", "List the hours"},
                   {"goal", "Use " + key + " to look them up"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"hours.md"}}});
        crew->start();
        if (known) {
            QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
            QVERIFY2(text("body").contains("[hidden]"), text("body"));
            QVERIFY(!text("body").contains(key.toUtf8()));
            return;
        }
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
        QVERIFY(body.contains("Checked by") && body.contains("- [x]") &&
                body.contains("Built by a bot") && !body.contains("Ada"));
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
    void sentBackWorkIsRemembered_data() {
        QTest::addColumn<bool>("again");
        QTest::addColumn<QString>("how");
        QTest::newRow("first try") << false << "merged";
        QTest::newRow("sent back") << true << "sent back";
    }
    void sentBackWorkIsRemembered() {
        QFETCH(bool, again);
        QFETCH(QString, how);
        work();
        if (again) {
            crew->redo(1, "Say it shorter");
            QVERIFY(crew->state()["merged"].toMap().isEmpty());
        }
        QTRY_VERIFY_WITH_TIMEOUT(crew->state()["merged"].toMap()["proven"].toBool(), 30000);
        crew->deliver(true);
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        write(here + "/pull", "MERGED");
        git(hub(), {"update-ref", "refs/heads/main", QString::fromUtf8(heads().split('\n').last())});
        open();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        crew.reset();
        const auto all = QJsonDocument::fromJson(
                             office::Store(here + "/jobs.sqlite").setting("outcomes:shop").toUtf8())
                             .array();
        QCOMPARE(all.size(), 1);
        QCOMPARE(all[0][u"how"].toString(), how);
    }
    void sentWorkCanStillBeChanged() {
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        const auto link = job(1)["link"].toString();
        const auto branch = QString::fromUtf8(heads().split('\n').last());
        const auto first = git(hub(), {"rev-parse", branch});
        const auto main = git(hub(), {"rev-parse", "main"});
        crew->redo(1);
        QCOMPARE(ending(1), int(Ending::proposed));
        crew->unfold(1);
        QCOMPARE(crew->state()["opened"].toMap()["files"].toList().size(), 1);
        QVERIFY(crew->state()["opened"].toMap()["known"].toBool());
        write(here + "/work", "more");
        crew->redo(1, "Add Sunday");
        QCOMPARE(trouble(), QString());
        QCOMPARE(job(1)["phase"].toInt(), int(Phase::running));
        QVERIFY(github()["safe"].toStringList().isEmpty());
        const auto inbox = crew->state()["inbox"].toMap();
        QVERIFY(inbox["needs"].toList().isEmpty());
        QCOMPARE(inbox["moving"].toList().size(), 1);
        crew->merge(link);
        QCOMPARE(git(hub(), {"rev-parse", "main"}), main);
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        QTRY_VERIFY_WITH_TIMEOUT(!github()["sending"].toBool(), 30000);
        const auto next = git(hub(), {"rev-parse", branch});
        QVERIFY(next != first);
        QCOMPARE(git(hub(), {"merge-base", first, next}), first);
        QVERIFY(git(hub(), {"show", next + ":hours.md"}).contains("Sunday"));
        QCOMPARE(github()["links"].toStringList(), QStringList{link});
        QCOMPARE(text("ghcalls").count("pr create"), 1);
        QVERIFY(text("body").contains("Then asked for: Add Sunday"));
        QCOMPARE(git(shop, {"status", "--porcelain"}), QString());
    }
    void otherProjectsAreWatchedToo() {
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        QVERIFY(Workspaces::sample(here + "/cafe", "README.md", "Mine\n"));
        {
            office::Store db(here + "/offline.sqlite");
            db.enroll({"cafe", "Cafe", here + "/cafe", false});
            QVERIFY(db.activate("cafe", 0, {}, "Start"));
        }
        crew->choose("cafe");
        const auto inbox = [&](const QString &part) {
            return crew->state()["inbox"].toMap()[part].toList();
        };
        QCOMPARE(crew->state()["project"].toMap()["id"].toString(), QString("cafe"));
        QCOMPARE(inbox("needs").size(), 1);
        QCOMPARE(inbox("needs")[0].toMap()["project"].toString(), QString("shop"));
        QVERIFY(!inbox("needs")[0].toMap()["safe"].toBool());
        git(hub(), {"update-ref", "refs/heads/main", "refs/heads/" + heads().split('\n').last()});
        write(here + "/pull", "MERGED");
        open("cafe");
        QTRY_VERIFY_WITH_TIMEOUT(inbox("needs").isEmpty(), 30000);
        QCOMPARE(inbox("landed").size(), 1);
        const auto landed = inbox("landed")[0].toMap();
        QCOMPARE(landed["title"].toString(), QString("List the hours"));
        QCOMPARE(landed["project"].toString(), QString("shop"));
        QVERIFY(!landed["alone"].toBool() && landed["when"].toLongLong() > 0);
        QVERIFY(QFile::exists(shop + "/hours.md"));
        QVERIFY(!QFile::exists(here + "/cafe/hours.md"));
        QVERIFY(github()["news"].toString().isEmpty());
        crew->choose("shop");
        QCOMPARE(ending(1), int(Ending::accepted));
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
    void movedMainIsTestedAgain_data() {
        QTest::addColumn<QString>("file");
        QTest::addColumn<bool>("busy");
        QTest::newRow("elsewhere") << "other.md" << false;
        QTest::newRow("same lines") << "hours.md" << false;
        QTest::newRow("unsaved here") << "other.md" << true;
    }
    void movedMainIsTestedAgain() {
        QFETCH(QString, file);
        QFETCH(bool, busy);
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        const auto link = job(1)["link"].toString();
        const auto branch = QString::fromUtf8(heads().split('\n').last());
        const auto first = git(hub(), {"rev-parse", branch});
        const auto mine = here + "/mine";
        git(here, {"clone", "-q", "file://" + hub(), mine});
        write(mine + "/" + file, "Someone else's\n");
        git(mine, {"add", "-A"});
        git(mine, {"commit", "-qm", "Elsewhere"});
        git(mine, {"push", "-q", "origin", "main"});
        const auto main = git(hub(), {"rev-parse", "main"});
        crew.reset();
        approve();
        if (busy)
            write(shop + "/draft.md", "Mine\n");
        open();
        crew->renew(link);
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        crew->merge(link);
        QTRY_VERIFY_WITH_TIMEOUT(!github()["merging"].toBool(), 30000);
        const auto advice = [&] { return github()["advice"].toMap().value(link).toString(); };
        if (busy) {
            QCOMPARE(github()["stale"].toStringList(), QStringList{link});
            crew->renew(link);
            QVERIFY(crew->state()["trouble"].toString().contains("git pull"));
            QCOMPARE(github()["stale"].toStringList(), QStringList{link});
            QVERIFY(QFile::remove(shop + "/draft.md"));
            git(shop, {"merge", "-q", "--ff-only", "origin/main"});
            crew->renew(link);
        }
        if (file == "hours.md") {
            QVERIFY2(advice().contains("same lines in hours.md"), qPrintable(advice()));
            QCOMPARE(git(hub(), {"rev-parse", branch}), first);
            QVERIFY(crew->state()["merged"].toMap().isEmpty());
        } else {
            QTRY_VERIFY_WITH_TIMEOUT(git(hub(), {"rev-parse", branch}) != first, 30000);
            QTRY_VERIFY_WITH_TIMEOUT(!github()["sending"].toBool(), 30000);
            QCOMPARE(git(hub(), {"merge-base", main, branch}), main);
            QCOMPARE(git(hub(), {"merge-base", first, branch}), first);
            QCOMPARE(github()["links"].toStringList(), QStringList{link});
            QVERIFY2(advice().startsWith("Nobody has run this."), qPrintable(advice()));
            QVERIFY(crew->state()["merged"].toMap().isEmpty());
        }
        QCOMPARE(git(shop, {"rev-parse", "HEAD"}), main);
        QCOMPARE(git(hub(), {"rev-parse", "main"}), main);
        QCOMPARE(ending(1), int(Ending::proposed));
        QCOMPARE(text("ghcalls").count("pr merge"), 0);
    }
    void trustIsEarnedAndLost_data() {
        QTest::addColumn<QStringList>("past");
        QTest::addColumn<bool>("earned");
        const QStringList good(5, "merged");
        QTest::newRow("new") << QStringList{} << false;
        QTest::newRow("four") << good.mid(1) << false;
        QTest::newRow("five") << good << true;
        QTest::newRow("edited last") << good + QStringList{"edited"} << false;
        QTest::newRow("sent back last") << good + QStringList{"sent back"} << false;
        QTest::newRow("undone among them") << good.mid(3) + QStringList{"undone"} + good.mid(2) << false;
        QTest::newRow("closed long ago") << QStringList{"closed"} + good << true;
    }
    void trustIsEarnedAndLost() {
        QFETCH(QStringList, past);
        QFETCH(bool, earned);
        crew.reset();
        remember(past);
        open();
        QVERIFY(!github()["earned"].toBool());
        crew->trust(true);
        QVERIFY(!github()["trusted"].toBool());
        crew->deliver(true);
        QCOMPARE(github()["earned"].toBool(), earned);
        QCOMPARE(github()["record"].toMap()["called"].toInt(), past.size());
        QCOMPARE(github()["record"].toMap()["missed"].toInt(),
                 past.size() - past.count("merged") - past.count("sent back"));
        crew->trust(true);
        QCOMPARE(github()["trusted"].toBool(), earned);
        crew->hold(true);
        QVERIFY(github()["held"].toBool());
        open();
        QVERIFY(github()["held"].toBool());
        QCOMPARE(github()["trusted"].toBool(), earned);
        crew->hold(false);
        QVERIFY(!github()["held"].toBool());
        crew->deliver(false);
        QVERIFY(!github()["trusted"].toBool());
    }
    void riskyWorkWaitsEvenWhenTrusted() {
        crew.reset();
        remember(QStringList(5, "merged"));
        open();
        crew->deliver(true);
        crew->trust(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        QVERIFY(!github()["merging"].toBool());
        QCOMPARE(text("ghcalls").count("pr merge"), 0);
        QCOMPARE(github()["trusted"].toBool(), true);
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
    void provenWorkIsCalledSafe_data() {
        QTest::addColumn<bool>("alone");
        QTest::addColumn<bool>("broken");
        QTest::newRow("you merge") << false << false;
        QTest::newRow("the app merges") << true << false;
        QTest::newRow("an old problem") << false << true;
    }
    void provenWorkIsCalledSafe() {
        QFETCH(bool, alone);
        QFETCH(bool, broken);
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
        if (broken)
            save(".factory/features/b.md",
                 "# Cake\n\n## Try it\n\n- open /\n- see \"Cake\"\n\n## Broken today\n\nNo cake yet.\n");
        git(shop, {"push", "-q", "origin", "main"});
        write(here + "/tester", "");
        if (alone)
            remember(QStringList(5, "merged"));
        open();
        crew->deliver(true);
        if (alone) {
            QVERIFY(github()["earned"].toBool());
            crew->trust(true);
            QVERIFY(github()["trusted"].toBool() && !github()["earned"].toBool());
        }
        plan();
        QTRY_VERIFY(!crew->state()["ask"].toMap()["items"].toList().isEmpty());
        QStringList asked;
        for (const auto &item : crew->state()["ask"].toMap()["items"].toList())
            asked.append(item.toMap()["text"].toString());
        crew->permit(asked);
        if (alone) {
            QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 90000);
            QCOMPARE(github()["news"].toString(), "The project on this Mac is up to date.");
            const auto told = "The app merged \"" + job(1)["title"].toString() + "\".";
            QCOMPARE(github()["alone"].toString(), told);
            open();
            QCOMPARE(github()["alone"].toString(), told);
            crew->greet();
            QCOMPARE(github()["alone"].toString(), QString());
            QCOMPARE(github()["record"].toMap()["called"].toInt(), 6);
            QCOMPARE(github()["record"].toMap()["missed"].toInt(), 0);
            QCOMPARE(text("ghcalls").count("pr merge"), 1);
            QVERIFY(text("body").contains("Safe to merge."));
            return;
        }
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 90000);
        const auto body = text("body");
        QVERIFY2(body.contains("- [x] The project's tests\n"), body.constData());
        QCOMPARE(body.contains("- Not from this work: Cake. Known problem: No cake yet."), broken);
        QVERIFY2(!body.contains("- [x] \n") && !body.contains("- [ ]"), body.constData());
        QVERIFY2(body.contains("Safe to merge."), body.constData());
        QCOMPARE(github()["safe"].toStringList(), QStringList{job(1)["link"].toString()});
        const auto need = crew->state()["inbox"].toMap()["needs"].toList().value(0).toMap();
        QCOMPARE(need["kind"].toString(), QString("pull"));
        QCOMPARE(need["link"], job(1)["link"]);
        QVERIFY(need["safe"].toBool());
        if (broken)
            return;
        crew->merge(job(1)["link"].toString());
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        QCOMPARE(github()["alone"].toString(), QString());
        const auto old = heads().split('\n').last();
        git(hub(), {"update-ref", "-d", "refs/heads/" + old});
        write(here + "/pull", "OPEN");
        crew->undo(1);
        QTRY_COMPARE_WITH_TIMEOUT(ending(2), int(Ending::accepted), 90000);
        QCOMPARE(text("ghcalls").count("pr merge"), 2);
        QVERIFY(!QFile::exists(shop + "/hours.md"));
        QCOMPARE(github()["alone"].toString(), QString());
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
        QTest::newRow("changed at the last moment") << "late" << true << "Someone changed it on GitHub";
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
        if (how == "late") {
            git(mine, {"checkout", "-q", branch});
            git(mine, {"commit", "-q", "--allow-empty", "-m", "Late"});
            git(mine, {"push", "-q", "origin", "HEAD:refs/heads/spare"});
            write(here + "/newer", git(mine, {"rev-parse", "HEAD"}));
        }
        write(here + "/merging", how.toUtf8());
        const auto before = git(hub(), {"rev-parse", "main"});
        crew.reset();
        if (sound)
            approve();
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
        QCOMPARE(asked, 1);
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
        QCOMPARE(github()["safe"].toStringList().isEmpty(), how == "late");
        if (how == "lost") {
            QVERIFY(QFile::remove(here + "/silent"));
            open();
            QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
            QCOMPARE(text("ghcalls").count("pr merge"), 1);
        }
    }
    void githubsChecksComeFirst_data() {
        QTest::addColumn<QByteArray>("checks");
        QTest::addColumn<QString>("said");
        const auto done = [](const char *how) {
            return QByteArray("[{\"name\":\"build\",\"status\":\"COMPLETED\",\"conclusion\":\"") + how +
                   "\"}]";
        };
        QTest::newRow("failed") << done("FAILURE") << "A check on GitHub failed: build.";
        QTest::newRow("timed out") << done("TIMED_OUT") << "A check on GitHub failed: build.";
        QTest::newRow("running") << QByteArray(
                                        R"([{"name":"build","status":"IN_PROGRESS","conclusion":""}])")
                                 << "GitHub is still running its checks.";
        QTest::newRow("other kind") << QByteArray(R"([{"context":"deploy","state":"ERROR"}])")
                                    << "A check on GitHub failed: deploy.";
        QTest::newRow("other kind waits") << QByteArray(R"([{"context":"deploy","state":"PENDING"}])")
                                          << "GitHub is still running its checks.";
        QTest::newRow("passed") << done("SUCCESS") << "";
        QTest::newRow("skipped") << done("SKIPPED") << "";
    }
    void githubsChecksComeFirst() {
        QFETCH(QByteArray, checks);
        QFETCH(QString, said);
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        const auto link = job(1)["link"].toString();
        const auto main = git(hub(), {"rev-parse", "main"});
        crew.reset();
        approve();
        open();
        write(here + "/checks", checks);
        crew->merge(link);
        QTRY_VERIFY_WITH_TIMEOUT(!github()["merging"].toBool(), 30000);
        if (said.isEmpty()) {
            QCOMPARE(ending(1), int(Ending::accepted));
            return;
        }
        const auto calls = [&] { return text("ghcalls").count("pr merge"); };
        const auto advice = [&] { return github()["advice"].toMap().value(link).toString(); };
        QCOMPARE(calls(), 0);
        QCOMPARE(git(hub(), {"rev-parse", "main"}), main);
        QVERIFY(crew->state()["trouble"].toString().startsWith("Not merged"));
        QCOMPARE(advice(), said);
        QVERIFY(github()["safe"].toStringList().isEmpty());
        open();
        QTRY_COMPARE_WITH_TIMEOUT(advice(), said, 30000);
        QVERIFY(github()["safe"].toStringList().isEmpty());
        write(here + "/checks", "[]");
        open();
        QTRY_COMPARE_WITH_TIMEOUT(github()["safe"].toStringList(), QStringList{link}, 30000);
    }
    void theAppWaitsBeforeItMerges_data() {
        QTest::addColumn<bool>("willing");
        QTest::addColumn<bool>("held");
        QTest::addColumn<QByteArray>("checks");
        QTest::addColumn<int>("wait");
        QTest::addColumn<bool>("merges");
        const QByteArray none = "[]", red = R"([{"name":"build","conclusion":"FAILURE"}])",
                         busy = R"([{"name":"build","conclusion":""}])";
        QTest::newRow("checks passed") << true << false << none << 0 << true;
        QTest::newRow("too soon") << true << false << none << 3600000 << false;
        QTest::newRow("check failed") << true << false << red << 0 << false;
        QTest::newRow("checks running") << true << false << busy << 0 << false;
        QTest::newRow("opened before you said yes") << false << false << none << 0 << false;
        QTest::newRow("stopped") << true << true << none << 0 << false;
    }
    void theAppWaitsBeforeItMerges() {
        QFETCH(bool, willing);
        QFETCH(bool, held);
        QFETCH(QByteArray, checks);
        QFETCH(int, wait);
        QFETCH(bool, merges);
        crew.reset();
        remember(QStringList(5, "merged"));
        open();
        crew->deliver(true);
        if (willing)
            crew->trust(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        crew->trust(true);
        QVERIFY(github()["trusted"].toBool());
        crew->hold(held);
        crew.reset();
        approve();
        write(here + "/checks", checks);
        calm = wait;
        QVERIFY(QFile::remove(here + "/ghcalls"));
        open();
        if (merges)
            QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        else
            QTest::qWait(3000);
        QVERIFY(text("ghcalls").contains("pr view"));
        QCOMPARE(text("ghcalls").count("pr merge"), merges ? 1 : 0);
        QCOMPARE(text("ghcalls").contains("repo view"), merges);
        QCOMPARE(crew->state()["trouble"].toString(), QString());
        calm = 0;
    }
    void stoppingWorksDuringAMerge_data() {
        QTest::addColumn<QByteArray>("during");
        QTest::addColumn<bool>("merged");
        QTest::newRow("before GitHub was asked") << QByteArray("repo view") << false;
        QTest::newRow("after GitHub was asked") << QByteArray("pr merge") << true;
    }
    void stoppingWorksDuringAMerge() {
        QFETCH(QByteArray, during);
        QFETCH(bool, merged);
        crew.reset();
        remember(QStringList(5, "merged"));
        open();
        crew->deliver(true);
        crew->trust(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        crew.reset();
        approve();
        QFile::remove(here + "/reached");
        write(here + "/slow", during);
        const auto main = git(hub(), {"rev-parse", "main"});
        open();
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(here + "/reached"), 30000);
        QVERIFY(github()["merging"].toBool());
        crew->hold(true);
        QCOMPARE(github()["merging"].toBool(), merged);
        if (merged)
            QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        else
            QTest::qWait(4000);
        QCOMPARE(git(hub(), {"rev-parse", "main"}) != main, merged);
        QCOMPARE(ending(1), int(merged ? Ending::accepted : Ending::proposed));
        QCOMPARE(text("ghcalls").count("pr merge"), merged ? 1 : 0);
        QCOMPARE(crew->state()["trouble"].toString(), QString());
    }
    void mainIsTestedAfterASurprise_data() {
        QTest::addColumn<QByteArray>("file");
        QTest::addColumn<QByteArray>("how");
        QTest::addColumn<QString>("news");
        QTest::addColumn<QString>("trouble");
        QTest::addColumn<bool>("undone");
        QTest::newRow("still works")
            << QByteArray("other.md") << QByteArray()
            << "Merged. The app tested main again, and it works." << "" << false;
        QTest::newRow("they don't fit") << QByteArray("racer.md") << QByteArray() << ""
                                        << "The app is getting an undo ready." << true;
        QTest::newRow("a later change broke it") << QByteArray("racer.md") << QByteArray("after") << ""
                                                 << "Look at it before you merge more." << false;
    }
    void mainIsTestedAfterASurprise() {
        QFETCH(QByteArray, file);
        QFETCH(QByteArray, how);
        QFETCH(QString, news);
        QFETCH(QString, trouble);
        QFETCH(bool, undone);
        crew.reset();
        {
            using namespace policy;
            office::Store db(here + "/offline.sqlite");
            policy::Draft wanted;
            wanted[Id::tests] = {Mode::require, Check::behavior};
            QVERIFY(db.activate("shop", db.revision("shop"), wanted, "Tests",
                                R"({"behavior":{"kind":"make","target":"test","label":"make test"}})"));
        }
        save("Makefile",
             "test:\n\t@test ! -e racer.md -o ! -e hours.md && echo '# tests 1' && echo '# pass "
             "1'\n");
        git(shop, {"push", "-q", "origin", "main"});
        remember(QStringList(5, "merged"));
        open();
        crew->deliver(true);
        crew->trust(true);
        crew->hold(true);
        plan();
        QTRY_VERIFY(!crew->state()["ask"].toMap()["items"].toList().isEmpty());
        QStringList asked;
        for (const auto &item : crew->state()["ask"].toMap()["items"].toList())
            asked.append(item.toMap()["text"].toString());
        crew->permit(asked);
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 60000);
        const auto link = job(1)["link"].toString();
        crew.reset();
        approve();
        open();
        write(here + "/racer", file);
        write(here + "/merging", how);
        crew->merge(link);
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
        git(hub(), {"update-ref", "-d", "refs/heads/" + heads().split('\n').last()});
        write(here + "/pull", "OPEN");
        write(here + "/merging", "");
        crew->hold(false);
        QVERIFY2(github()["news"].toString().contains("testing it again"),
                 qPrintable(github()["news"].toString()));
        QVERIFY(QFile::exists(shop + "/" + file));
        if (trouble.isEmpty()) {
            QTRY_COMPARE_WITH_TIMEOUT(github()["news"].toString(), news, 30000);
            QCOMPARE(crew->state()["trouble"].toString(), QString());
        } else {
            QTRY_VERIFY_WITH_TIMEOUT(crew->state()["trouble"].toString().endsWith(trouble), 30000);
            QVERIFY(crew->state()["trouble"].toString().startsWith("Main broke after that merge."));
        }
        QCOMPARE(github()["trusted"].toBool(), false);
        QCOMPARE(!job(2).isEmpty(), undone);
        if (undone) {
            QTRY_COMPARE_WITH_TIMEOUT(ending(2), int(Ending::proposed), 60000);
            crew.reset();
            approve();
            open();
            QTest::qWait(2000);
            QCOMPARE(ending(2), int(Ending::proposed));
            QCOMPARE(text("ghcalls").count("pr merge"), 1);
        }
        QCOMPARE(QDir(here + "/root/jobs").entryList({"together-*"}, QDir::Dirs), QStringList());
    }
    void mergesAreNoticedWithoutChecks() {
        crew->deliver(true);
        plan();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::proposed), 30000);
        write(here + "/blind", "");
        write(here + "/pull", "MERGED");
        open();
        QTRY_COMPARE_WITH_TIMEOUT(ending(1), int(Ending::accepted), 30000);
    }
    void mergedWorkIsNoticed() {
        QVERIFY(QDir().mkpath(shop + "/.factory"));
        save(".factory/careful.txt", "# Prices\n\na.md\n");
        git(shop, {"push", "-q", "origin", "main"});
        git(shop, {"rm", "-q", ".factory/careful.txt"});
        git(shop, {"commit", "-qm", "Mine"});
        save("a.md", "One\n");
        save("login.js", "go()\n");
        open();
        crew->send();
        QTRY_VERIFY_WITH_TIMEOUT(github()["sent"].toBool(), 30000);
        QVERIFY2(
            text("body").contains("This changes sign-in or permissions (login.js), the project guide "
                                  "(.factory/careful.txt) and files you want to see first (a.md)."),
            text("body").constData());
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
