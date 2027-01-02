#include "crew.hpp"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <ranges>
namespace live {
namespace {
constexpr int enough = 5;
const QString everywhere = "merging stopped";
}
bool Crew::earned() const {
    const auto all =
        QJsonDocument::fromJson(store.setting("outcomes:" + project).toUtf8()).array().toVariantList();
    int row = 0;
    for (const auto &value : all | std::views::reverse) {
        const auto one = value.toMap();
        if (one["how"].toString() != "merged")
            break;
        row += one["by"].toString() != "app";
    }
    return row >= enough;
}
bool Crew::held() const {
    return store.setting(everywhere) == "yes";
}
bool Crew::trusted() const {
    return store.setting("trust:" + project) == "yes" || (reach(project) == Reach::full && earned());
}
void Crew::trust(bool on) {
    if (practising(project) || (on && (!earned() || !delivering())))
        return publish();
    if (!on && reach(project) == Reach::full)
        doubt(project);
    store.setting("trust:" + project, on ? "yes" : "no");
    publish();
}
void Crew::hold(bool on) {
    store.setting(everywhere, on ? "yes" : "");
    if (on && courier && trip.merging && trip.alone && !courier->asked())
        courier.reset();
    publish();
}
void Crew::doubt(const QString &where) {
    store.setting("trust:" + where, "");
    if (reach(where) == Reach::full)
        store.setting("reach:" + where, QString::number(int(Reach::hands)));
}
void Crew::tell(const QString &where, const QList<int> &jobs) {
    auto all = QJsonDocument::fromJson(store.setting("unseen:" + where).toUtf8()).array();
    for (const int id : jobs)
        all.append(id);
    store.setting("unseen:" + where, QJsonDocument(all).toJson(QJsonDocument::Compact));
}
void Crew::greet() {
    store.setting("unseen:" + project, "");
    publish();
}
QString Crew::told() const {
    const auto kept = landings(project);
    QStringList names;
    for (const auto &id : QJsonDocument::fromJson(store.setting("unseen:" + project).toUtf8()).array()) {
        const auto w = std::ranges::find(works, id.toInt(), &office::Work::id);
        if (w != works.end() &&
            std::ranges::any_of(kept, [&](const Landing &one) { return one.jobs.contains(w->id); }))
            names.prepend("\"" + w->title + "\"");
    }
    if (names.isEmpty())
        return {};
    const auto rest = names.size() - 3;
    if (rest > 0)
        names = names.mid(0, 3) << QString::number(rest) + " more";
    const auto last = names.takeLast();
    return "The app merged " + (names.isEmpty() ? last : names.join(", ") + " and " + last) + ".";
}
QVariantMap Crew::tally() const {
    int called = 0;
    int missed = 0;
    for (const auto &value :
         QJsonDocument::fromJson(store.setting("outcomes:" + project).toUtf8()).array()) {
        const auto one = value.toObject();
        if (!one["safe"].toBool())
            continue;
        ++called;
        missed += one["how"].toString() != "merged" && one["how"].toString() != "sent back";
    }
    return {{"called", called}, {"missed", missed}};
}
void Crew::ailing(const QString &where) {
    if (store.setting("trust:" + where) != "yes" && reach(where) != Reach::full)
        return;
    doubt(where);
    if (where == project)
        lately = "Your project's own tests already fail without this work, so the app stopped merging "
                 "by itself.";
}
bool Crew::alone(const QString &link) {
    if (link.isEmpty() || trip.where != project || !delivering() || held())
        return false;
    const auto found = std::ranges::find(pulls, link, &Pull::link);
    if (found == pulls.end() || !(trusted() || wished(project, found->jobs)) || found->local ||
        !found->willing || !safe(found->advice) ||
        QDateTime::currentMSecsSinceEpoch() - found->since < post.calm)
        return false;
    if (const auto sign = signs.find(link);
        sign != signs.end() && (sign->second.pending || !sign->second.failing.isEmpty()))
        return false;
    merge(link);
    if (!courier || !trip.merging)
        return false;
    trip.alone = true;
    return true;
}
}
