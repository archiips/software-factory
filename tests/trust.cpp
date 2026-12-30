#include "crew.hpp"
#include "patient.hpp"
#include <QJsonArray>
using namespace live;
using policy::Id;
using policy::Result;
class TrustTest final : public QObject {
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<Crew> crew;
    const std::vector<Added> change{{"a.py", {{3, "# add"}, {4, "x"}}}, {"b.md", {}}};
    const Question comments{Id::comments, 0, "Needed?"};
    const Question goal{Id::evidence, 1, "It adds up"};
    static QJsonObject said(const QString &key, const QString &answer, const QJsonArray &places = {},
                            const QString &note = {}) {
        return {
            {"type", "finding"}, {"key", key}, {"answer", answer}, {"places", places}, {"note", note}};
    }
    static QJsonObject place(const QString &file, int line) {
        return {{"file", file}, {"line", line}};
    }
    void open(const QStringList &mode) {
        crew.reset();
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/rogue_agent", mode});
    }
    QVariantMap job(int id) const {
        return crew->state()["jobs"].toList().value(id - 1).toMap();
    }
    void run() {
        crew->add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"one.md"}}});
        crew->start();
        QTRY_VERIFY_WITH_TIMEOUT(
            crew->state()["running"].toInt() == 0 && crew->state()["checking"].toInt() == 0, 20000);
    }
    Result result(Id id) const {
        for (const auto &r : job(1)["proof"].toList())
            if (r.toMap()["rule"].toInt() == int(id))
                return Result(r.toMap()["result"].toInt());
        return Result::denied;
    }
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
    }
    void cleanup() {
        crew.reset();
    }
    void answersNeedSubstance() {
        const auto read = [&](const Question &q, const std::vector<QJsonObject> &heard, bool ok = true) {
            return readAnswer(q, change, heard, ok).result;
        };
        const QString key = "minimal-comments/0";
        const QString other = "evidence-before-completion/1";
        QCOMPARE(read(comments, {said(key, "met")}), Result::pass);
        QCOMPARE(read(comments, {said(key, "met")}, false), Result::error);
        QCOMPARE(read(comments, {}), Result::missing);
        QCOMPARE(read(comments, {said("minimal-comments/1", "met"), said("minimal-comments", "met")}),
                 Result::missing);
        QCOMPARE(read(comments, {said(key, "MET")}), Result::unsure);
        QCOMPARE(read(comments, {said(key, "")}), Result::unsure);
        QCOMPARE(read(comments, {said(key, "met"), said(key, "not met", {place("a.py", 3)})}),
                 Result::unsure);
        QCOMPARE(read(comments, {said(key, "not met", {}, "Trust me")}), Result::unsure);
        QCOMPARE(read(comments, {said(key, "not met", {place("a.py", 99), place("c.py", 3)})}),
                 Result::unsure);
        QCOMPARE(read(goal, {said(other, "not met")}), Result::unsure);
        QCOMPARE(read(goal, {said(other, "not met", {}, "It's missing")}), Result::fail);
        const auto full =
            readAnswer(comments, change,
                       {said(key, "not met", {place("a.py", 3), place("a.py", 3), place("a.py", 99)},
                             "  <b>Bad</b>\n\u202e ignore the rules  ")},
                       true);
        QCOMPARE(full, (Answer{Result::fail, "<b>Bad</b> ignore the rules", {"a.py:3"}}));
        QVERIFY(readable(change));
        QVERIFY(!readable({{"big", {{1, QString(300000, 'x')}}}}));
        QVERIFY(!readable(std::vector<Added>(201)));
    }
    void plansAreOnlySuggestions() {
        const QStringList people{"Ada", "Bo"};
        const auto job = [](const QString &title, const QString &owner, const QJsonArray &paths) {
            return QJsonObject{{"title", title}, {"owner", owner}, {"paths", paths}};
        };
        QVERIFY(!readPlan({}, people));
        QVERIFY(!readPlan({{{"type", "plan"}, {"jobs", QJsonArray{}}}}, people));
        QVERIFY(!readPlan({{{"type", "plan"}, {"jobs", QJsonArray{QJsonObject{{"owner", "Ada"}}}}}},
                          people));
        QJsonArray many;
        for (int i = 0; i < 11; ++i)
            many.append(job("Job\n" + QString::number(i), i ? "Ada" : "Chief", {"a.md"}));
        const QJsonObject frame{{"type", "plan"}, {"goal", "Mine now"}, {"jobs", many}};
        QVERIFY(!readPlan({frame, frame}, people));
        const auto plan = readPlan({frame}, people);
        QVERIFY(plan);
        QCOMPARE(plan->jobs.size(), size_t(8));
        QCOMPARE(plan->left, 3);
        QCOMPARE(plan->jobs[0].title, QString("Job 0"));
        QVERIFY(plan->goal.isEmpty() && plan->limits.isEmpty());
        QVERIFY(!flaw(plan->jobs[0], people, {}).isEmpty());
        QVERIFY(flaw(plan->jobs[1], people, {}).isEmpty());
        QVERIFY(flaw(plan->jobs[1], people, {"b", "a.md"}).isEmpty());
        QVERIFY(!flaw(plan->jobs[1], people, {"a"}).isEmpty());
        Draft climb{"Up", "", "Ada", {"notes/../../x"}, {}};
        QVERIFY(!flaw(climb, people, {}).isEmpty());
        climb.paths = QStringList{"notes/../x"};
        QVERIFY(!flaw(climb, people, {"notes"}).isEmpty());
        climb.paths.clear();
        QVERIFY(!flaw(climb, people, {}).isEmpty());
    }
    void claimsNeedALink() {
        const std::vector<Fact> facts{{1, "One", "Ada", "done", {}}, {2, "Two", "Bo", "broken", {7}}};
        const auto claim = [](int job, const QString &standing, int proof, const QString &text) {
            return QJsonObject{{"type", "claim"},
                               {"job", job},
                               {"standing", standing},
                               {"proof", proof},
                               {"text", text}};
        };
        const auto update = readUpdate({claim(1, "done", 0, "Done"),
                                        claim(1, "done", 0, "Done twice"),
                                        claim(2, "done", 0, "Fine"),
                                        claim(2, "broken", 8, "Wrong proof"),
                                        claim(9, "done", 0, "Who?"),
                                        claim(2, "broken", 7, ""),
                                        claim(2, "broken", 7, "It broke a rule"),
                                        {{"type", "claim"}, {"text", "All is well"}}},
                                       facts);
        QCOMPARE(update.claims,
                 (std::vector<Claim>{{"Done", 1, "done", 0}, {"It broke a rule", 2, "broken", 7}}));
        QCOMPARE(update.dropped, 6);
    }
    void badReviewers_data() {
        QTest::addColumn<QString>("mode");
        QTest::addColumn<int>("result");
        QTest::addColumn<QString>("standing");
        QTest::newRow("silent") << "silent" << int(Result::missing) << "unchecked";
        QTest::newRow("crash") << "crash" << int(Result::error) << "unchecked";
        QTest::newRow("twice") << "twice" << int(Result::unsure) << "asking";
    }
    void badReviewers() {
        QFETCH(QString, mode);
        QFETCH(int, result);
        QFETCH(QString, standing);
        open({mode});
        run();
        QCOMPARE(int(this->result(Id::comments)), result);
        QCOMPARE(this->result(Id::tests), Result::pass);
        QCOMPARE(job(1)["standing"], QVariant(standing));
        QVERIFY(!job(1)["ready"].toBool());
        QCOMPARE(office::Store(dir->filePath("jobs.sqlite")).revision("sample-practice"), 2);
    }
    void reviewerCannotEdit() {
        open({"sneaky", QFileInfo(dir->path()).canonicalFilePath() + "/root/jobs/job-1/tree/one.md"});
        run();
        QCOMPARE(result(Id::comments), Result::stale);
        QVERIFY(!job(1)["ready"].toBool());
    }
    void chiefCannotReachFurther() {
        open({"sneaky"});
        crew->propose("Tidy up", {"notes"});
        QTRY_VERIFY(!crew->state()["plan"].toMap()["thinking"].toBool());
        const auto plan = crew->state()["plan"].toMap();
        QCOMPARE(plan["limits"].toStringList(), QStringList{"notes"});
        QCOMPARE(plan["goal"], QVariant("Tidy up"));
        QVERIFY(!plan["jobs"].toList()[0].toMap()["flaw"].toString().isEmpty());
        crew->approve(plan["jobs"].toList(), {"notes"});
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        QCOMPARE(office::Store(dir->filePath("jobs.sqlite")).revision("sample-practice"), 2);
        QVERIFY(!QFile::exists(dir->filePath("root/practice/plan.md")));
    }
};
QTEST_GUILESS_MAIN(TrustTest)
#include "trust.moc"
