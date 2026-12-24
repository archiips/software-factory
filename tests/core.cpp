#include "dispatch.hpp"
#include "exercise.hpp"
#include "policy.hpp"
#include "session.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            std::cerr << "failed at " << __LINE__ << " " #x << '\n';                                    \
            std::exit(1);                                                                               \
        }                                                                                               \
    } while (false)
int main() {
    using namespace office;
    const auto trace = sample();
    const auto expected = std::array{State::waiting, State::running, State::finished,
                                     State::failed,  State::stopped, State::running};
    auto rows = replay(trace);
    CHECK(rows.size() == expected.size());
    for (size_t i = 0; i < rows.size(); ++i)
        CHECK(rows[i].state == expected[i]);
    CHECK(!rows.back().online && !rows.back().actionable());
    CHECK(rows.front().actionable() && rows.front().key != rows[1].key);
    CHECK(rows[0].key.native == rows[1].key.native);
    CHECK(rows == replay(trace));
    CHECK(!apply(rows, {{"unknown", 7}, 1, Kind::start}, sampleProviders()));
    auto gap = rows;
    CHECK(apply(gap, {{"Orbit", 7}, 9, Kind::ask}, sampleProviders()));
    CHECK(!gap.front().actionable());
    const auto past = history(trace);
    CHECK(past.size() == trace.size());
    CHECK(past[6].outcome == Outcome::accepted && past[7].outcome == Outcome::repeated);
    CHECK(past[11].outcome == Outcome::accepted);
    CHECK(past[12].outcome == Outcome::late && past[13].outcome == Outcome::closed);
    CHECK(history({{{"Orbit", 7}, 1, Kind::start}, {{"Orbit", 7}, 3, Kind::ask}}).back().outcome ==
          Outcome::gap);
    CHECK(history({{{"Orbit", 7}, 1, Kind::ask}}).front().outcome == Outcome::unknown);
    CHECK(history({{{"Nobody", 7}, 1, Kind::start}}).front().outcome == Outcome::unknown);
    std::set<Key> answers;
    std::set<std::string> asked;
    for (std::uint32_t seed = 0; seed < 500; ++seed) {
        const auto made = exercise(seed);
        CHECK(made.trace == exercise(seed).trace && made.answer == exercise(seed).answer);
        const auto team = replay(made.trace);
        CHECK(team.size() == 10 && made.team.size() == 10);
        std::map<State, int> states;
        int offline = 0;
        int matching = 0;
        for (size_t i = 0; i < team.size(); ++i) {
            CHECK(team[i].key == made.team[i].key);
            offline += !team[i].online;
            if (!team[i].online)
                continue;
            ++states[team[i].state];
            if (team[i].state == State::waiting && made.team[i].project == made.project) {
                ++matching;
                CHECK(team[i].key == made.answer);
            }
        }
        CHECK(matching == 1 && offline == 1);
        CHECK((states == std::map<State, int>{{State::waiting, 2},
                                              {State::running, 4},
                                              {State::finished, 1},
                                              {State::failed, 1},
                                              {State::stopped, 1}}));
        CHECK(made.team.front().project != made.project && team.front().state == State::running);
        CHECK(std::ranges::count(made.choices, made.answer) == 1);
        for (const auto &m : history(made.trace))
            CHECK(m.outcome == Outcome::accepted);
        answers.insert(made.answer);
        asked.insert(made.project);
    }
    CHECK(answers.size() == 18 && asked.size() == 6);
    for (int run = 0; run < 6; ++run) {
        const auto views = order(run);
        for (auto view : {View::list, View::office, View::timeline}) {
            const auto first = std::ranges::find(views, view) - views.begin();
            CHECK(views[static_cast<size_t>(first)] == view && first < 3);
            CHECK(views[static_cast<size_t>(5 - first)] == view);
        }
    }
    CHECK(order(0)[0] != order(1)[0] && order(1)[0] != order(2)[0] && order(0) == order(3));
    const std::vector<Round> fair{{View::list, 1, 4000, 0, true, true},
                                  {View::office, 2, 1000, 1, true, true},
                                  {View::timeline, 3, 3000, 0, true, true},
                                  {View::list, 4, 2000, 0, true, true}};
    CHECK((score(fair, View::list) == Score{3000, 0, 2, 2}));
    CHECK(suggest(fair) == View::list);
    CHECK(!suggest(std::vector<Round>{{View::office, 1, 10, 0, true, false}}));
    CHECK(!suggest(std::vector<Round>{}));
    auto third = sampleProviders();
    third.emplace("Echo", Capabilities{});
    auto events = trace;
    events.push_back({{"Echo", 7}, 1, Kind::start});
    events.push_back({{"Echo", 7}, 2, Kind::ask});
    auto extra = replay(events, third).back();
    CHECK(!extra.actionable() && !extra.caps.resume && !extra.caps.cost);
    std::mt19937 gen(42);
    for (int i = 0; i < 200; ++i) {
        auto seq = trace;
        seq.push_back(trace[gen() % trace.size()]);
        CHECK(replay(seq) == rows);
    }
    using namespace policy;
    CHECK(!applies(Id::tests, Scope::docs));
    CHECK(applies(Id::tests, Scope::code));
    CHECK(applies(Id::rootCause, Scope::bug));
    CHECK(!applies(Id::rootCause, Scope::readOnly));
    CHECK(!resolve({{Id::tests, {Mode::require, static_cast<Check>(127)}}}));
    Draft d;
    auto a = resolve(d);
    CHECK(a && a->size() == 8);
    d[Id::tests] = {Mode::warn, Check::none};
    CHECK(resolve(d) != a);
    d[Id::tests] = {Mode::require, Check::none};
    CHECK(!resolve(d));
    d.clear();
    d[static_cast<Id>(99)] = {};
    CHECK(!resolve(d));
    const auto base = *resolve({});
    const auto strict = *resolve({{Id::review, {Mode::require, Check::independent}}});
    const auto light = *resolve({{Id::tests, {Mode::require, Check::manual}}});
    CHECK(compare(base, base).empty());
    CHECK(compare(base, strict).size() == 1 && !compare(base, strict)[0].weaker);
    CHECK(compare(strict, base)[0].weaker && compare(strict, base)[0].id == Id::review);
    CHECK(compare(base, light)[0].weaker && !compare(light, base)[0].weaker);
    CHECK(compare(base, *resolve({{Id::boundaries, {Mode::warn, Check::none}}}))[0].weaker);
    CHECK((unbound(base, {Check::criteria}) == std::vector{Id::tests}));
    CHECK((unbound(light, {Check::criteria, Check::manual}).empty()));
    CHECK((unbound(strict, {Check::behavior, Check::criteria}) == std::vector{Id::review}));
    Evidence proof{{Check::behavior, Result::pass},
                   {Check::criteria, Result::pass},
                   {Check::dependency, Result::pass}};
    CHECK((preview(base, Scope::code, Run::succeeded, proof) == Decision{Verdict::verified, false}));
    CHECK((preview(strict, Scope::code, Run::succeeded, proof) == Decision{Verdict::pending, false}));
    CHECK((preview(light, Scope::code, Run::succeeded, proof) == Decision{Verdict::pending, false}));
    proof[Check::behavior] = Result::fail;
    CHECK((preview(base, Scope::code, Run::succeeded, proof) == Decision{Verdict::blocked, false}));
    CHECK((preview(base, Scope::docs, Run::succeeded, proof) == Decision{Verdict::verified, false}));
    proof.erase(Check::dependency);
    CHECK(preview(base, Scope::code, Run::succeeded, proof).warning);
    CHECK(checklist({}) == Result::missing);
    std::vector<Step> steps{{"Open the page", "It loads", "It loaded", "Sam", Result::pass}};
    CHECK(checklist(steps) == Result::pass);
    steps.push_back({"Press save", "It saves", " ", "Sam", Result::pass});
    CHECK(checklist(steps) == Result::missing);
    steps.back().result = Result::fail;
    CHECK(checklist(steps) == Result::fail);
    steps = {{"Open the page", "It loads", "looks good", "", Result::pass}};
    CHECK(checklist(steps) == Result::missing);
    CHECK(!acyclic({{1, {2}}, {2, {1}}}));
    CHECK(acyclic({{1, {2}}, {2, {}}}));
    CHECK(!acyclic({{1, {3}}}));
    Attempts ledger;
    CHECK(ledger.start() == 1);
    ledger.finish(1, Result::pass);
    CHECK(ledger.current() == Result::pass);
    CHECK(ledger.start() == 2);
    ledger.finish(1, Result::pass);
    CHECK(ledger.current() == Result::running);
    ledger.finish(2, Result::fail);
    ledger.finish(1, Result::pass);
    CHECK(ledger.current() == Result::fail);
    ledger.finish(2, Result::pass);
    CHECK(ledger.current() == Result::error);
    CHECK(coverage(0, {}, true) == Result::missing);
    CHECK(coverage(2, {Result::pass}, true) == Result::missing);
    CHECK(coverage(1, {Result::pass}, false) == Result::missing);
    CHECK(coverage(1, {Result::pass}, true) == Result::pass);

    const Job api{1, "shop", "ada", {"src/api"}};
    const Job page{2, "shop", "bo", {"src/page.cpp"}};
    const auto touching = [&](std::vector<std::string> paths) {
        return overlaps(api, {3, "shop", "cy", std::move(paths)});
    };
    CHECK(!overlaps(api, page));
    CHECK(touching({"src/API/cart.cpp"}));
    CHECK(touching({"./src//"}));
    CHECK(!touching({"src/api2"}));
    CHECK(touching({}));
    CHECK(touching({"docs/../src"}));
    CHECK(!overlaps(api, {3, "blog", "cy", {"src/api"}}));
    CHECK(tidyPath("a/./b//c") == "a/b/c");
    CHECK(!tidyPath("/etc") && !tidyPath("a/../b") && !tidyPath("a\\b"));
    std::vector<Job> queue{api, page, {3, "shop", "cy", {"src"}}, {4, "blog", "di", {"src"}}};
    const std::vector<Wait> waits{
        {1, Hold::none, 0}, {2, Hold::none, 0}, {3, Hold::overlap, 1}, {4, Hold::limit, 0}};
    CHECK(schedule(queue) == waits);
    CHECK(!begin(queue, 3) && !begin(queue, 9));
    CHECK(begin(queue, 1) && begin(queue, 2));
    CHECK(!begin(queue, 1) && !begin(queue, 4));
    CHECK(begin(queue, 4, 3));
    queue[0].phase = Phase::paused;
    queue[1].phase = queue[3].phase = Phase::ended;
    CHECK(!begin(queue, 3));
    queue[0].phase = Phase::ended;
    CHECK(begin(queue, 3));
    std::vector<Job> twins{api, api};
    CHECK(!begin(twins, 1));
    std::vector<Job> single{{5, "shop", "alice", {"src"}}};
    CHECK(begin(single, 5));
    CHECK(!transfer(single[0], "bob"));
    single[0].phase = Phase::paused;
    CHECK(transfer(single[0], "bob"));
    CHECK(!transfer(single[0], "") && !transfer(single[0], "bob"));
    CHECK(!independent(single[0], "alice") && !independent(single[0], "bob"));
    CHECK(independent(single[0], "cleo") && !independent(single[0], ""));
}
