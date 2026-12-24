#include "policy.hpp"
#include <algorithm>
#include <set>
namespace policy {
Decision evaluate(Run run, bool subject_current, std::span<const Rule> applicable) {
    bool required = false;
    bool failed = false;
    bool incomplete = false;
    bool warning = false;
    for (const auto &[mode, result] : applicable) {
        if (mode == Mode::warn && result != Result::pass)
            warning = true;
        if (mode != Mode::require)
            continue;
        required = true;
        if (result == Result::fail)
            failed = true;
        else if (result != Result::pass)
            incomplete = true;
    }
    if (!subject_current)
        return {Verdict::pending, warning};
    if (failed)
        return {Verdict::blocked, warning};
    if (!required)
        return {Verdict::unverified, warning};
    if (incomplete || run == Run::running || run == Run::unknown)
        return {Verdict::pending, warning};
    if (run != Run::succeeded)
        return {Verdict::unverified, warning};
    return {Verdict::verified, warning};
}

std::optional<Profile> resolve(const Draft &draft) {
    using enum Mode;
    using enum Check;
    constexpr std::array allowed{manual,   manual,   behavior, dependency,
                                 criteria, mutation, proof,    independent};
    Profile p{{{guide, none},
               {guide, none},
               {require, behavior},
               {warn, dependency},
               {require, criteria},
               {off, none},
               {off, none},
               {off, none}}};
    for (auto [id, s] : draft) {
        auto i = static_cast<size_t>(id);
        if (i >= p.size() || s.mode < off || s.mode > require)
            return {};
        if (s.mode == require && s.check == none)
            return {};
        if ((s.mode == guide || s.mode == off) && s.check != none)
            return {};
        if (s.check != none && s.check != allowed[i] && !(id == Id::tests && s.check == manual))
            return {};
        p[i] = s;
    }
    return p;
}
bool applies(Id id, Scope scope) {
    if (id == Id::rootCause)
        return scope == Scope::bug;
    if (id == Id::review || id == Id::evidence)
        return true;
    return scope == Scope::code || scope == Scope::bug;
}
std::string brief(const Profile &profile, Scope scope) {
    constexpr std::array rules{
        "[minimal-comments] Prefer clear names and executable constraints over comments.",
        "[root-cause-fixes] Reproduce the bug, name the failed assumption and add a regression case.",
        "[behavioral-tests] Changes need a passing behavior check approved for this project.",
        "[architecture-boundaries] Keep to the configured dependency direction.",
        "[evidence-before-completion] Meet each stated acceptance criterion. Your own summary is not "
        "evidence.",
        "[mutation-testing] Selected modules must pass the configured mutation check.",
        "[formal-verification] State the exact property and scope that was checked.",
        "[independent-review] A reviewer who did not contribute must accept the change."};
    std::string text;
    for (size_t i = 0; i < rules.size(); ++i)
        if (profile[i].mode != Mode::off && applies(static_cast<Id>(i), scope))
            text += (text.empty() ? "" : " ") + std::string(rules[i]);
    return text;
}
bool acyclic(const Graph &graph) {
    std::set<int> done, visiting;
    auto visit = [&](auto &&self, int id) -> bool {
        if (done.contains(id))
            return true;
        if (!graph.contains(id) || !visiting.insert(id).second)
            return false;
        for (int next : graph.at(id))
            if (!self(self, next))
                return false;
        visiting.erase(id);
        done.insert(id);
        return true;
    };
    for (const auto &entry : graph)
        if (!visit(visit, entry.first))
            return false;
    return true;
}
void Attempts::finish(int attempt, Result result) {
    if (!number || attempt != number || result == Result::running)
        return;
    if (status == Result::running)
        status = result;
    else if (status != result)
        status = Result::error;
}
Result coverage(size_t expected, const std::vector<Result> &results, bool trusted) {
    if (!trusted || !expected)
        return Result::missing;
    if (std::ranges::find(results, Result::fail) != results.end())
        return Result::fail;
    if (results.size() != expected)
        return Result::missing;
    for (auto r : results)
        if (r != Result::pass)
            return r;
    return Result::pass;
}
}
