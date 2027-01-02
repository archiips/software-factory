#include "crew.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
namespace live {
using namespace office;
using policy::Result;
namespace {
enum class Rank { stuck, answer, merge, plan, finish };
bool stuck(const QString &standing) {
    static const QStringList all{"strayed", "broken", "ruleless", "lost", "failed", "held"};
    return all.contains(standing);
}
bool unanswered(const QString &standing) {
    static const QStringList all{"asking", "ticking", "permit", "unchecked"};
    return all.contains(standing);
}
}
QString Crew::counsel(const Pull &pull) const {
    const auto sign = signs.contains(pull.link) ? signs.at(pull.link) : Signal{};
    const auto news = !sign.failing.isEmpty() ? "A check on GitHub failed: " + sign.failing + "."
                      : sign.pending          ? QString("GitHub is still running its checks.")
                                              : QString();
    return news.isEmpty()      ? pull.advice
           : safe(pull.advice) ? news
                               : (pull.advice + " " + news).trimmed();
}
QString Crew::because(const Work &w, const QString &now) const {
    if (now == "held")
        return holdup(w);
    if (now != "broken")
        return {};
    if (const auto seen = current(w); seen && tripped(w))
        for (const auto &item : (*seen)["items"].toArray())
            if (item[u"result"].toInt() == int(Result::fail))
                return "This doesn't work: " + item[u"title"].toString();
    for (const auto id : policy::checked(book(w).profile, scope(w))) {
        const auto names = parts(w, id);
        for (int part = 0; part < names.size(); ++part)
            if (outcome(w, id, part) == Result::fail)
                return names[part].isEmpty() || id == policy::Id::tests
                           ? QString("The project's own tests fail.")
                           : "This isn't right yet: " + names[part];
    }
    return {};
}
int Crew::stage(const Work &w) const {
    if (w.phase != Phase::ended)
        return 0;
    if (w.ending == Ending::proposed)
        return 3;
    if (w.ending == Ending::accepted)
        return 4;
    return !reviews.contains(w.id) && (examining(w.id) || tripped(w)) ? 1 : 2;
}
QVariantMap Crew::inbox() const {
    std::vector<std::pair<Rank, QVariantMap>> needs;
    QVariantList moving;
    std::vector<std::pair<qint64, QVariantMap>> landed;
    for (const auto &site : sites) {
        const bool pretend = practising(site.id);
        if (pretend && site.id != project)
            continue;
        const auto saved = [&](const QString &name) {
            return QJsonDocument::fromJson(store.setting(pretend ? name : name + ":" + site.id).toUtf8())
                .object();
        };
        const auto need = [&](Rank rank, const QString &kind, const QString &title, QVariantMap more) {
            more.insert({{"kind", kind}, {"title", title}, {"project", site.id}, {"place", site.name}});
            needs.emplace_back(rank, std::move(more));
        };
        QStringList done;
        for (const auto &w : works) {
            if (w.project != site.id)
                continue;
            const auto now = standing(w);
            const QVariantMap about{{"job", w.id},
                                    {"owner", w.owner},
                                    {"standing", now},
                                    {"reason", because(w, now)},
                                    {"stage", stage(w)}};
            if (stuck(now) || unanswered(now)) {
                need(stuck(now) ? Rank::stuck : Rank::answer, "job", w.title, about);
            } else if (w.phase != Phase::ended || examining(w.id)) {
                auto row = about;
                row.insert({{"title", w.title}, {"project", site.id}, {"place", site.name}});
                moving.append(row);
            } else if (ready(w)) {
                done.append(w.title);
            }
        }
        const bool sending = courier && !trip.watching && trip.where == site.id;
        for (const auto &pull : recorded(site.id)) {
            if ((sending && trip.link == pull.link) ||
                std::ranges::any_of(pull.jobs, [&](int id) { return reopened(id) == pull.link; }))
                continue;
            QStringList titles;
            QString owner;
            for (const auto &w : works)
                if (pull.jobs.contains(w.id)) {
                    titles.append(w.title);
                    owner = w.owner;
                }
            const auto advice = counsel(pull);
            need(Rank::merge, "pull", titles.isEmpty() ? site.name : titles.join(", "),
                 {{"job", pull.jobs.value(0)},
                  {"owner", titles.size() == 1 ? owner : QString()},
                  {"link", pull.link},
                  {"advice", advice},
                  {"safe", !pull.local && safe(advice)},
                  {"stage", 3}});
        }
        for (const auto &one : landings(site.id))
            for (const int id : one.jobs)
                if (const auto w = std::ranges::find(works, id, &Work::id);
                    one.when && !undoing(one) && w != works.end())
                    landed.emplace_back(one.when, QVariantMap{{"job", id},
                                                              {"title", w->title},
                                                              {"project", site.id},
                                                              {"place", site.name},
                                                              {"when", one.when},
                                                              {"alone", one.alone}});
        if (const auto plan = saved("plan"); !plan.isEmpty())
            need(Rank::plan, "plan", plan["goal"].toString(),
                 {{"count", plan["jobs"].toArray().size()}, {"owner", "Chief"}});
        const auto combined = site.id == project ? merged : saved("combined").toVariantMap();
        const bool proving =
            combined.value("waiting").toBool() ||
            combined.value("tests").toMap().value("result").toInt() == int(Result::running);
        if (sending || done.isEmpty() || (combined.isEmpty() && site.id == project && delivering()) ||
            (!combined.isEmpty() && proving))
            continue;
        need(Rank::finish, combined.isEmpty() ? "ready" : "combined", done.join(", "),
             {{"count", done.size()}, {"stage", 2}});
    }
    std::ranges::stable_sort(needs, {}, [](const auto &one) { return one.first; });
    QVariantList sorted;
    for (const auto &[rank, one] : needs)
        sorted.append(one);
    std::ranges::stable_sort(landed, std::ranges::greater{}, [](const auto &one) { return one.first; });
    QVariantList merges;
    for (const auto &[when, one] : landed)
        if (merges.size() < 3)
            merges.append(one);
    return {{"needs", sorted}, {"moving", moving}, {"landed", merges}, {"free", !thinking()}};
}
}
