#include "codex.hpp"
#include "bench.hpp"
class CodexTest final : public Bench {
    Q_OBJECT
    QString shop;
    static void both() {
        QTest::addColumn<QString>("id");
        for (const auto &id : {"codex", "claude"})
            QTest::newRow(id) << QString(id);
    }
    void begin(const QString &id, const QByteArray &work = "write") {
        crew.reset();
        write(dir->filePath("work"), work);
        const auto tool = dir->filePath(id);
        QFile::remove(tool);
        QVERIFY(QFile::copy(QT_TESTCASE_SOURCEDIR "/tests/fake_" + id + ".sh", tool));
        QVERIFY(QFile::setPermissions(tool, QFile::ReadOwner | QFile::ExeOwner));
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {"0"}},
            dir->filePath("offline.sqlite"),
            std::vector<Maker>{
                {id,
                 name(id),
                 "Company",
                 {QCoreApplication::applicationDirPath() + "/hand_agent", {id, tool}, true, 60000}}});
        crew->choose("shop");
    }
    static QString name(const QString &id) {
        return id == "codex" ? "Codex" : "Claude Code";
    }
    QVariantMap state(const QString &name) const {
        return crew->state()[name].toMap();
    }
    QByteArray calls() const {
        QFile file(dir->filePath("calls"));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        shop = QFileInfo(dir->path()).canonicalFilePath() + "/shop";
        QVERIFY(Workspaces::sample(shop, "README.md", "Mine\n"));
        office::Store db(dir->filePath("offline.sqlite"));
        db.enroll({"shop", "Shop", shop, false});
        policy::Draft draft;
        draft[policy::Id::tests] = {policy::Mode::guide, policy::Check::none};
        QVERIFY(db.activate("shop", 0, draft, "Start"));
    }
    void cleanup() {
        crew.reset();
    }
    void staysFenced() {
        const auto args = [](const QJsonObject &task) {
            const auto asked = brief(task);
            return asked ? codex().order(*asked, {"/w", "/s", "/s/f"}).args.join(' ') : QString();
        };
        const auto all = args({{"title", "Tidy"}, {"paths", QJsonArray{"a.md"}}, {"model", "big"}});
        for (const auto &needed :
             {"--ignore-user-config", "--ignore-rules", "--ephemeral", "\":root\"=\"deny\"",
              "\"**/.env\"=\"deny\"", "\"**/token*.txt\"=\"deny\"", "-m big", "web_search=\"disabled\"",
              "--disable plugins", "\".\"=\"write\"", "AGENTS.md"})

            QVERIFY2(all.contains(needed), needed);
        QVERIFY(!all.contains("--sandbox") && !all.contains("bypass"));
        const auto named = args({{"title", "Remove"}, {"paths", QJsonArray{"token.txt"}}});
        QVERIFY(!named.contains("token*") && named.contains("\"**/.env\"=\"deny\""));
        QVERIFY(args({{"ask", "review"}}).contains("\".\"=\"read\""));
        QVERIFY(args({{"ask", "review"}}).contains("Only the assignment"));
        const Room room{"/w", "/s", "/s/f"};
        QVERIFY(codex().order(*brief({{"title", "Tidy"}}), room).ending.contains("tools first"));
        QVERIFY(codex().order(*brief({{"ask", "review"}}), room).ending.isEmpty());
        QVERIFY(!all.contains("--output-schema") &&
                args({{"ask", "review"}}).contains("--output-schema /s/f"));
        QVERIFY(brief({{"ask", "review"}})->prompt.contains("removed lines"));
        const auto fresh = brief({{"title", "Tidy"}, {"sofar", QJsonObject{}}})->prompt;
        QVERIFY(!fresh.contains("start over"));
        const QJsonObject sofar{{"files already changed here", QJsonArray{"hours.md"}}};
        const auto later = brief({{"title", "Tidy"}, {"sofar", sofar}})->prompt;
        QVERIFY(later.contains("start over") && later.contains("hours.md"));
        QVERIFY(!brief({}) && !brief({{"ask", "dance"}}) && !brief({{"ask", "plan"}}));
    }
    void wholeStory_data() {
        both();
    }
    void wholeStory() {
        QFETCH(QString, id);
        begin(id);
        const bool codexes = id == "codex";
        const QString big = codexes ? "big" : "opus";
        QCOMPARE(state("project")["maker"], QVariant(""));
        QVERIFY(calls().isEmpty());
        crew->hire({id});
        QCOMPARE(state("project")["maker"], QVariant(name(id)));
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["models"].toList().size(), codexes ? 1 : 3, 30000);
        const auto model = crew->state()["models"].toList()[0].toMap();
        QCOMPARE(model["efforts"].toStringList(), codexes
                                                      ? (QStringList{"low", "high"})
                                                      : (QStringList{"low", "medium", "high", "xhigh"}));
        crew->propose("list the hours", {});
        QTRY_COMPARE_WITH_TIMEOUT(state("plan")["thinking"], QVariant(false), 30000);
        const auto jobs = state("plan")["jobs"].toList();
        QCOMPARE(jobs.size(), 1);
        QCOMPARE(jobs[0].toMap()["model"], QVariant(big));
        QCOMPARE(jobs[0].toMap()["why"], QVariant("It is small."));
        crew->approve(jobs, {}, true);
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QCOMPARE(job(1)["maker"], QVariant(name(id)));
        QCOMPARE(job(1)["effort"], QVariant("high"));
        const auto asked = calls();
        QVERIFY(asked.contains(codexes ? "-m big" : "--model opus"));
        QVERIFY(asked.contains(codexes ? "model_reasoning_effort=\"high\"" : "--effort high"));
        QVERIFY(!QFile::exists(shop + "/hours.md"));
        crew->combine();
        crew->accept();
        QCOMPARE(crew->state()["trouble"], QVariant(""));
        QVERIFY(QFile::exists(shop + "/hours.md"));
    }
    void deletionsAndPicturesCanBeAdded_data() {
        both();
    }
    void deletionsAndPicturesCanBeAdded() {
        QFETCH(QString, id);
        begin(id, "mixed");
        crew->hire({id});
        crew->add({{"title", "Swap"},
                   {"owner", "Ada"},
                   {"paths", QStringList{"README.md", "empty.txt", "logo.png"}}});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        crew->combine();
        QCOMPARE(state("merged")["check"], QVariant(int(Result::pass)));
        crew->accept();
        QCOMPARE(trouble(), QString());
        QVERIFY(!QFile::exists(shop + "/README.md"));
        QVERIFY(QFile::exists(shop + "/logo.png") && QFile::exists(shop + "/empty.txt"));
    }
    void halfMergedFilesAreCaught() {
        write(shop + "/bad.txt", "a\n<<<<<<< HEAD\nb\n");
        Space space;
        space.tree = shop;
        QCOMPARE(whole(space, {"bad.txt"}), Result::fail);
        QCOMPARE(whole(space, {"README.md", "gone.txt"}), Result::pass);
        QCOMPARE(whole(space, {}), Result::missing);
    }
    void unfinishedWorkCanBeCheckedOrRetried_data() {
        both();
    }
    void unfinishedWorkCanBeCheckedOrRetried() {
        QFETCH(QString, id);
        begin(id, "short");
        crew->hire({id});
        for (const auto &name : {"One", "Two"})
            crew->add({{"title", name}, {"owner", "Ada"}, {"paths", QStringList{"hours.md"}}});
        crew->start();
        const auto stopped = QVariant(int(Ending::failed));
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["ending"], stopped, 30000);
        QTRY_COMPARE_WITH_TIMEOUT(job(2)["ending"], stopped, 30000);
        QVERIFY(!job(1)["ready"].toBool());
        crew->check(1);
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        crew->redo(2);
        QTRY_COMPARE_WITH_TIMEOUT(job(2)["ending"], stopped, 30000);
        QVERIFY(!QFile::exists(shop + "/hours.md"));
    }
    void givingUpGetsOneMoreTryWithMoreThought_data() {
        both();
    }
    void givingUpGetsOneMoreTryWithMoreThought() {
        QFETCH(QString, id);
        const bool codexes = id == "codex";
        const auto one = [&](const QByteArray &work) {
            begin(id, work);
            crew->hire({id});
            QTRY_VERIFY_WITH_TIMEOUT(!crew->state()["models"].toList().isEmpty(), 30000);
            crew->add({{"title", "List"},
                       {"goal", "Write them."},
                       {"owner", "Ada"},
                       {"paths", QStringList{"hours.md"}},
                       {"expects", QStringList{"Listed"}},
                       {"model", codexes ? "big" : "opus"},
                       {"effort", "low"}});
            crew->start();
        };
        one("shy");
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QCOMPARE(job(1)["effort"], QVariant(codexes ? "high" : "medium"));
        crew->drop(1);
        one("never");
        QTRY_COMPARE_WITH_TIMEOUT(job(2)["ending"], QVariant(int(Ending::failed)), 30000);
        QTest::qWait(300);
        QCOMPARE(job(2)["ending"], QVariant(int(Ending::failed)));
        QCOMPARE(job(2)["effort"], QVariant(codexes ? "high" : "medium"));
    }
    void limitPausesInsteadOfFailing_data() {
        both();
    }
    void limitPausesInsteadOfFailing() {
        QFETCH(QString, id);
        begin(id, "limit");
        crew->hire({id});
        crew->add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"a.md"}}});
        crew->start();
        QTRY_COMPARE_WITH_TIMEOUT(job(1)["phase"], QVariant(int(office::Phase::paused)), 30000);
        QVERIFY(crew->state()["trouble"].toString().contains("limit is used up"));
        QCOMPARE(crew->state()["flowing"], QVariant(false));
        QVERIFY(job(1)["why"].toString().contains("limit is used up"));
        write(dir->filePath("work"), "write");
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["phase"].toInt() == int(office::Phase::ended), 30000);
    }
    void practiceStaysPretend_data() {
        both();
    }
    void practiceStaysPretend() {
        QFETCH(QString, id);
        begin(id);
        crew->choose("sample-practice");
        crew->hire({id});
        QCOMPARE(state("project")["maker"], QVariant(""));
    }
};
QTEST_GUILESS_MAIN(CodexTest)
#include "codex.moc"
