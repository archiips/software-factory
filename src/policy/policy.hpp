#pragma once
#include <array>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>
namespace policy {
enum class Mode { off, guide, warn, require };
enum class Result { pass, fail, missing, stale, denied, error, running, unsupported, skipped, unsure };
enum class Run { succeeded, failed, cancelled, running, unknown };
enum class Verdict { verified, blocked, pending, unverified };

struct Rule {
    Mode mode;
    Result result;
};

struct Decision {
    Verdict verdict;
    bool warning;
    bool operator==(const Decision &) const = default;
};

Decision evaluate(Run run, bool subject_current, std::span<const Rule> applicable);
enum class Id { comments, rootCause, tests, boundaries, evidence, mutation, formal, review };
enum class Check { none, manual, behavior, dependency, criteria, mutation, proof, independent };
enum class Scope { code, bug, docs, readOnly };
struct Setting {
    Mode mode;
    Check check;
    bool operator==(const Setting &) const = default;
};
using Draft = std::map<Id, Setting>;
using Profile = std::array<Setting, 8>;
std::optional<Profile> resolve(const Draft &);
bool applies(Id, Scope);
std::string brief(const Profile &, Scope);
using Graph = std::map<int, std::vector<int>>;
bool acyclic(const Graph &);
class Attempts {
    int number = 0;
    Result status = Result::missing;

  public:
    int start() {
        status = Result::running;
        return ++number;
    }
    void finish(int attempt, Result result);
    Result current() const {
        return status;
    }
};
struct Change {
    Id id;
    Setting before;
    Setting after;
    bool weaker;
    bool operator==(const Change &) const = default;
};
using Checks = std::set<Check>;
using Evidence = std::map<Check, Result>;
using Findings = std::map<Id, Result>;
struct Step {
    std::string action;
    std::string expected;
    std::string observed;
    std::string observer;
    Result result;
};
std::vector<Check> options(Id);
std::vector<Change> compare(const Profile &before, const Profile &after);
std::vector<Id> unbound(const Profile &, const Checks &available);
Decision preview(const Profile &, Scope, Run, const Evidence &);
Decision judge(const Profile &, Scope, Run, const Findings &);
std::vector<Id> checked(const Profile &, Scope);
std::string question(Id);
std::string name(Id);
Result checklist(std::span<const Step>);
Result coverage(size_t expected, const std::vector<Result> &, bool trusted);
}
