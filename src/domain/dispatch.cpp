#include "dispatch.hpp"
#include <algorithm>
namespace office {
namespace {
std::string fold(std::string text) {
    std::ranges::transform(text, text.begin(),
                           [](char c) { return c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c; });
    return text;
}
bool inside(const std::string &path, const std::string &folder) {
    return folder.empty() || path == folder || path.starts_with(folder + "/");
}
bool holds(const Job &job) {
    return job.phase == Phase::running || job.phase == Phase::paused;
}
}
std::optional<std::string> tidyPath(const std::string &path) {
    if (path.starts_with('/') || path.find('\\') != std::string::npos ||
        path.find('\0') != std::string::npos)
        return {};
    std::string clean;
    size_t from = 0;
    while (from <= path.size()) {
        const auto to = std::min(path.find('/', from), path.size());
        const auto part = path.substr(from, to - from);
        if (part == "..")
            return {};
        if (!part.empty() && part != ".")
            clean += (clean.empty() ? "" : "/") + part;
        from = to + 1;
    }
    return clean;
}
bool overlaps(const Job &a, const Job &b) {
    if (a.project != b.project)
        return false;
    if (a.paths.empty() || b.paths.empty())
        return true;
    for (const auto &x : a.paths)
        for (const auto &y : b.paths) {
            const auto left = tidyPath(x);
            const auto right = tidyPath(y);
            if (!left || !right)
                return true;
            if (inside(fold(*left), fold(*right)) || inside(fold(*right), fold(*left)))
                return true;
        }
    return false;
}
std::vector<Wait> schedule(const std::vector<Job> &jobs, size_t limit) {
    std::vector<Wait> result;
    auto busy = static_cast<size_t>(std::ranges::count(jobs, Phase::running, &Job::phase));
    for (auto job = jobs.begin(); job != jobs.end(); ++job) {
        if (job->phase != Phase::queued)
            continue;
        const auto rival = std::ranges::find_if(jobs, [&](const Job &other) {
            return other.id != job->id && overlaps(*job, other) &&
                   (holds(other) || (other.phase == Phase::queued && &other < &*job));
        });
        if (rival != jobs.end())
            result.push_back({job->id, Hold::overlap, rival->id});
        else if (busy >= limit)
            result.push_back({job->id, Hold::limit, 0});
        else {
            ++busy;
            result.push_back({job->id, Hold::none, 0});
        }
    }
    return result;
}
bool begin(std::vector<Job> &jobs, int id, size_t limit) {
    const auto job = std::ranges::find(jobs, id, &Job::id);
    if (job == jobs.end() || job->owner.empty() || job->project.empty() ||
        std::ranges::count(jobs, id, &Job::id) != 1)
        return false;
    const auto waits = schedule(jobs, limit);
    const auto wait = std::ranges::find(waits, id, &Wait::job);
    if (wait == waits.end() || wait->hold != Hold::none)
        return false;
    job->phase = Phase::running;
    job->contributors.insert(job->owner);
    return true;
}
bool transfer(Job &job, const std::string &owner) {
    if (owner.empty() || owner == job.owner || job.phase == Phase::running || job.phase == Phase::ended)
        return false;
    job.owner = owner;
    if (job.phase == Phase::paused)
        job.contributors.insert(owner);
    return true;
}
bool independent(const Job &job, const std::string &reviewer) {
    return !reviewer.empty() && reviewer != job.owner && !job.contributors.contains(reviewer);
}
}
