#include "crew.hpp"
#include <QRegularExpression>
#include <algorithm>
namespace live {
using namespace office;
namespace {
bool joined(const QString &id) {
    return id.startsWith("together-");
}
QString few(const QStringList &names) {
    return names.mid(0, 2).join(", ") +
           (names.size() > 2 ? " and " + QString::number(names.size() - 2) + " more" : QString());
}
QString about(const Copy &copy) {
    if (copy.stuck)
        return "This copy was moved or changed outside the app, so the app leaves it alone.";
    QStringList parts;
    if (!copy.kept)
        parts.append(copy.files.isEmpty() ? "Has saved work that isn't in your project."
                                          : "Not in your project: " + few(copy.files) + ".");
    if (!copy.unsaved.isEmpty())
        parts.append("Never saved: " + few(copy.unsaved) + ".");
    if (!copy.extras.isEmpty())
        parts.append("Extra files: " + few(copy.extras) + ".");
    return parts.join(" ");
}
}
bool Crew::past(const Work &w) const {
    return w.project == project && !w.space.isEmpty() && w.phase == Phase::ended &&
           (w.ending == Ending::accepted || w.ending == Ending::dropped) && !examining(w.id) &&
           !(courier && trip.jobs.contains(w.id));
}
void Crew::rummage() {
    attic.clear();
    QStringList live;
    for (const auto &w : works)
        if (w.project == project && past(w))
            live.append(w.space);
    QStringList heads;
    for (const auto &pull : pulls)
        heads.append(pull.head);
    const int turn = store.setting("turn").toInt();
    const auto wanted = [&](const QString &id) {
        static const QRegularExpression made("\\Atogether-(\\d+)\\z");
        if (const auto found = made.match(id); found.hasMatch())
            return found.captured(1).toInt() <= turn && id != merged.value("space").toString() &&
                   id != after.space.id && !(courier && trip.space == id);
        return live.contains(id);
    };
    auto found = spaces.copies(home(project), wanted);
    if (!found) {
        trouble = "Git couldn't list the old copies. Try again.";
        return;
    }
    attic = std::move(*found);
    std::erase_if(attic, [&](const Copy &c) { return joined(c.id) && heads.contains(c.tip); });
    std::ranges::stable_partition(attic, [](const Copy &c) { return joined(c.id); });
    for (auto &w : works)
        if (past(w) && std::ranges::find(attic, w.space, &Copy::id) == attic.end() &&
            !spaces.find(w.space)) {
            w.space.clear();
            store.save(w);
        }
}
bool Crew::toss(const Copy &copy) {
    if (spaces.purge(home(project), copy) != Refusal::none)
        return false;
    for (auto &w : works)
        if (w.space == copy.id && past(w)) {
            w.space.clear();
            store.save(w);
            store.note(w.id, "You", "removed copy: " + copy.tip.left(8));
        }
    return true;
}
void Crew::browse() {
    browsing = true;
    trouble.clear();
    rummage();
    publish();
}
void Crew::clear() {
    trouble.clear();
    rummage();
    int missed = 0;
    for (const auto &copy : std::vector<Copy>(attic))
        if (copy.safe())
            missed += !toss(copy);
    rummage();
    if (missed && trouble.isEmpty())
        trouble = "Some copies couldn't be removed. They may be open in another app.";
    publish();
}
void Crew::discard(const QString &id, const QString &seal) {
    trouble.clear();
    rummage();
    for (const auto &copy : std::vector<Copy>(attic))
        if (joined(copy.id) && copy.safe())
            toss(copy);
    const auto copy = std::ranges::find(attic, id, &Copy::id);
    if (copy == attic.end() || copy->seal != seal)
        trouble = "That copy changed since you looked, so nothing was removed.";
    else if (!toss(*copy))
        trouble = "That copy couldn't be removed. It may be open in another app.";
    rummage();
    publish();
}
QVariantMap Crew::shelves() const {
    const auto old = std::ranges::count_if(works, [&](const Work &w) { return past(w); });
    if (!browsing)
        return {{"old", int(old)}};
    QVariantList asks;
    int safe = 0;
    qint64 freed = 0;
    qint64 total = 0;
    for (const auto &copy : attic) {
        total += copy.bytes;
        if (copy.safe()) {
            ++safe;
            freed += copy.bytes;
            continue;
        }
        const auto w = std::ranges::find_if(
            works, [&](const Work &one) { return one.project == project && one.space == copy.id; });
        asks.append(QVariantMap{{"id", copy.id},
                                {"title", w == works.end() ? "Work that was put together" : w->title},
                                {"about", about(copy)},
                                {"bytes", copy.bytes},
                                {"folder", copy.folder ? copy.tree : QString()},
                                {"stuck", copy.stuck},
                                {"seal", copy.seal}});
    }
    return {{"old", int(old)}, {"looked", true}, {"safe", safe},
            {"freed", freed},  {"total", total}, {"asks", asks}};
}
}
