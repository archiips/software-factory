#include "bench.hpp"
class ChecksTest final : public Bench {
    Q_OBJECT
  private slots:
    void init() {
        dir = std::make_unique<QTemporaryDir>();
        open();
    }
    void cleanup() {
        crew.reset();
    }
    void brokenRuleIsSentBack() {
        add("Add up the prices", "Total them", "Ada", {"prices.py"}, {"It adds up"});
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("broken"));
        QCOMPARE(job(1)["verdict"], QVariant(int(Verdict::blocked)));
        const auto comments = part(1, Id::comments);
        QCOMPARE(comments["result"], QVariant(int(Result::fail)));
        QCOMPARE(comments["places"].toStringList(), QStringList{"prices.py:1"});
        QVERIFY(comments["who"] != QVariant("Ada") && comments["who"] != QVariant("You"));
        crew->combine();
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        crew->redo(1);
        QCOMPARE(standing(1), QString("working"));
        settle();
        QCOMPARE(standing(1), QString("done"));
        QVERIFY(!read(job(1)["folder"].toString() + "/prices.py").contains("#"));
        crew->redo(1);
        QCOMPARE(standing(1), QString("done"));
    }
    void repairsSurviveAPause() {
        open("300");
        add("Add up the prices", "Total them", "Ada", {"prices.py"});
        crew->start();
        settle();
        crew->redo(1);
        QTRY_VERIFY(!job(1)["steps"].toStringList().isEmpty());
        crew->pause(1);
        QTRY_COMPARE(phase(1), int(Phase::paused));
        crew->hand(1, "Bo");
        crew->resume(1);
        settle();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(part(1, Id::comments)["who"], QVariant("Cleo"));
    }
    void youCanDisagree() {
        add("Add up the prices", "Total them", "Ada", {"prices.py"});
        crew->start();
        settle();
        const auto who = part(1, Id::comments)["who"];
        crew->settle(1, int(Id::comments), 0, true);
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(part(1, Id::comments)["who"], QVariant("You"));
        QCOMPARE(part(1, Id::comments)["over"], who);
        open();
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(part(1, Id::comments)["over"], who);
        crew->combine();
        QVERIFY(!crew->state()["merged"].toMap().isEmpty());
        crew->settle(1, int(Id::comments), 0, false);
        QCOMPARE(standing(1), QString("broken"));
        QVERIFY(crew->state()["merged"].toMap().isEmpty());
        crew->settle(1, int(Id::tests), 0, true);
        crew->settle(1, int(Id::comments), 1, true);
        crew->settle(1, int(Id::comments), -1, true);
        crew->settle(1, int(Id::review), 0, true);
        crew->settle(1, 99, 0, true);
        QCOMPARE(standing(1), QString("broken"));
    }
    void repeatedDisagreementsAreCounted() {
        const auto doubted = [&](int id) { return rule(id, Id::comments)["doubted"].toInt(); };
        for (const int id : {1, 2, 3}) {
            add("Prices", "Total them", "Ada", {QString("%1/prices.py").arg(id)});
            crew->start();
            settle();
            QCOMPARE(standing(id), QString("broken"));
            QCOMPARE(doubted(id), 0);
            crew->settle(id, int(Id::comments), 0, true);
            QCOMPARE(doubted(id), id);
        }
        crew->settle(3, int(Id::comments), 0, false);
        QCOMPARE(doubted(3), 0);
        QCOMPARE(doubted(1), 2);
        crew->redo(3);
        settle();
        QCOMPARE(standing(3), QString("done"));
        crew->settle(3, int(Id::comments), 0, false);
        QVERIFY(!part(3, Id::comments)["over"].toString().isEmpty());
        QCOMPARE(doubted(1), 2);
        rules({{Id::comments, {Mode::require, Check::independent}}});
        add("Prices", "Total them", "Ada", {"4/prices.py"});
        crew->start();
        settle();
        crew->settle(4, int(Id::comments), 0, true);
        QCOMPARE(doubted(4), 1);
    }
    void answersOnlyCountForTheseFiles() {
        add("Post", "Write it", "Ada", {"post.md"}, {"It feels exciting"});
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("asking"));
        write(job(1)["folder"].toString() + "/post.md", "changed behind your back\n");
        crew->settle(1, int(Id::evidence), 0, true);
        QVERIFY(trouble().contains("changed"));
        QCOMPARE(standing(1), QString("checking"));
        settle();
        QCOMPARE(standing(1), QString("asking"));
        crew->settle(1, int(Id::evidence), 0, true);
        QCOMPARE(standing(1), QString("done"));
    }
    void checklistIsYours() {
        rules(
            {{Id::boundaries, {Mode::off, Check::none}}, {Id::comments, {Mode::require, Check::manual}}},
            R"(,"manual":[{"action":"Open it","expected":"It reads well"},)"
            R"({"action":"Say it aloud","expected":"It sounds right"}])");
        add("Post", "Write it", "Ada", {"post.md"});
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("ticking"));
        QCOMPARE(part(1, Id::comments, 1)["expected"], QVariant("It sounds right"));
        crew->tick(1, 0, true);
        QCOMPARE(standing(1), QString("ticking"));
        crew->tick(1, 1, false);
        QCOMPARE(standing(1), QString("broken"));
        crew->tick(1, 1, true);
        crew->tick(1, 2, true);
        crew->tick(1, -1, true);
        QCOMPARE(standing(1), QString("done"));
        QCOMPARE(part(1, Id::comments)["note"], QVariant("It reads well"));
        rules({});
        QCOMPARE(standing(1), QString("done"));
        write(job(1)["folder"].toString() + "/post.md", "changed\n");
        crew->check(1);
        settle();
        QCOMPARE(standing(1), QString("ticking"));
        QCOMPARE(part(1, Id::comments)["result"], QVariant(int(Result::stale)));
    }
    void bugFixesNeedTheirCause() {
        rules({{Id::boundaries, {Mode::off, Check::none}},
               {Id::rootCause, {Mode::require, Check::independent}}});
        add("Fix the note", "Mend it", "Ada", {"note.md"}, {}, true);
        add("Write a note", "Say it", "Bo", {"other.md"});
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("broken"));
        QCOMPARE(part(1, Id::rootCause)["note"], QVariant("There's no test for this bug."));
        QCOMPARE(standing(2), QString("done"));
        QVERIFY(rule(2, Id::rootCause).isEmpty());
    }
    void warningsDontBlock() {
        rules({{Id::boundaries, {Mode::warn, Check::none}},
               {Id::comments, {Mode::warn, Check::independent}}});
        add("Add up the prices", "Total them", "Ada", {"prices.py"});
        crew->start();
        settle();
        QCOMPARE(standing(1), QString("warned"));
        QCOMPARE(rule(1, Id::boundaries)["result"], QVariant(int(Result::unsupported)));
        QVERIFY(job(1)["ready"].toBool());
    }
    void nobodyLeftToReview() {
        open("300");
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        for (const auto &next : {"Bo", "Cleo"}) {
            QTRY_VERIFY(!job(1)["steps"].toStringList().isEmpty());
            crew->pause(1);
            QTRY_COMPARE(phase(1), int(Phase::paused));
            crew->hand(1, next);
            crew->resume(1);
        }
        settle();
        QCOMPARE(standing(1), QString("asking"));
        QVERIFY(part(1, Id::evidence)["note"].toString().contains("Every bot"));
        crew->settle(1, int(Id::evidence), 0, true);
        crew->settle(1, int(Id::comments), 0, true);
        QCOMPARE(standing(1), QString("done"));
    }
    void closingMidCheckIsNotAPass() {
        open("500");
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        QTRY_COMPARE(standing(1), QString("checking"));
        open();
        QCOMPARE(standing(1), QString("unchecked"));
        QCOMPARE(part(1, Id::comments)["result"], QVariant(int(Result::error)));
        crew->check(1);
        settle();
        QCOMPARE(standing(1), QString("done"));
    }
    void leavingOutStopsTheCheck() {
        open("500");
        add("One", "Say one", "Ada", {"one.md"});
        crew->start();
        QTRY_COMPARE(standing(1), QString("checking"));
        crew->settle(1, int(Id::comments), 0, true);
        QCOMPARE(standing(1), QString("checking"));
        crew->drop(1);
        QCOMPARE(crew->state()["checking"], QVariant(0));
        QCOMPARE(part(1, Id::comments)["result"], QVariant(int(Result::skipped)));
    }
    void chiefSuggestsAndYouDecide() {
        crew->propose("Open a shop: write a welcome note, list the hours and add up the prices",
                      {"shop"});
        QVERIFY(crew->state()["plan"].toMap()["thinking"].toBool());
        QTRY_VERIFY(!crew->state()["plan"].toMap()["thinking"].toBool());
        auto plan = crew->state()["plan"].toMap();
        auto jobs = plan["jobs"].toList();
        QCOMPARE(jobs.size(), 3);
        QVERIFY(!plan["outcome"].toString().isEmpty() && !plan["bounds"].toString().isEmpty());
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        auto first = jobs[0].toMap();
        QCOMPARE(first["paths"].toStringList(), QStringList{"shop/welcome-note.md"});
        QVERIFY(first["flaw"].toString().isEmpty());
        first["paths"] = QStringList{"elsewhere.md"};
        jobs[0] = first;
        crew->approve(jobs, {"shop"});
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        QVERIFY(crew->state()["plan"].toMap()["jobs"].toList()[0].toMap()["flaw"].toString().contains(
            "outside"));
        open();
        QCOMPARE(crew->state()["plan"].toMap()["jobs"].toList()[0].toMap()["paths"].toStringList(),
                 QStringList{"elsewhere.md"});
        crew->amend(jobs, {});
        crew->approve({}, {});
        QVariantList many;
        for (int i = 0; i < 9; ++i)
            many.append(jobs[1]);
        crew->approve(many, {});
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        jobs.removeAt(1);
        first["title"] = "Say hello";
        first["owner"] = "Cleo";
        jobs[0] = first;
        crew->approve(jobs, {});
        QCOMPARE(crew->state()["jobs"].toList().size(), 2);
        QCOMPARE(job(1)["title"], QVariant("Say hello"));
        QCOMPARE(job(1)["owner"], QVariant("Cleo"));
        QCOMPARE(phase(1), int(Phase::queued));
        QCOMPARE(job(1)["story"].toList()[0].toMap()["who"], QVariant("Chief"));
        QVERIFY(!crew->state()["plan"].toMap().contains("goal"));
        crew->approve(jobs, {});
        QCOMPARE(crew->state()["jobs"].toList().size(), 2);
        open();
        QVERIFY(!crew->state()["plan"].toMap().contains("goal"));
    }
    void oneJobNeedsNoChief() {
        crew->sketch("  ", {});
        QCOMPARE(crew->state()["plan"].toMap()["trouble"], QVariant("Say what you want done first."));
        crew->sketch("say hello in greetings/hi.md. Keep it short", {});
        const auto plan = crew->state()["plan"].toMap();
        QVERIFY(!plan["thinking"].toBool() && plan["own"].toBool());
        const auto jobs = plan["jobs"].toList();
        QCOMPARE(jobs.size(), 1);
        QCOMPARE(jobs[0].toMap()["title"], QVariant("Say hello in greetings/hi.md"));
        QCOMPARE(jobs[0].toMap()["paths"].toStringList(), QStringList{"greetings/hi.md"});
        open();
        QVERIFY(crew->state()["plan"].toMap()["own"].toBool());
        crew->approve(jobs, {}, true);
        QCOMPARE(phase(1), int(Phase::running));
        QCOMPARE(job(1)["story"].toList()[0].toMap()["who"], QVariant("You"));
        settle();
        QCOMPARE(standing(1), QString("done"));
        QVERIFY(!crew->state()["flowing"].toBool());
        add("Later", "", "Ada", {"later.md"});
        QCOMPARE(phase(2), int(Phase::queued));
        crew->sketch("list the opening hours", {"shop"});
        QCOMPARE(crew->state()["plan"].toMap()["jobs"].toList()[0].toMap()["paths"].toStringList(),
                 QStringList{"shop/opening-hours.md"});
        crew->approve(crew->state()["plan"].toMap()["jobs"].toList(), {"elsewhere"}, true);
        QVERIFY(!crew->state()["flowing"].toBool());
        QCOMPARE(crew->state()["jobs"].toList().size(), 2);
    }
    void chiefSaysBackSmallThingsToo() {
        crew->propose("write a thank you card", {});
        QTRY_VERIFY(!crew->state()["plan"].toMap()["thinking"].toBool());
        const auto plan = crew->state()["plan"].toMap();
        QCOMPARE(plan["jobs"].toList().size(), 1);
        QVERIFY(plan["outcome"].toString().contains("thank you card"));
        crew->correct("write a birthday card");
        QTRY_VERIFY(!crew->state()["plan"].toMap()["thinking"].toBool());
        QVERIFY(crew->state()["plan"].toMap()["outcome"].toString().contains("birthday card"));
        crew->dismiss();
        QVERIFY(crew->state()["jobs"].toList().isEmpty());
        for (const auto &limit : {"../up", "/etc", ".git"}) {
            crew->propose("write a card", {limit});
            QVERIFY(!crew->state()["plan"].toMap()["trouble"].toString().isEmpty());
            QVERIFY(!crew->state()["plan"].toMap()["thinking"].toBool());
        }
        crew->propose("  ", {});
        QVERIFY(!crew->state()["plan"].toMap()["trouble"].toString().isEmpty());
    }
    void updateFollowsTheRecord() {
        add("Post", "Write it", "Ada", {"post.md"}, {"It feels exciting"});
        add("Note", "Write it", "Bo", {"note.md"});
        crew->start();
        settle();
        crew->ask();
        QTRY_VERIFY(!crew->state()["update"].toMap()["thinking"].toBool());
        auto claims = crew->state()["update"].toMap()["claims"].toList();
        QCOMPARE(claims.size(), 2);
        QCOMPARE(claims[0].toMap()["job"], QVariant(1));
        QCOMPARE(claims[0].toMap()["rule"], QVariant(int(Id::evidence)));
        crew->settle(1, int(Id::evidence), 0, true);
        claims = crew->state()["update"].toMap()["claims"].toList();
        QCOMPARE(claims.size(), 1);
        QCOMPARE(claims[0].toMap()["job"], QVariant(2));
        QCOMPARE(crew->state()["update"].toMap()["old"], QVariant(1));
    }
};
QTEST_GUILESS_MAIN(ChecksTest)
#include "checks.moc"
