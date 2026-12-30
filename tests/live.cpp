#include "patient.hpp"
#include "protocol.hpp"
#include "store.hpp"
#include "transport.hpp"
#include <csignal>
using namespace live;
class LiveTest : public QObject {
    Q_OBJECT
  private slots:
    void codex() {
        Protocol p(Provider::Codex, "/tmp", "brief", true);
        QCOMPARE(p.initialize()["id"].toInt(), 1);
        auto init = p.consume({{"id", 1}, {"result", QJsonObject{{"userAgent", "fake"}}}});
        QCOMPARE(init.outbound.size(), 2);
        auto task = p.consume({{"id", 2},
                               {"result", QJsonObject{{"thread", QJsonObject{{"id", "same"}}},
                                                      {"sandbox", QJsonObject{{"type", "readOnly"}}},
                                                      {"approvalPolicy", "untrusted"}}}});
        QCOMPARE(task.outbound.size(), 1);
        QJsonObject turn{{"id", "t"}};
        QCOMPARE(p.consume({{"id", 3}, {"result", QJsonObject{{"turn", turn}}}}).event, Event::ready);
        auto other = p;
        QCOMPARE(other.consume({{"method", "unknown"}, {"id", 2}}).event, Event::invalid);
        QJsonObject params{{"threadId", "same"},
                           {"turnId", "t"},
                           {"itemId", "1"},
                           {"command", marker},
                           {"cwd", "/tmp"}};
        QJsonObject ask{
            {"method", "item/commandExecution/requestApproval"}, {"id", 77}, {"params", params}};
        auto denied = p;
        QCOMPARE(denied.consume(ask).event, Event::question);
        QCOMPARE(denied.decide(false)["result"].toObject()["decision"].toString(), QString("decline"));
        QVERIFY(denied.decide(true).isEmpty());
        auto forged = p;
        params["command"] = "not permitted";
        auto malicious = ask;
        malicious["params"] = params;
        QCOMPARE(forged.consume(malicious).event, Event::invalid);
        QVERIFY(forged.decide(true).isEmpty());
        QCOMPARE(p.consume(ask).event, Event::question);
        QCOMPARE(p.decide(true)["id"].toInt(), 77);
        QVERIFY(p.decide(true).isEmpty());
        QCOMPARE(p.consume({{"method", "serverRequest/resolved"},
                            {"params", QJsonObject{{"requestId", 77}, {"threadId", "same"}}}})
                     .event,
                 Event::ack);
        turn["status"] = "interrupted";
        QCOMPARE(p.consume({{"method", "turn/completed"},
                            {"params", QJsonObject{{"threadId", "same"}, {"turn", turn}}}})
                     .event,
                 Event::interrupted);
        QCOMPARE(p.consume(ask).event, Event::ignore);
    }
    void ledger() {
        QTemporaryDir dir;
        auto path = dir.filePath("test.sqlite");
        {
            office::Store first(path), second(path);
            auto a = first.pin("one", "Codex");
            auto b = second.pin("two", "Claude Code");
            QVERIFY(a == b);
            first.delivered("one");
            first.pending("one", "a");
            QVERIFY(!second.claim("two", "a", true));
            QVERIFY(!second.claim("one", "stale", true));
            QVERIFY(first.claim("one", "a", false));
            QVERIFY(!second.claim("one", "a", true));
        }
        office::Store after(path);
        QVERIFY(!after.claim("one", "a", true));
        QVERIFY(after.lastReport().contains("unknown"));
    }
    void evidence() {
        QTemporaryDir dir;
        office::Store db(dir.filePath("checks.sqlite"));
        db.pin("bad", "Codex");
        db.delivered("bad");
        db.report("bad", "Finished · exact match");
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.confirm("bad"));
        for (auto provider : {"Codex", "Claude Code"}) {
            db.pin(provider, provider);
            db.delivered(provider);
            db.report(provider, "Finished · exact match", true);
            db.confirm(provider);
            QVERIFY(db.lastReport().contains("Verified"));
            QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.confirm(provider));
        }
    }
    void stopReachesHelpersOnly_data() {
        QTest::addColumn<QString>("script");
        QTest::addColumn<bool>("stop");
        QTest::newRow("stopped") << "sleep 6 & echo $! > helper; wait" << true;
        QTest::newRow("stubborn") << "trap '' TERM; sh -c \"trap '' TERM; while :; do sleep 0.1; "
                                     "done\" & echo $! > helper; while :; do sleep 0.1; done"
                                  << true;
        QTest::newRow("left behind") << "sleep 6 >/dev/null 2>&1 & echo $! > helper" << false;
    }
    void stopReachesHelpersOnly() {
        QFETCH(QString, script);
        QFETCH(bool, stop);
        QTemporaryDir one, two;
        const auto helper = [](const QTemporaryDir &dir) {
            QFile f(dir.filePath("helper"));
            return f.open(QFile::ReadOnly) ? f.readAll().trimmed().toInt() : 0;
        };
        const auto alive = [](int pid) { return ::kill(pid, 0) == 0; };
        Transport first, second;
        QSignalSpy ended(&first, &Transport::ended);
        first.launch("/bin/sh", {"-c", script}, one.path());
        second.launch("/bin/sh", {"-c", "sleep 60 & echo $! > helper; wait"}, two.path());
        QTRY_VERIFY(helper(one) > 0 && helper(two) > 0);
        const int mine = helper(one);
        const int other = helper(two);
        if (stop)
            first.stop();
        QTRY_COMPARE_WITH_TIMEOUT(ended.size(), 1, 30000);
        QTRY_VERIFY(!alive(mine));
        QVERIFY(alive(other));
        second.stop();
        QTRY_VERIFY(!alive(other));
    }
    void claimFailure() {
        QTemporaryDir dir;
        auto path = dir.filePath("fault.sqlite");
        office::Store db(path);
        db.pin("a", "Codex");
        db.delivered("a");
        db.pending("a", "key");
        {
            auto inject = QSqlDatabase::addDatabase("QSQLITE", "inject");
            inject.setDatabaseName(path);
            QVERIFY(inject.open());
            QSqlQuery q(inject);
            QVERIFY(q.exec("CREATE TRIGGER refuse BEFORE UPDATE ON trials BEGIN SELECT "
                           "RAISE(ABORT,'failure'); END"));
            QVERIFY_THROWS_EXCEPTION(std::runtime_error, db.claim("a", "key", true));
        }
        QSqlDatabase::removeDatabase("inject");
        QVERIFY(db.lastReport().contains("unknown"));
    }
    void normalized() {
        Protocol codex(Provider::Codex, "/tmp", "brief");
        QCOMPARE(codex.consume({{"id", 1}, {"result", QJsonObject{}}}).event, Event::invalid);
        Protocol p(Provider::Claude, "/tmp", "brief");
        p.consume({{"type", "system"}, {"subtype", "init"}, {"session_id", "s"}});
        auto copy = p;
        auto ok = p.consume({{"type", "result"},
                             {"session_id", "s"},
                             {"is_error", false},
                             {"subtype", "success"},
                             {"result", "SF-123"}});
        QCOMPARE(ok.event, Event::success);
        QCOMPARE(ok.text, QString("SF-123"));
        QCOMPARE(copy.consume({{"type", "result"},
                               {"session_id", "s"},
                               {"is_error", true},
                               {"subtype", "success"},
                               {"result", "SF-123"}})
                     .event,
                 Event::failure);
    }
    void frames() {
        for (QString mode : {"split", "bad", "flood", "huge", "silent", "exit"}) {
            Transport t;
            QSignalSpy messages(&t, &Transport::message);
            QSignalSpy done(&t, &Transport::ended);
            t.launch(QCoreApplication::applicationDirPath() + "/fake_provider", {mode},
                     QDir::tempPath());
            if (mode == "silent")
                QTimer::singleShot(50, &t, &Transport::stop);
            QTRY_COMPARE_WITH_TIMEOUT(done.size(), 1, 30000);
            if (mode == "split") {
                QCOMPARE(messages.size(), 1);
                QVERIFY(done.first().first().toBool());
            } else if (mode == "exit")
                QCOMPARE(messages.size(), 0);
            else
                QVERIFY(!done.first().first().toBool());
        }
    }
    void claude() {
        Protocol p(Provider::Claude, "/tmp", "brief");
        QCOMPARE(p.consume({{"type", "system"}, {"subtype", "init"}, {"session_id", "same"}}).event,
                 Event::ready);
        QCOMPARE(p.consume({{"type", "assistant"}, {"session_id", "same"}}).event, Event::progress);
        QCOMPARE(p.consume({{"type", "result"},
                            {"session_id", "wrong"},
                            {"subtype", "success"},
                            {"result", "forged"}})
                     .event,
                 Event::invalid);
    }
};
QTEST_GUILESS_MAIN(LiveTest)
#include "live.moc"
