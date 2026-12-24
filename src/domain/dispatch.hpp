#pragma once
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace office {
enum class Phase { queued, running, paused, ended };
enum class Hold { none, limit, overlap };
struct Job {
    int id;
    std::string project;
    std::string owner;
    std::vector<std::string> paths;
    Phase phase = Phase::queued;
    std::set<std::string> contributors{};
    bool operator==(const Job &) const = default;
};
struct Wait {
    int job;
    Hold hold;
    int behind;
    bool operator==(const Wait &) const = default;
};
std::optional<std::string> tidyPath(const std::string &);
bool overlaps(const Job &, const Job &);
std::vector<Wait> schedule(const std::vector<Job> &, size_t limit = 2);
bool begin(std::vector<Job> &, int id, size_t limit = 2);
bool transfer(Job &, const std::string &owner);
bool independent(const Job &, const std::string &reviewer);
}
