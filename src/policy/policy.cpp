#include "policy.hpp"
#include <algorithm>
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
        const auto choices = options(id);
        if (s.check != none && std::ranges::find(choices, s.check) == choices.end())
            return {};
        p[i] = s;
    }
    return p;
}
std::vector<Check> options(Id id) {
    using enum Check;
    switch (id) {
    case Id::comments:
    case Id::rootCause:
        return {manual};
    case Id::tests:
        return {behavior, manual};
    case Id::boundaries:
        return {dependency};
    case Id::evidence:
        return {criteria};
    case Id::mutation:
        return {mutation};
    case Id::formal:
        return {proof};
    case Id::review:
        return {independent};
    }
    return {};
}
std::vector<Change> compare(const Profile &before, const Profile &after) {
    std::vector<Change> changes;
    for (size_t i = 0; i < before.size(); ++i) {
        const auto &a = before[i];
        const auto &b = after[i];
        if (a == b)
            continue;
        const bool lighter = a.check == Check::behavior && b.check == Check::manual;
        const bool unchecked = a.check != Check::none && b.check == Check::none;
        changes.push_back({static_cast<Id>(i), a, b, b.mode < a.mode || lighter || unchecked});
    }
    return changes;
}
std::vector<Id> unbound(const Profile &profile, const Checks &available) {
    std::vector<Id> ids;
    for (size_t i = 0; i < profile.size(); ++i)
        if (profile[i].mode == Mode::require && !available.contains(profile[i].check))
            ids.push_back(static_cast<Id>(i));
    return ids;
}
Decision preview(const Profile &profile, Scope scope, Run run, const Evidence &evidence) {
    std::vector<Rule> rules;
    for (size_t i = 0; i < profile.size(); ++i) {
        if (!applies(static_cast<Id>(i), scope))
            continue;
        const auto found = evidence.find(profile[i].check);
        rules.push_back({profile[i].mode, found == evidence.end() ? Result::missing : found->second});
    }
    return evaluate(run, true, rules);
}
Result checklist(std::span<const Step> steps) {
    auto blank = [](const std::string &text) {
        return text.find_first_not_of(" \t\n\r") == std::string::npos;
    };
    std::vector<Result> results;
    for (const auto &s : steps) {
        const bool complete =
            !blank(s.action) && !blank(s.expected) && !blank(s.observed) && !blank(s.observer);
        results.push_back(complete || s.result == Result::fail ? s.result : Result::missing);
    }
    return coverage(steps.size(), results, true);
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
