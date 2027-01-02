#include "crew.hpp"
#include <algorithm>
namespace live {
using namespace office;
using policy::Result;
namespace {
constexpr int together = 0;
}
QString Crew::overtaken() {
    return "Your main branch changed after this was tested.";
}
void Crew::readvise(const QString &where, const QString &link, const QString &words) {
    auto all = recorded(where);
    const auto found = std::ranges::find(all, link, &Pull::link);
    if (found == all.end() || found->advice == words)
        return;
    found->advice = words;
    record(where, all);
}
void Crew::renew(const QString &link) {
    if (courier && !trip.watching)
        return publish();
    courier.reset();
    trouble.clear();
    clash.clear();
    weigh();
    const auto found = std::ranges::find(pulls, link, &Pull::link);
    if (!parcel || found == pulls.end() || found->local || found->advice != overtaken())
        return publish();
    if (!merged.isEmpty()) {
        trouble = "Finish the work that's put together first. Then the app can test this again.";
        return publish();
    }
    const int turn = store.setting("turn").toInt() + 1;
    store.setting("turn", QString::number(turn));
    Space made;
    const auto refusal = spaces.renew(home(project), "together-" + QString::number(turn), found->head,
                                      parcel->base, made, clash);
    if (refusal != Refusal::none) {
        if (refusal == Refusal::conflict) {
            const auto files = clash.mid(0, 3).join(", ");
            clash.clear();
            readvise(project, link,
                     "Your main branch and this work changed the same lines in " + files +
                         ". Close it on GitHub, then ask for the work again.");
        } else
            trouble = refusal == Refusal::moved
                          ? "This Mac doesn't have GitHub's latest version. Run git pull in the project "
                            "first."
                      : refusal == Refusal::unsaved
                          ? "The project has unsaved changes. Commit or undo them first."
                          : "Git could not finish that. Nothing was deleted.";
        return publish();
    }
    QVariantList ids;
    for (const int id : found->jobs)
        ids.append(id);
    const auto files = spaces.changed(made).value_or(QStringList{});
    merged = {{"space", made.id},
              {"base", made.base.left(8)},
              {"jobs", ids},
              {"files", files},
              {"check", int(whole(made, files))},
              {"revision", shelf(project).revision(project)},
              {"fingerprint", spaces.fingerprint(made)},
              {"renews", link}};
    prove();
    if (outbound())
        return offer();
    publish();
}
QString Crew::reopened(int id) const {
    return store.setting("reopened:" + QString::number(id));
}
void Crew::reopen(int id, const QString &words) {
    trouble.clear();
    clash.clear();
    auto *w = find(id);
    const auto stay = [&](const QString &why) {
        trouble = why;
        publish();
    };
    if (!w || w->project != project || w->ending != Ending::proposed || w->maker.isEmpty() ||
        words.trimmed().isEmpty())
        return publish();
    if (courier && !trip.watching)
        return stay("The app is busy with GitHub. Try again in a moment.");
    courier.reset();
    weigh();
    const auto found =
        std::ranges::find_if(pulls, [&](const Pull &one) { return one.jobs.contains(id); });
    if (!parcel || found == pulls.end() || found->local)
        return stay("The app can't find this pull request any more.");
    if (found->jobs.size() > 1)
        return stay("This pull request holds " + QString::number(found->jobs.size()) +
                    " jobs, so the app can't change just one. Merge it or close it on GitHub, then add "
                    "the change as new work.");
    const int turn = store.setting("turn").toInt() + 1;
    store.setting("turn", QString::number(turn));
    Space made;
    const auto refusal =
        spaces.renew(home(project), "job-" + QString::number(id) + "-again-" + QString::number(turn),
                     found->head, parcel->base, made, clash);
    if (refusal != Refusal::none) {
        clash.clear();
        return stay(
            refusal == Refusal::conflict
                ? "Your main branch and this work changed the same lines, so it can't be changed "
                  "here. Close it on GitHub, then ask for the work again."
            : refusal == Refusal::moved
                ? QString("This Mac doesn't have GitHub's latest version. Run git pull in the "
                          "project first.")
            : refusal == Refusal::unsaved
                ? QString("The project has unsaved changes. Commit or undo them first.")
                : QString("Git could not finish that. Nothing was deleted."));
    }
    const auto before = *w;
    const auto advice = found->advice;
    const auto link = found->link;
    w->space = made.id;
    w->ending = Ending::finished;
    store.setting("reopened:" + QString::number(id), link);
    readvise(project, link, "You asked for a change, so this is waiting for the builder.");
    weigh();
    redo(id, words);
    w = find(id);
    if (w && w->phase == Phase::running)
        return;
    if (w) {
        *w = before;
        store.save(*w);
    }
    store.setting("reopened:" + QString::number(id), "");
    readvise(project, link, advice);
    weigh();
    spaces.release(made);
    publish();
}
bool Crew::outbound() {
    const auto link = merged.value("renews").toString();
    if (merged.value("proven").toBool())
        return delivering() || !link.isEmpty();
    if (link.isEmpty() || merged.value("waiting").toBool() || asks.contains(together))
        return false;
    const auto tried = merged.value("tried").toMap();
    const auto note = tried.value("result").toInt() == int(Result::fail)
                          ? tried.value("note").toString()
                          : merged.value("tests").toMap().value("note").toString();
    readvise(project, link,
             ("It doesn't work with your latest main branch. " + note).trimmed() +
                 " Close it on GitHub, then ask for the work again.");
    forget();
    return false;
}
}
