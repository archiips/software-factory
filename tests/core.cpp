#include "dispatch.hpp"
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
    const auto shy = *resolve({{Id::comments, {Mode::require, Check::independent}},
                               {Id::rootCause, {Mode::require, Check::independent}},
                               {Id::review, {Mode::require, Check::independent}}});
    Findings each{{Id::comments, Result::pass},
                  {Id::tests, Result::pass},
                  {Id::boundaries, Result::pass},
                  {Id::evidence, Result::pass},
                  {Id::review, Result::unsure}};
    CHECK((judge(shy, Scope::code, Run::succeeded, each) == Decision{Verdict::pending, false}));
    each[Id::review] = Result::pass;
    CHECK((judge(shy, Scope::code, Run::succeeded, each) == Decision{Verdict::verified, false}));
    CHECK((judge(shy, Scope::bug, Run::succeeded, each) == Decision{Verdict::pending, false}));
    each[Id::comments] = Result::fail;
    CHECK((judge(shy, Scope::code, Run::succeeded, each) == Decision{Verdict::blocked, false}));
    CHECK((checked(shy, Scope::code) ==
           std::vector{Id::comments, Id::tests, Id::boundaries, Id::evidence, Id::review}));
    CHECK(checked(shy, Scope::bug).size() == 6);
    for (auto id : {Id::comments, Id::rootCause, Id::review})
        CHECK(!question(id).empty());
    const std::map<Id, std::set<Check>> catalog{{Id::comments, {Check::independent, Check::manual}},
                                                {Id::rootCause, {Check::independent, Check::manual}},
                                                {Id::tests, {Check::behavior, Check::manual}},
                                                {Id::boundaries, {Check::dependency}},
                                                {Id::evidence, {Check::criteria}},
                                                {Id::mutation, {Check::mutation}},
                                                {Id::formal, {Check::proof}},
                                                {Id::review, {Check::independent}}};
    const std::map<Id, std::set<Scope>> reach{
        {Id::comments, {Scope::code, Scope::bug}},
        {Id::rootCause, {Scope::bug}},
        {Id::tests, {Scope::code, Scope::bug}},
        {Id::boundaries, {Scope::code, Scope::bug}},
        {Id::evidence, {Scope::code, Scope::bug, Scope::docs, Scope::readOnly}},
        {Id::mutation, {Scope::code, Scope::bug}},
        {Id::formal, {Scope::code, Scope::bug}},
        {Id::review, {Scope::code, Scope::bug, Scope::docs, Scope::readOnly}}};
    CHECK(catalog.size() == base.size());
    Draft quiet;
    for (const auto &[id, checks] : catalog)
        quiet[id] = {Mode::off, Check::none};
    int tried = 0;
    for (const auto &[id, checks] : catalog)
        for (int c = 0; c <= int(Check::independent); ++c)
            for (int m = 0; m <= int(Mode::require); ++m) {
                const auto check = Check(c);
                const auto mode = Mode(m);
                auto draft = quiet;
                draft[id] = {mode, check};
                const auto profile = resolve(draft);
                const bool allowed = check == Check::none ? mode != Mode::require
                                                          : mode >= Mode::warn && checks.contains(check);
                CHECK(profile.has_value() == allowed);
                if (!profile)
                    continue;
                CHECK((unbound(*profile, {}) ==
                       (mode == Mode::require ? std::vector{id} : std::vector<Id>{})));
                for (int s = 0; s <= int(Scope::readOnly); ++s)
                    for (int r = 0; r <= int(Result::unsure); ++r)
                        for (int run = 0; run <= int(Run::unknown); ++run) {
                            const auto result = Result(r);
                            const bool counts = reach.at(id).contains(Scope(s));
                            const bool needed = counts && mode == Mode::require;
                            const bool over = run != int(Run::running) && run != int(Run::unknown);
                            Decision wanted{Verdict::unverified,
                                            counts && mode == Mode::warn && result != Result::pass};
                            if (needed && result == Result::fail)
                                wanted.verdict = Verdict::blocked;
                            else if (needed && (result != Result::pass || !over))
                                wanted.verdict = Verdict::pending;
                            else if (needed && Run(run) == Run::succeeded)
                                wanted.verdict = Verdict::verified;
                            CHECK(judge(*profile, Scope(s), Run(run), {{id, result}}) == wanted);
                            ++tried;
                        }
                for (const auto &[other, unused] : catalog)
                    if (other != id && mode == Mode::require)
                        CHECK(judge(*profile, Scope::bug, Run::succeeded, {{other, Result::pass}})
                                  .verdict == Verdict::pending);
            }
    CHECK(tried == 8 * 3 * 200 + 11 * 2 * 200);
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
