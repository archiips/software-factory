#include "codex.hpp"
#include "bench.hpp"
class CodexTest final : public Bench {
    Q_OBJECT
    QString shop;
    void begin(const QByteArray &work = "write") {
        crew.reset();
        write(dir->filePath("work"), work);
        QFile::remove(dir->filePath("codex"));
        QVERIFY(QFile::copy(QStringLiteral(QT_TESTCASE_SOURCEDIR "/tests/fake_codex.sh"),
                            dir->filePath("codex")));
        QVERIFY(QFile::setPermissions(dir->filePath("codex"), QFile::ReadOwner | QFile::ExeOwner));
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {"0"}},
            dir->filePath("offline.sqlite"),
            std::vector<Maker>{{"codex",
                                "Codex",
                                "OpenAI",
                                {QCoreApplication::applicationDirPath() + "/codex_agent",
                                 {dir->filePath("codex")},
                                 true,
                                 60000}}});
        crew->choose("shop");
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
        const auto order =
            codexOrder({{"title", "Tidy"}, {"paths", QJsonArray{"a.md"}}, {"model", "big"}});
        QVERIFY(order);
        const auto all = order->args.join(' ');
        for (const auto &needed :
             {"--ignore-user-config", "--ignore-rules", "--ephemeral", "\":root\"=\"deny\"",
              "\"**/.env\"=\"deny\"", "\"**/token*.txt\"=\"deny\"", "-m big", "web_search=\"disabled\"",
              "--disable plugins", "\".\"=\"write\""})
            QVERIFY2(all.contains(needed), needed);
        QVERIFY(!all.contains("--sandbox") && !all.contains("bypass"));
        const auto named = codexOrder({{"title", "Remove"}, {"paths", QJsonArray{"token.txt"}}});
        QVERIFY(!named->args.join(' ').contains("token*"));
        QVERIFY(named->args.join(' ').contains("\"**/.env\"=\"deny\""));
        const auto reader = codexOrder({{"ask", "review"}});
        QVERIFY(reader->prompt.contains("removed lines"));
        QVERIFY(reader->args.join(' ').contains("\".\"=\"read\""));
        QVERIFY(!codexOrder({}) && !codexOrder({{"ask", "dance"}}) && !codexOrder({{"ask", "plan"}}));
    }
    void wholeStory() {
        begin();
        QCOMPARE(state("project")["maker"], QVariant(""));
        QVERIFY(calls().isEmpty());
        crew->hire("codex");
        QCOMPARE(state("project")["maker"], QVariant("Codex"));
        QTRY_COMPARE_WITH_TIMEOUT(crew->state()["models"].toList().size(), 1, 30000);
        const auto model = crew->state()["models"].toList()[0].toMap();
        QCOMPARE(model["efforts"].toStringList(), (QStringList{"low", "high"}));
        crew->propose("list the hours", {});
        QTRY_COMPARE_WITH_TIMEOUT(state("plan")["thinking"], QVariant(false), 30000);
        const auto jobs = state("plan")["jobs"].toList();
        QCOMPARE(jobs.size(), 1);
        QCOMPARE(jobs[0].toMap()["model"], QVariant("big"));
        QCOMPARE(jobs[0].toMap()["why"], QVariant("It is small."));
        crew->approve(jobs, {}, true);
        QTRY_VERIFY_WITH_TIMEOUT(job(1)["ready"].toBool(), 30000);
        QCOMPARE(job(1)["maker"], QVariant("Codex"));
        QCOMPARE(job(1)["effort"], QVariant("high"));
        QVERIFY(calls().contains(" -C /"));
        QVERIFY(calls().contains("-m big") && calls().contains("model_reasoning_effort=\"high\""));
        QVERIFY(!QFile::exists(shop + "/hours.md"));
        crew->combine();
        crew->accept();
        QCOMPARE(crew->state()["trouble"], QVariant(""));
        QVERIFY(QFile::exists(shop + "/hours.md"));
    }
    void deletionsAndPicturesCanBeAdded() {
        begin("mixed");
        crew->hire("codex");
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
    void unfinishedWorkCanBeCheckedOrRetried() {
        begin("short");
        crew->hire("codex");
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
    void limitPausesInsteadOfFailing() {
        begin("limit");
        crew->hire("codex");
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
    void practiceStaysPretend() {
        begin();
        crew->choose("sample-practice");
        crew->hire("codex");
        QCOMPARE(state("project")["maker"], QVariant(""));
    }
};
QTEST_GUILESS_MAIN(CodexTest)
#include "codex.moc"
