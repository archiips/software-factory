#include "trial.hpp"
#include "patient.hpp"
using namespace live;
struct Bench {
    QTemporaryDir dir;
    QString db = dir.filePath("trials.sqlite"), log = dir.filePath("received.txt");
    Trial trial;
    QSignalSpy question{&trial, &Trial::question}, finished{&trial, &Trial::finished},
        unguided{&trial, &Trial::unguided};
    Bench(QString mode, bool guidance = true)
        : trial(db, [this, mode, guidance](Provider p) {
              return Runtime{QCoreApplication::applicationDirPath() + "/fake_agent",
                             {p == Provider::Codex ? "codex" : "claude", mode, log},
                             guidance};
          }) {}
    QString result() {
        if (finished.isEmpty() && !finished.wait(5000))
            return "timed out";
        return finished.first().first().toString();
    }
    QString key() {
        if (question.isEmpty() && !question.wait(5000))
            return {};
        return question.first().first().toString();
    }
    QByteArray received() const {
        QFile f(log);
        return f.open(QFile::ReadOnly) ? f.readAll() : QByteArray{};
    }
    QString ledger() const {
        return office::Store(db).lastReport();
    }
};
class TrialTest : public QObject {
    Q_OBJECT
  private slots:
    void outcomes_data() {
        QTest::addColumn<QString>("mode");
        QTest::addColumn<QString>("codex");
        QTest::addColumn<QString>("claude");
        auto row = [](const char *mode, const char *a, const char *b) {
            QTest::newRow(mode) << QString(mode) << QString::fromUtf8(a) << QString::fromUtf8(b);
        };
        row("ok", "Finished · exact match", "Finished · exact match");
        row("wrong", "Finished · check failed", "Finished · check failed");
        row("empty", "Finished · check failed", "Finished · check failed");
        row("fail", "Provider failed", "Provider failed");
        row("limit", "Provider failed · usage limit reached", "");
        row("login", "Provider failed · sign-in needed", "");
        row("drop", "Outcome unknown", "Outcome unknown");
        row("duplicate", "Finished · exact match", "Finished · exact match");
        row("interrupt", "Interrupted", "");
        row("crash", "", "Outcome unknown");
    }
    void outcomes() {
        QFETCH(QString, mode);
        QFETCH(QString, codex);
        QFETCH(QString, claude);
        for (auto provider : {Provider::Codex, Provider::Claude}) {
            auto expected = provider == Provider::Codex ? codex : claude;
            if (expected.isEmpty())
                continue;
            Bench b(mode);
            b.trial.start(provider, false);
            QCOMPARE(b.result(), expected);
            QCOMPARE(b.finished.size(), 1);
            QVERIFY(b.ledger().endsWith(expected));
            QCOMPARE(b.trial.checkPassed(), expected == QStringLiteral("Finished · exact match"));
        }
    }
    void sameRulesReachBothProviders() {
        for (auto provider : {Provider::Codex, Provider::Claude}) {
            Bench b("ok");
            b.trial.start(provider, false);
            b.result();
            auto brief =
                QString::fromStdString(policy::brief(*policy::resolve({}), policy::Scope::readOnly));
            QVERIFY(!brief.isEmpty());
            QVERIFY(b.received().contains(brief.toUtf8()));
        }
    }
    void decisions() {
        for (bool grant : {false, true}) {
            Bench b("ask");
            b.trial.start(Provider::Codex, true);
            auto key = b.key();
            QVERIFY(!key.isEmpty());
            b.trial.decide("stale", !grant);
            b.trial.decide(key, grant);
            b.trial.decide(key, !grant);
            QCOMPARE(b.result(), grant ? QStringLiteral("Finished · exact match")
                                       : QStringLiteral("Denied · check incomplete"));
            QCOMPARE(b.trial.checkPassed(), grant);
            QCOMPARE(b.received().count("\"decision\""), 1);
            QVERIFY(b.received().contains(grant ? "accept" : "decline"));
        }
    }
    void disconnectAroundDecision() {
        for (QString mode : {"ask-drop", "ask-lost"}) {
            Bench b(mode);
            b.trial.start(Provider::Codex, true);
            auto key = b.key();
            if (mode == "ask-lost")
                b.trial.decide(key, true);
            QCOMPARE(b.result(), QString("Outcome unknown"));
            auto sent = b.received().count("\"decision\"");
            b.trial.decide(key, true);
            QCOMPARE(b.received().count("\"decision\""), sent);
            QVERIFY(!office::Store(b.db).claim(b.trial.runKey(), key, true));
        }
    }
    void failedClaimSendsNothing() {
        Bench b("ask");
        b.trial.start(Provider::Codex, true);
        auto key = b.key();
        {
            auto fault = QSqlDatabase::addDatabase("QSQLITE", "fault");
            fault.setDatabaseName(b.db);
            QVERIFY(fault.open());
            QSqlQuery q(fault);
            QVERIFY(q.exec("CREATE TRIGGER refuse BEFORE UPDATE ON trials BEGIN SELECT "
                           "RAISE(ABORT,'failure'); END"));
        }
        QSqlDatabase::removeDatabase("fault");
        b.trial.decide(key, true);
        QCOMPARE(b.result(), QString("Storage unavailable"));
        QCOMPARE(b.received().count("\"decision\""), 0);
    }
    void unrecognizedRequestIsNeverOffered() {
        Bench b("ask-other");
        b.trial.start(Provider::Codex, true);
        QCOMPARE(b.result(), QString("Unsupported response"));
        QVERIFY(b.question.isEmpty());
        QCOMPARE(b.received().count("\"decision\""), 0);
        Bench unsupported("ask");
        unsupported.trial.start(Provider::Claude, true);
        QCOMPARE(unsupported.result(), QString("Unavailable"));
        QVERIFY(unsupported.received().isEmpty());
    }
    void ignoredDenialIsNotReportedAsDenied() {
        Bench b("ask-disobey");
        b.trial.start(Provider::Codex, true);
        b.trial.decide(b.key(), false);
        QCOMPARE(b.result(), QString("Decision outcome unknown"));
    }
    void cancellation() {
        Bench b("hang");
        QSignalSpy progress(&b.trial, &Trial::progress);
        b.trial.start(Provider::Codex, false);
        QTRY_VERIFY(progress.size() >= 2);
        b.trial.cancel();
        QCOMPARE(b.result(), QStringLiteral("Stopped · outcome unknown"));
    }
    void missingGuidanceNeedsAcknowledgement() {
        for (auto provider : {Provider::Codex, Provider::Claude}) {
            Bench b("unguided", false);
            b.trial.start(provider, false);
            QCOMPARE(b.unguided.size(), 1);
            QTest::qWait(100);
            QVERIFY(b.received().isEmpty());
            b.trial.acknowledge();
            b.trial.acknowledge();
            QCOMPARE(b.result(), QStringLiteral("Finished · exact match"));
            QVERIFY(b.ledger().contains("without guidance"));
            office::Store store(b.db);
            store.confirm(b.trial.runKey());
            QVERIFY(store.lastReport().contains("Verified"));
            QVERIFY(store.lastReport().contains("without guidance"));
        }
        Bench cancelled("unguided", false);
        cancelled.trial.start(Provider::Codex, false);
        cancelled.trial.cancel();
        cancelled.trial.acknowledge();
        QCOMPARE(cancelled.result(), QString("Not started"));
        QVERIFY(cancelled.received().isEmpty());
    }
    void onlyTestedVersionsAreSelected() {
        QTemporaryDir dir;
        auto add = [&](const QString &version) {
            QFile f(dir.filePath(version));
            return f.open(QFile::WriteOnly) &&
                   f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        };
        QVERIFY(add("2.1.999"));
        QVERIFY(testedClaude(dir.path()).isEmpty());
        QVERIFY(add("2.1.352"));
        QVERIFY(testedClaude(dir.path()).endsWith("/2.1.352"));
        QVERIFY(add("2.1.357"));
        QVERIFY(testedClaude(dir.path()).endsWith("/2.1.357"));
    }
    void missingRuntimeIsExplained() {
        QTemporaryDir dir;
        Trial trial(dir.filePath("t.sqlite"), [](Provider) { return Runtime{}; });
        QSignalSpy done(&trial, &Trial::finished);
        trial.start(Provider::Claude, false);
        QCOMPARE(done.size(), 1);
        QCOMPARE(done.first().first().toString(),
                 QStringLiteral("Needs Claude Code 2.1.357 or 2.1.352"));
    }
};
QTEST_GUILESS_MAIN(TrialTest)
#include "trial.moc"
