#include "policy.hpp"
#include <array>
#include <cstdlib>
#include <iostream>
#include <span>
#include <string_view>

using namespace policy;
void expect(bool condition, std::string_view scenario) {
    if (!condition) {
        std::cerr << scenario << '\n';
        std::exit(EXIT_FAILURE);
    }
}

int main() {
    using enum Mode;
    using enum Result;
    using enum Verdict;
    constexpr Rule good{require, pass};
    constexpr Rule bad{require, fail};
    constexpr Rule absent{require, missing};
    constexpr Rule optional{warn, unsupported};
    expect(evaluate(Run::succeeded, true, {}) == Decision{unverified, false}, "empty policy");
    expect(evaluate(Run::succeeded, true, std::array{good, absent}) == Decision{pending, false},
           "Amber");
    expect(evaluate(Run::succeeded, true, std::array{good, optional}) == Decision{verified, true},
           "Birch");
    expect(evaluate(Run::succeeded, true, std::array{absent, bad, optional}) == Decision{blocked, true},
           "failure precedence");
    expect(evaluate(Run::cancelled, true, std::array{good}).verdict == unverified, "cancelled run");
    expect(evaluate(Run::unknown, true, std::array{good}).verdict == pending, "unknown run");
    expect(evaluate(Run::succeeded, false, std::array{bad}).verdict == pending,
           "prior failure belongs to old change");

    constexpr std::array modes{off, guide, warn, require};
    constexpr std::array results{pass,  fail,    missing,     stale,  denied,
                                 error, running, unsupported, skipped};
    constexpr std::array runs{Run::succeeded, Run::failed, Run::cancelled, Run::running, Run::unknown};
    int count = 0;
    for (auto run : runs)
        for (bool current : {false, true})
            for (auto a : modes)
                for (auto x : results)
                    for (auto b : modes)
                        for (auto y : results) {
                            const std::array rules{Rule{a, x}, Rule{b, y}};
                            auto decision = evaluate(run, current, rules);
                            expect(decision == evaluate(run, current, std::array{rules[1], rules[0]}),
                                   "order dependence");
                            const bool eligible =
                                current && run == Run::succeeded && (a == require || b == require) &&
                                (a != require || x == pass) && (b != require || y == pass);
                            expect((decision.verdict == verified) == eligible, "verification invariant");
                            expect(decision.warning ==
                                       ((a == warn && x != pass) || (b == warn && y != pass)),
                                   "warning lost");
                            expect((decision.verdict == blocked) ==
                                       (current &&
                                        ((a == require && x == fail) || (b == require && y == fail))),
                                   "blocked invariant");
                            ++count;
                        }
    const auto text = brief(*resolve({}), Scope::code);
    expect(text.contains("[behavioral-tests]") && text.contains("[evidence-before-completion]"),
           "active rules missing from brief");
    expect(!text.contains("[mutation-testing]"), "disabled rule in brief");
    expect(!brief(*resolve({}), Scope::readOnly).contains("[behavioral-tests]"),
           "out of scope rule in brief");
    const Draft relaxed{{Id::evidence, {off, Check::none}}};
    expect(brief(*resolve(relaxed), Scope::readOnly).empty(), "empty brief");
    std::cout << "7 examples and " << count << " two-rule combinations passed\n";
}
