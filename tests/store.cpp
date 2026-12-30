#include "store.hpp"
#include <QtTest>
using namespace office;
class StorageTests : public QObject {
    Q_OBJECT
  private slots:
    void restart() {
        QTemporaryDir temp;
        auto path = temp.filePath("test.sqlite");
        using namespace policy;
        Draft overrides{{Id::tests, {Mode::warn, Check::none}}};
        {
            Store db(path);
            QVERIFY(db.rows().empty());
            QVERIFY(db.replace(sample()) == replay(sample()));
            QVERIFY(db.replace(sample()) == replay(sample()));
            QVERIFY(db.activate("Amber", 0, overrides));
            QVERIFY(db.activate("Birch", 0, {}));
            QVERIFY(!db.activate("Amber", 0, {}));
            QVERIFY(!db.activate("Amber", 1, {{Id::tests, {Mode::require, Check::none}}}));
            QVERIFY(db.activate("Amber", 1, {}));
        }
        Store db(path);
        QVERIFY(db.rows() == replay(sample()));
        QVERIFY(db.trace() == sample());
        QCOMPARE(db.revision("Amber"), 2);
        QCOMPARE(db.revision("Birch"), 1);
        QCOMPARE(db.revision("Clone"), 0);
        QVERIFY(db.snapshot("Amber", 1) == resolve(overrides));
        QVERIFY(db.snapshot("Amber", 2) == resolve({}));
        QVERIFY(db.snapshot("Birch", 1) == resolve({}));
    }
    void migration() {
        QTemporaryDir temp;
        auto path = temp.filePath("upgrade.sqlite");
        {
            auto legacy = QSqlDatabase::addDatabase("QSQLITE", "legacy");
            legacy.setDatabaseName(path);
            QVERIFY(legacy.open());
            QSqlQuery q(legacy);
            QVERIFY(q.exec("CREATE TABLE sessions(provider TEXT,native INT,seq INT,state INT,online "
                           "INT,PRIMARY KEY(provider,native))"));
            QVERIFY(q.exec("CREATE TABLE events(id INTEGER PRIMARY KEY,provider TEXT,native INT,seq "
                           "INT,kind INT)"));
            QVERIFY(q.exec("INSERT INTO sessions VALUES('Orbit',7,1,1,1)"));
            QVERIFY(q.exec("PRAGMA user_version=1"));
        }
        QSqlDatabase::removeDatabase("legacy");
        Store db(path);
        QCOMPARE(db.rows().size(), 1u);
        QVERIFY(db.activate("Amber", 0, {}));
    }
    void trialMigration() {
        QTemporaryDir temp;
        auto path = temp.filePath("trials.sqlite");
        {
            Store db(path);
            db.pin("old", "Codex");
            db.delivered("old");
            db.pending("old", "key");
        }
        {
            auto legacy = QSqlDatabase::addDatabase("QSQLITE", "v4");
            legacy.setDatabaseName(path);
            QVERIFY(legacy.open());
            QSqlQuery q(legacy);
            QVERIFY(q.exec("ALTER TABLE trials DROP COLUMN guidance"));
            QVERIFY(q.exec("ALTER TABLE trials DROP COLUMN ended"));
            for (auto table : {"corrections", "lessons", "findings", "lineage", "works", "receipts",
                               "tasks", "rounds", "comparisons", "settings", "revisions", "projects"})
                QVERIFY(q.exec(QString("DROP TABLE ") + table));
            QVERIFY(q.exec("PRAGMA user_version=4"));
        }
        QSqlDatabase::removeDatabase("v4");
        Store db(path);
        QCOMPARE(db.lastReport(), QStringLiteral("Codex · Outcome unknown"));
        QVERIFY(!db.claim("old", "key", true));
        QCOMPARE(db.pin("new", "Codex"), policy::resolve({}).value());
    }
    void openedTogether() {
        for (int round = 0; round < 12; ++round) {
            QTemporaryDir temp;
            const auto path = temp.filePath("shared.sqlite");
            std::atomic<int> failures = 0;
            std::vector<std::unique_ptr<QThread>> threads;
            for (int i = 0; i < 4; ++i) {
                threads.emplace_back(QThread::create([&, i] {
                    try {
                        Store db(path);
                        db.setting(QString::number(i), "ready");
                        db.replace(sample());
                    } catch (const std::exception &) {
                        ++failures;
                    }
                }));
                threads.back()->start();
            }
            for (auto &t : threads)
                t->wait();
            QCOMPARE(failures.load(), 0);
        }
    }
    void projectHistory() {
        QTemporaryDir temp;
        Store db(temp.filePath("rules.sqlite"));
        db.enroll({"a", "Amber", "/work/amber", false});
        db.enroll({"b", "Birch", "/work/birch", true});
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.enroll({"c", "Copy", "/work/amber", false}));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.enroll({"c", " ", "/work/c", false}));
        db.readOnly("b", false);
        QCOMPARE(db.projects().size(), size_t(2));
        QVERIFY(!db.projects()[1].readOnly);
        const policy::Draft strict{
            {policy::Id::review, {policy::Mode::require, policy::Check::independent}}};
        QVERIFY(db.activate("a", 0, strict, "Second opinions", "{\"tests\":1}"));
        QVERIFY(db.activate("a", 1, {}, "Too slow"));
        const auto past = db.revisions("a");
        QCOMPARE(past.size(), size_t(2));
        QCOMPARE(past[0].number, 2);
        QCOMPARE(past[0].reason, QString("Too slow"));
        QVERIFY(past[0].overrides->empty());
        QVERIFY(past[1].overrides == strict);
        QCOMPARE(past[1].bindings, QByteArray("{\"tests\":1}"));
        QVERIFY(!past[1].created.isEmpty());
        QVERIFY(db.revisions("b").empty());
        db.pin("run", "Codex");
        QVERIFY(db.revisions("Disposable")[0].overrides->empty());
    }
    void receipts() {
        QTemporaryDir temp;
        Store db(temp.filePath("tasks.sqlite"));
        const Key one{"Orbit", 1};
        const Key other{"Relay", 1};
        db.enroll({"a", "Amber", "/work/amber", false});
        QVERIFY(db.activate("a", 0, {}));
        const std::vector<Task> tasks{{one, "a", 1}};
        const Receipt failed{one, policy::Check::behavior, 1, policy::Result::fail, "run"};
        db.adopt(tasks, {failed});
        QVERIFY(db.activate("a", 1, {}));
        QVERIFY(db.tasks() == tasks);
        auto retry = failed;
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.record(retry));
        retry.attempt = 3;
        retry.result = policy::Result::pass;
        db.record(retry);
        auto late = failed;
        late.attempt = 2;
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.record(late));
        auto stray = retry;
        stray.key = other;
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.record(stray));
        QVERIFY((db.receipts() == std::vector<Receipt>{failed, retry}));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.adopt({{other, "a", 9}}, {}));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.adopt({{other, "b", 1}}, {}));
        QVERIFY(db.tasks() == tasks);
        QCOMPARE(db.receipts().size(), size_t(2));
        db.adopt({{other, "a", 2}}, {});
        QVERIFY(db.receipts().empty());
    }
    void jobsFromBeforeTheChecks() {
        QTemporaryDir temp;
        const auto path = temp.filePath("jobs.sqlite");
        Work old;
        old.project = "a";
        old.title = "Old job";
        old.owner = "Ada";
        old.paths = QStringList{"a.md"};
        {
            Store db(path);
            db.enroll({"a", "Amber", "/work/amber", false});
            old.id = db.add(old);
        }
        {
            auto legacy = QSqlDatabase::addDatabase("QSQLITE", "v9");
            legacy.setDatabaseName(path);
            QVERIFY(legacy.open());
            QSqlQuery q(legacy);
            for (auto step :
                 {"DROP TABLE corrections", "DROP TABLE lessons", "DROP TRIGGER made",
                  "ALTER TABLE works DROP COLUMN maker", "ALTER TABLE works DROP COLUMN model",
                  "ALTER TABLE works DROP COLUMN effort", "DROP TABLE findings", "DROP TRIGGER agreed",
                  "ALTER TABLE works DROP COLUMN expects", "ALTER TABLE works DROP COLUMN bug",
                  "PRAGMA user_version=9"})
                QVERIFY2(q.exec(step), step);
        }
        QSqlDatabase::removeDatabase("v9");
        Store db(path);
        QCOMPARE(db.works(), std::vector<Work>{old});
        QVERIFY(db.findings().empty());
    }
    void providersChangeOnlyWhilePaused() {
        QTemporaryDir temp;
        const auto path = temp.filePath("jobs.sqlite");
        Work w;
        {
            Store db(path);
            db.enroll({"a", "Amber", "/work/amber", false});
            w.project = "a";
            w.title = "Prices";
            w.owner = "Ada";
            w.maker = "codex";
            w.model = "big";
            w.id = db.add(w);
        }
        {
            auto older = QSqlDatabase::addDatabase("QSQLITE", "v11");
            older.setDatabaseName(path);
            QVERIFY(older.open());
            QSqlQuery q(older);
            for (auto step : {"DROP TABLE corrections", "DROP TABLE lessons", "DROP TRIGGER made",
                              "CREATE TRIGGER made BEFORE UPDATE OF maker ON works WHEN OLD.rev<>0 AND "
                              "NEW.maker<>OLD.maker BEGIN SELECT RAISE(ABORT,'immutable'); END",
                              "PRAGMA user_version=11"})
                QVERIFY2(q.exec(step), step);
        }
        QSqlDatabase::removeDatabase("v11");
        Store db(path);
        QCOMPARE(db.works(), std::vector<Work>{w});
        const auto change = [&](const QString &maker) {
            auto next = w;
            next.maker = maker;
            db.save(next);
        };
        w.maker = "claude";
        w.model.clear();
        w.effort = "high";
        db.save(w);
        w.revision = 1;
        w.phase = Phase::running;
        db.save(w);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, change("codex"));
        w.phase = Phase::paused;
        db.save(w);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, change(""));
        w.maker = "codex";
        w.phase = Phase::running;
        db.save(w);
        w.phase = Phase::ended;
        db.save(w);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, change("claude"));
        QCOMPARE(db.works(), std::vector<Work>{w});
    }
    void findingsAreKept() {
        QTemporaryDir temp;
        const auto path = temp.filePath("jobs.sqlite");
        Store db(path);
        db.enroll({"a", "Amber", "/work/amber", false});
        Work w;
        w.project = "a";
        w.title = "Prices";
        w.owner = "Ada";
        w.expects = QStringList{"It adds up", "It's short"};
        w.bug = true;
        w.id = db.add(w);
        QCOMPARE(db.works(), std::vector<Work>{w});
        std::vector<Finding> round{
            {0,
             w.id,
             policy::Id::comments,
             0,
             policy::Result::fail,
             "Bo",
             "Not needed",
             {"a.py:3", "a.py:9"},
             "print"},
            {0, w.id, policy::Id::evidence, 1, policy::Result::unsure, "Bo", {}, {}, "print"}};
        db.judge(round);
        QVERIFY(round[0].id > 0 && round[1].id > round[0].id);
        QCOMPARE(Store(path).findings().size(), size_t(2));
        QCOMPARE(Store(path).findings()[0], round[0]);
        std::vector<Finding> half{round[0], round[1]};
        half[1].work = 99;
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.judge(half));
        QCOMPARE(db.findings().size(), size_t(2));
        auto other = QSqlDatabase::addDatabase("QSQLITE", "tamper");
        other.setDatabaseName(path);
        QVERIFY(other.open());
        {
            QSqlQuery q(other);
            QVERIFY(!q.exec("UPDATE findings SET result=0"));
            QVERIFY(!q.exec("DELETE FROM findings"));
            QVERIFY(!q.exec("UPDATE works SET expects=''"));
        }
        other = {};
        QSqlDatabase::removeDatabase("tamper");
    }
    void correctionsAreKept() {
        QTemporaryDir temp;
        const auto path = temp.filePath("jobs.sqlite");
        Store db(path);
        db.enroll({"a", "Amber", "/work/amber", false});
        db.enroll({"b", "Birch", "/work/birch", false});
        Work w;
        w.project = "a";
        w.title = "Prices";
        w.owner = "Ada";
        w.id = db.add(w);
        Correction c{0, w.id, "a", "Show euros", "abc", {"a.py", "b.py"}};
        c.id = db.correct(c);
        QCOMPARE(Store(path).corrections("a"), std::vector<Correction>{c});
        QVERIFY(db.corrections("b").empty());
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.correct({0, w.id, "a", " "}));
        Lesson l{0, "a", "Prices show euros"};
        l.id = db.teach(l);
        const int other = db.teach({0, "b", "Birch only"});
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.file(c.id, other));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.file(c.id, 99));
        db.file(c.id, l.id);
        QCOMPARE(db.corrections("a")[0].lesson, l.id);
        l.work = w.id;
        l.caught = "2026-12-30";
        db.save(l);
        QCOMPARE(Store(path).lessons("a"), std::vector<Lesson>{l});
        l.dropped = true;
        db.save(l);
        QVERIFY(db.lessons("a").empty());
        auto tamper = QSqlDatabase::addDatabase("QSQLITE", "tamper");
        tamper.setDatabaseName(path);
        QVERIFY(tamper.open());
        {
            QSqlQuery q(tamper);
            QVERIFY(!q.exec("UPDATE corrections SET words='x'"));
            QVERIFY(!q.exec("DELETE FROM corrections"));
            QVERIFY(!q.exec("UPDATE lessons SET project='b'"));
        }
        tamper = {};
        QSqlDatabase::removeDatabase("tamper");
    }
    void rollback() {
        QTemporaryDir temp;
        auto path = temp.filePath("test.sqlite");
        {
            Store db(path);
            db.replace(sample());
            QVERIFY(db.activate("Amber", 0, {}));
            auto fault = QSqlDatabase::addDatabase("QSQLITE", "fault");
            fault.setDatabaseName(path);
            QVERIFY(fault.open());
            QSqlQuery q(fault);
            QVERIFY(q.exec(
                "CREATE TRIGGER stop BEFORE UPDATE ON active BEGIN SELECT RAISE(ABORT,'failure'); END"));
            QVERIFY(q.exec("CREATE TRIGGER stop2 BEFORE INSERT ON sessions BEGIN SELECT "
                           "RAISE(ABORT,'failure'); END"));
            QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.replace(sample()));
            QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.activate("Amber", 1, {}));
        }
        QSqlDatabase::removeDatabase("fault");
        Store db(path);
        QVERIFY(db.rows() == replay(sample()));
        QCOMPARE(db.revision("Amber"), 1);
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.snapshot("Amber", 2));
    }
};
QTEST_GUILESS_MAIN(StorageTests)
#include "store.moc"
