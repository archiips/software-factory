#include "claude.hpp"
#include "codex.hpp"
#include "patient.hpp"
#include "transport.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <csignal>
using namespace live;
class HandsTest final : public QObject {
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> dir;
    static QByteArray line(const QJsonObject &o) {
        return QJsonDocument(o).toJson(QJsonDocument::Compact) + "\n";
    }
    void write(const QString &name, const QByteArray &text) const {
        QFile file(dir->filePath(name));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(text), text.size());
    }
    QByteArray read(const QString &name) const {
        QFile file(dir->filePath(name));
        return file.open(QFile::ReadOnly) ? file.readAll() : QByteArray();
    }
    static QByteArray codexSays(const QJsonObject &answer) {
        return line({{"type", "item.completed"},
                     {"item", QJsonObject{{"type", "agent_message"},
                                          {"text", QString::fromUtf8(line(answer).trimmed())}}}}) +
               line({{"type", "turn.completed"},
                     {"usage", QJsonObject{{"input_tokens", 300},
                                           {"cached_input_tokens", 200},
                                           {"output_tokens", 40}}}});
    }
    static QByteArray claudeSays(const QJsonObject &answer) {
        return line({{"type", "result"},
                     {"subtype", "success"},
                     {"is_error", false},
                     {"structured_output", answer},
                     {"usage", QJsonObject{{"input_tokens", 100},
                                           {"cache_read_input_tokens", 200},
                                           {"cache_creation_input_tokens", 0},
                                           {"output_tokens", 40}}}});
    }
    static QByteArray claudeFails(int status, const QString &said, const QString &reason = "api_error") {
        return line({{"type", "result"},
                     {"subtype", "success"},
                     {"is_error", true},
                     {"api_error_status", status ? QJsonValue(status) : QJsonValue()},
                     {"terminal_reason", reason},
                     {"result", said}});
    }
    static QByteArray codexFails(const QString &said) {
        return line({{"type", "error"}, {"message", said}}) +
               line({{"type", "turn.failed"}, {"error", QJsonObject{{"message", said}}}});
    }
    struct Outcome {
        QList<QJsonObject> frames;
        int code;
    };
    Outcome ask(const QString &hand, const QJsonObject &task, const QByteArray &reply, int code) const {
        write("reply", reply);
        write("code", QByteArray::number(code));
        QProcess agent;
        agent.setWorkingDirectory(dir->filePath("work"));
        agent.start(QCoreApplication::applicationDirPath() + "/hand_agent",
                    {hand, dir->filePath("tool")});
        agent.write(line(task));
        agent.closeWriteChannel();
        Outcome out{{}, agent.waitForFinished(20000) ? agent.exitCode() : -1};
        for (const auto &text : agent.readAllStandardOutput().split('\n'))
            if (!text.isEmpty())
                out.frames.append(QJsonDocument::fromJson(text).object());
        return out;
    }
    static QJsonObject job() {
        return {{"title", "List the hours"},
                {"goal", "Write them"},
                {"paths", QJsonArray{"hours.md"}},
                {"model", "sonnet"},
                {"effort", "high"}};
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        QVERIFY(QDir(dir->path()).mkdir("work"));
        write("tool", "#!/bin/sh\nhere=$(dirname \"$0\")\nprintf '%s\\n' \"$@\" > \"$here/args\"\n"
                      "env > \"$here/env\"\ncat > \"$here/asked\"\ncat \"$here/reply\"\n"
                      "exit \"$(cat \"$here/code\")\"\n");
        QVERIFY(QFile::setPermissions(dir->filePath("tool"), QFile::ReadOwner | QFile::ExeOwner));
    }
    void sameOutcome_data() {
        QTest::addColumn<QJsonObject>("task");
        QTest::addColumn<QByteArray>("one");
        QTest::addColumn<QByteArray>("two");
        QTest::addColumn<int>("exit");
        QTest::addColumn<int>("code");
        QTest::addColumn<QString>("kind");
        const auto both = [](const char *name, const QJsonObject &task, const QJsonObject &answer,
                             int code = 0, const QString &kind = {}) {
            QTest::newRow(name) << task << codexSays(answer) << claudeSays(answer) << 0 << code << kind;
        };
        const QJsonObject review{{"ask", "review"},
                                 {"questions", QJsonArray{QJsonObject{{"key", "a/0"}, {"text", "?"}}}}};
        const QJsonObject plan{
            {"ask", "plan"},
            {"goal", "hours"},
            {"people", QJsonArray{"Ada"}},
            {"models", QJsonArray{QJsonObject{{"id", "sonnet"}, {"efforts", QJsonArray{"low"}}}}}};
        const QJsonObject finding{
            {"key", "a/0"}, {"answer", "met"}, {"note", "Fine"}, {"places", QJsonArray{}}};
        both("built", job(), {{"done", true}, {"summary", "I listed the hours."}});
        both("not finished", job(), {{"done", false}, {"summary", "I need more."}});
        both("reviewed", review, {{"findings", QJsonArray{finding}}});
        both("planned", plan, {{"outcome", "Hours"}, {"bounds", "None"}, {"jobs", QJsonArray{}}});
        both("reported", {{"ask", "update"}},
             {{"claims", QJsonArray{QJsonObject{{"text", "Fine"}, {"job", 1}}}}});
        both("grouped", {{"ask", "repeats"}},
             {{"repeats", QJsonArray{QJsonObject{
                              {"lesson", 0}, {"title", "Euros"}, {"corrections", QJsonArray{1, 2}}}}}});
        both("wrong shape", job(), {{"summary", "I forgot to say"}}, 1, "unclear");
        both("wrong list", review, {{"findings", "none"}}, 1, "unclear");
        both("no answer", job(), {}, 1, "unclear");
        const auto fail = [](const char *name, const QByteArray &one, const QByteArray &two, int exit,
                             const QString &kind) {
            QTest::newRow(name) << job() << one << two << exit << 1 << kind;
        };
        fail("limit", codexFails("You've hit your usage limit."),
             claudeFails(429, "You've hit your session limit"), 1, "limit");
        fail("signed out", codexFails("unexpected status 401 Unauthorized"),
             claudeFails(0, "Not logged in · Please run /login"), 1, "sign in");
        fail("offline", codexFails("stream disconnected before completion: error sending request"),
             claudeFails(0, "API Error: Can't reach the API server — check your internet or DNS"), 1,
             "offline");
        fail("wrong model", codexFails("The 'x' model is not supported"),
             claudeFails(404, "There's an issue with the selected model"), 1, "model");
        fail("busy", codexFails("Selected model is at capacity"),
             claudeFails(529, "API Error: 529 Overloaded"), 1, "busy");
        fail("crashed", {}, {}, 3, "other");
        fail("half a line", codexSays({{"done", true}}).chopped(30),
             claudeSays({{"done", true}}).chopped(30), 0, "other");
        fail("not json", "hello\n", "hello\n", 0, "other");
        fail("said done, then crashed", codexSays({{"done", true}, {"summary", "Done"}}),
             claudeSays({{"done", true}, {"summary", "Done"}}), 9, "other");
    }
    void sameOutcome() {
        QFETCH(QJsonObject, task);
        QFETCH(QByteArray, one);
        QFETCH(QByteArray, two);
        QFETCH(int, exit);
        QFETCH(int, code);
        QFETCH(QString, kind);
        const auto first = ask("codex", task, one, exit);
        const auto second = ask("claude", task, two, exit);
        QCOMPARE(first.code, code);
        QCOMPARE(second.code, code);
        const auto told = [](const QList<QJsonObject> &frames, const QString &name, const QString &how) {
            QByteArray all;
            for (const auto &frame : frames)
                all += line(frame);
            return QString::fromUtf8(all).replace(name, "It").replace(how, "how");
        };
        QCOMPARE(told(second.frames, "Claude Code", "claude auth login"),
                 told(first.frames, "Codex", "codex login"));
        const auto &last = second.frames.last();
        QCOMPARE(last["type"].toString(), kind.isEmpty() ? "done" : "trouble");
        QCOMPARE(last["kind"].toString(), kind);
        if (one.contains("cached") && one.endsWith("\n")) {
            const auto used = std::ranges::find_if(
                second.frames, [](const QJsonObject &f) { return f["type"] == "usage"; });
            QVERIFY(used != second.frames.end());
            QCOMPARE((*used)["read"].toInt(), 300);
            QCOMPARE((*used)["wrote"].toInt(), 40);
        }
        QVERIFY(std::ranges::all_of(first.frames, [](const auto &f) { return f["kind"] != "missing"; }));
    }
    void sameQuestion() {
        for (const auto &task : {job(), QJsonObject{{"ask", "review"}}, QJsonObject{{"ask", "update"}},
                                 QJsonObject{{"ask", "repeats"}}}) {
            ask("codex", task, {}, 0);
            auto first = read("asked");
            const auto ending = codex().order(*brief(task), {"/w", "/s", "/s/f"}).ending;
            QCOMPARE(ending.isEmpty(), task.contains("ask"));
            QVERIFY(first.endsWith(ending) && ending.size() < 200);
            first.chop(ending.size());
            ask("claude", task, {}, 0);
            QVERIFY(first.size() > 200);
            QCOMPARE(read("asked"), first);
        }
    }
    void progressReadsTheSame() {
        const auto place = QFileInfo(dir->filePath("work")).canonicalFilePath() + "/hours.md";
        const auto part = [](const QString &type, const QJsonObject &content) {
            return line({{"type", type},
                         {"parent_tool_use_id", QJsonValue()},
                         {"message", QJsonObject{{"content", QJsonArray{content}}}}});
        };
        const QJsonObject answer{{"done", true}, {"summary", "Done"}};
        const auto use = [&](const QString &id) {
            return QJsonObject{{"type", "tool_use"},
                               {"id", id},
                               {"name", "Write"},
                               {"input", QJsonObject{{"file_path", place}}}};
        };
        const auto claude =
            part("assistant", {{"type", "text"}, {"text", "Looking  around"}}) +
            part("assistant", use("1")) +
            part("user", {{"type", "tool_result"}, {"tool_use_id", "1"}, {"is_error", true}}) +
            part("assistant", use("2")) + part("user", {{"type", "tool_result"}, {"tool_use_id", "2"}}) +
            claudeSays(answer);
        const auto item = [](const QJsonObject &o) {
            return line({{"type", "item.completed"}, {"item", o}});
        };
        const auto codex =
            item({{"type", "agent_message"}, {"text", "Looking  around"}}) +
            item({{"type", "file_change"}, {"changes", QJsonArray{QJsonObject{{"path", place}}}}}) +
            codexSays(answer);
        QStringList steps;
        for (const auto &frame : ask("claude", job(), claude, 0).frames)
            if (frame["type"] == "step")
                steps.append(frame["text"].toString());
        QCOMPARE(steps, (QStringList{"Reading the project", "Looking around", "Changed hours.md"}));
        QCOMPARE(ask("claude", job(), claude, 0).frames, ask("codex", job(), codex, 0).frames);
    }
    void stopsMidway() {
        write("slow",
              "#!/bin/sh\nhere=$(dirname \"$0\")\necho \"$*\" > \"$here/args\"\ncat > /dev/null\nsleep "
              "300 &\n"
              "echo $! > \"$here/helper.new\"\nmv \"$here/helper.new\" \"$here/helper\"\nwait\n");
        QVERIFY(QFile::setPermissions(dir->filePath("slow"), QFile::ReadOwner | QFile::ExeOwner));
        for (const auto &hand : {"codex", "claude"}) {
            QFile::remove(dir->filePath("helper"));
            Transport pipe;
            QSignalSpy ended(&pipe, &Transport::ended);
            connect(&pipe, &Transport::started, &pipe, [&] { pipe.send(job()); });
            pipe.launch(QCoreApplication::applicationDirPath() + "/hand_agent",
                        {hand, dir->filePath("slow")}, dir->filePath("work"), {}, 60000);
            QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(dir->filePath("helper")), 20000);
            const auto helper = read("helper").trimmed().toInt();
            QVERIFY(helper > 1 && ::kill(helper, 0) == 0);
            pipe.stop();
            QTRY_COMPARE_WITH_TIMEOUT(ended.size(), 1, 20000);
            QCOMPARE(ended[0][0].toBool(), false);
            QTRY_VERIFY_WITH_TIMEOUT(::kill(helper, 0) != 0, 10000);
            const auto room =
                QRegularExpression("/private/tmp/sf-\\w{6}").match(read("args")).captured();
            QVERIFY(!room.isEmpty());
            QTRY_VERIFY_WITH_TIMEOUT(!QFile::exists(room), 30000);
        }
    }
    void saysWhenALimitResets() {
        const auto told =
            ask("claude", job(), claudeFails(429, "You've hit your session limit · resets 3:45pm"), 1);
        QCOMPARE(told.frames.last()["text"].toString(),
                 QString("Your Claude Code limit is used up for now. It resets 3:45pm."));
        const auto odd =
            ask("claude", job(), claudeFails(429, "You've hit your session limit · resets <b>x</b>"), 1);
        QCOMPARE(odd.frames.last()["text"].toString(),
                 QString("Your Claude Code limit is used up for now. Continue once it resets."));
    }
    void claudeStaysFenced() {
        const auto place = QFileInfo(dir->filePath("work")).canonicalFilePath();
        write("work/.git", "gitdir: /home/shop/.git/worktrees/job-1\n");
        const auto args = [&](const QJsonObject &task) {
            ask("claude", task, {}, 0);
            return QString::fromUtf8(read("args")).split('\n');
        };
        const auto after = [](const QStringList &all, const QString &flag) {
            return all.value(all.indexOf(flag) + 1);
        };
        const auto build = args(job());
        for (const auto &needed :
             {"-p", "--restricted", "--strict-mcp-config", "--disable-slash-commands",
              "--no-session-persistence", "--no-chrome"})
            QVERIFY2(build.contains(needed), needed);
        QCOMPARE(after(build, "--permission-prompts"), QString("none"));
        QCOMPARE(after(build, "--permission-mode"), QString("acceptEdits"));
        QCOMPARE(after(build, "--model"), QString("sonnet"));
        QCOMPARE(after(build, "--effort"), QString("high"));
        QVERIFY(!build.join(' ').contains("dangerously") && !build.contains("--bare"));
        const auto rules = QJsonDocument::fromJson(after(build, "--settings").toUtf8()).object();
        const auto sandbox = rules["sandbox"].toObject();
        QVERIFY(sandbox["enabled"].toBool() && sandbox["failIfUnavailable"].toBool());
        QCOMPARE(sandbox["allowUnsandboxedCommands"], QJsonValue(false));
        QVERIFY(sandbox["network"][u"strictAllowlist"].toBool());
        QVERIFY(sandbox["network"][u"allowedDomains"].toArray().isEmpty());
        const auto files = sandbox["filesystem"].toObject();
        QVERIFY(files["denyRead"].toArray().contains("/home/shop/.git"));
        QVERIFY(files["denyWrite"].toArray().contains("/home/shop/.git"));
        QVERIFY(files["allowRead"].toArray().contains(place));
        const auto permissions = rules["permissions"].toObject();
        QVERIFY(permissions["blockReadsOutsideWorkingDirectories"].toBool());
        QVERIFY(permissions["blockWritesOutsideWorkingDirectories"].toBool());
        QVERIFY(permissions["deny"].toArray().contains("Read(**/.env)"));
        auto remove = job();
        remove["paths"] = QJsonArray{"token.txt"};
        QVERIFY(!after(args(remove), "--settings").contains("token*"));
        const auto review = args({{"ask", "review"}});
        QCOMPARE(after(review, "--tools"), QString());
        QCOMPARE(after(review, "--permission-mode"), QString("dontAsk"));
        const auto chief = args(
            {{"ask", "plan"},
             {"models", QJsonArray{QJsonObject{{"id", "sonnet"}, {"efforts", QJsonArray{"low"}}}}}});
        QCOMPARE(after(chief, "--tools"), QString("Read,Glob,Grep"));
        const auto env = read("env");
        QVERIFY(env.contains("CLAUDE_CODE_TMPDIR=/private/tmp/sf-") &&
                env.contains("DISABLE_AUTOUPDATER=1"));
    }
    void codexCanWriteTemporaryFiles() {
        ask("codex", job(), codexSays({{"done", true}, {"summary", "Fine"}}), 0);
        const auto args = read("args");
        const QRegularExpression place("TMPDIR=\"(/private/tmp/sf-[^/\"]+/tmp)\"");
        const auto found = place.match(args);
        QVERIFY(found.hasMatch());
        QVERIFY(args.contains(("\"" + found.captured(1) + "\"=\"write\"").toUtf8()));
        QVERIFY(args.contains("\":slash_tmp\"=\"deny\""));
    }
    void guidePagesAreOnTheList() {
        const auto told = [&](bool guided) {
            auto task = job();
            task["guided"] = guided;
            ask("codex", task, codexSays({{"done", true}, {"summary", "Fine"}}), 0);
            return read("asked");
        };
        const auto with = told(true);
        QVERIFY(with.contains("\".factory/features\"") && with.contains("it fits the screen"));
        QVERIFY(!told(false).contains(".factory"));
    }
    void onlyModelsThatNeverBillExtra() {
        const auto told = ask("claude", {{"ask", "models"}}, {}, 0);
        QStringList names;
        for (const auto &frame : told.frames)
            if (frame["type"] == "model")
                names.append(frame["id"].toString());
        QCOMPARE(names, (QStringList{"sonnet", "haiku", "opus"}));
        QVERIFY(QFile::remove(dir->filePath("tool")));
        QCOMPARE(ask("claude", {{"ask", "models"}}, {}, 0).frames.last()["ok"], QJsonValue(false));
        for (const auto &hand : {"codex", "claude"})
            QCOMPARE(ask(hand, job(), {}, 0).frames.last()["kind"].toString(), QString("missing"));
    }
};
QTEST_GUILESS_MAIN(HandsTest)
#include "hands.moc"
