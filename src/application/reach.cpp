#include "crew.hpp"
#include "secrets.hpp"
#include <algorithm>
#include <ranges>
namespace live {
using office::Phase;
using office::Work;
Reach Crew::reach(const QString &where) const {
    const int saved = store.setting("reach:" + where).toInt();
    return saved > int(Reach::ask) && saved <= int(Reach::full) ? Reach(saved) : Reach::ask;
}
void Crew::extend(int chosen) {
    if (practising(project) || chosen < int(Reach::ask) || chosen > int(Reach::full))
        return publish();
    trouble.clear();
    store.setting("reach:" + project, QString::number(chosen));
    store.setting(slot("deliver"), chosen >= int(Reach::hands) ? "yes" : "no");
    store.setting("trust:" + project, "");
    std::vector<int> waiting;
    for (const auto &id : asks | std::views::keys)
        if (concerns(id))
            waiting.push_back(id);
    if (chosen >= int(Reach::checks))
        for (const int id : waiting) {
            auto *w = find(id);
            if (id == 0)
                prove();
            else if (w && (reviews.contains(id) || unchanged(*w)))
                test(*w);
        }
    for (auto &w : works)
        if (w.project == project && open(w))
            broaden(w);
    if (!thinking())
        embark();
    gather();
    if (delivering() && !merged.isEmpty() &&
        merged.value("check").toInt() == int(policy::Result::pass) && merged.value("proven").toBool())
        return offer();
    publish();
}
void Crew::broaden(Work &w) {
    const auto found = strays.find(w.id);
    if (found == strays.end() || reach(w.project) < Reach::hands ||
        store.setting("roam:" + QString::number(w.id)) != "yes")
        return;
    const auto files = found->second;
    if (std::ranges::any_of(files, [](const QString &file) {
            return concealed(file) || hush(file) != file || file.startsWith(".git");
        }))
        return;
    auto wider = board();
    const auto job = std::ranges::find(wider, w.id, &office::Job::id);
    for (const auto &file : files)
        job->paths.push_back(file.toStdString());
    if (std::ranges::any_of(wider, [&](const office::Job &other) {
            return other.id != w.id && (other.phase == Phase::running || other.phase == Phase::paused) &&
                   office::overlaps(*job, other);
        }))
        return;
    w.paths += files;
    strays.erase(found);
    store.save(w);
    store.note(w.id, "The app", "allowed more files");
}
void Crew::embark() {
    if (!plan || plan->own || plan->jobs.empty() || !plan->asks.empty() || plan->left ||
        reach(project) < Reach::hands)
        return;
    QVariantList jobs;
    for (const auto &draft : plan->jobs)
        jobs.append(showDraft(draft));
    const auto limits = plan->limits;
    approve(jobs, limits, true);
}
}
