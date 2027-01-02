#include "crew.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <algorithm>
namespace live {
namespace {
constexpr size_t most = 40;
}
std::vector<Decision> Crew::decisions(const QString &where) const {
    std::vector<Decision> all;
    for (const auto &value :
         QJsonDocument::fromJson(store.setting("decisions:" + where).toUtf8()).array())
        all.push_back({value[u"id"].toInt(), value[u"ask"].toString(), value[u"answer"].toString()});
    return all;
}
void Crew::keep(const QString &where, const std::vector<Decision> &all) {
    QJsonArray saved;
    for (const auto &one : all)
        saved.append(QJsonObject{{"id", one.id}, {"ask", one.ask}, {"answer", one.answer}});
    store.setting("decisions:" + where,
                  saved.isEmpty() ? "" : QJsonDocument(saved).toJson(QJsonDocument::Compact));
}
QStringList Crew::decided(const QString &where) const {
    QStringList all;
    for (const auto &one : decisions(where))
        all.append(one.ask + " " + one.answer);
    return all;
}
void Crew::decide(const QString &ask, const QString &answer) {
    const auto said = plain(answer, 120);
    if (!plan || thinking() || said.isEmpty())
        return;
    const auto found = std::ranges::find(plan->asks, ask, &Choice::ask);
    if (found == plan->asks.end())
        return;
    auto all = decisions(project);
    std::erase_if(all, [&](const Decision &one) { return one.ask == ask; });
    const int id = all.empty() ? 1 : std::ranges::max(all, {}, &Decision::id).id + 1;
    all.push_back({id, ask, said});
    if (all.size() > most)
        all.erase(all.begin());
    keep(project, all);
    if (said != found->took)
        plan->changes.append(ask + " " + said);
    plan->asks.erase(found);
    if (plan->asks.empty() && !plan->changes.isEmpty())
        return recast();
    keepPlan();
    embark();
    publish();
}
void Crew::recast() {
    if (!plan || plan->changes.isEmpty() || thinking())
        return;
    chief.fix = plain(plan->changes.join(" "), 400);
    spent.erase(hired());
    talk(true);
    keepPlan();
    publish();
}
void Crew::redecide(int id, const QString &answer) {
    const auto said = plain(answer, 120);
    auto all = decisions(project);
    const auto found = std::ranges::find(all, id, &Decision::id);
    if (found == all.end() || said == found->answer)
        return;
    if (said.isEmpty())
        all.erase(found);
    else
        found->answer = said;
    keep(project, all);
    publish();
}
QVariantList Crew::settled() const {
    QVariantList all;
    for (const auto &one : decisions(project))
        all.append(QVariantMap{{"id", one.id}, {"ask", one.ask}, {"answer", one.answer}});
    return all;
}
}
