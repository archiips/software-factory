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
