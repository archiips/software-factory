#include "policy.hpp"
#include "session.hpp"
#include <cstdlib>
#include <iostream>
#include <random>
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
}
