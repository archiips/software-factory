#include "crew.hpp"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <algorithm>
namespace live {
using namespace office;
namespace {
constexpr size_t most = 30;
QString refused(Refusal why) {
    switch (why) {
    case Refusal::unsaved:
        return "The project has unsaved changes. Commit or undo them first.";
    case Refusal::moved:
        return "This Mac doesn't have that merge yet. Run git pull in the project first.";
    case Refusal::conflict:
        return "Later work changed the same lines, so the app can't undo this by itself. Add a job that "
               "says what to take out.";
    default:
        return "Git couldn't undo that. Nothing was changed.";
    }
}
bool shares(const QStringList &one, const QStringList &other) {
    return std::ranges::any_of(
        one, [&](const QString &file) { return !file.startsWith(".factory/") && other.contains(file); });
}
}
std::vector<Crew::Landing> Crew::landings(const QString &where) const {
    std::vector<Landing> all;
    for (const auto &value :
         QJsonDocument::fromJson(store.setting("landed:" + where).toUtf8()).array()) {
        Landing one{value[u"link"].toString(),
                    value[u"commit"].toString(),
                    {},
                    value[u"files"].toVariant().toStringList(),
                    value[u"by"].toInt(),
                    value[u"asked"].toBool(),
                    value[u"when"].toInteger(),
                    value[u"alone"].toBool()};
        for (const auto &id : value[u"jobs"].toArray())
            one.jobs.append(id.toInt());
        all.push_back(std::move(one));
    }
    return all;
}
void Crew::land(const QString &where, std::vector<Landing> all) {
    if (all.size() > most)
        all.erase(all.begin(), all.end() - static_cast<std::ptrdiff_t>(most));
    QJsonArray saved;
    for (const auto &one : all) {
        QJsonArray jobs;
        for (const int id : one.jobs)
            jobs.append(id);
        saved.append(QJsonObject{{"link", one.link},
                                 {"commit", one.commit},
                                 {"jobs", jobs},
                                 {"files", QJsonArray::fromStringList(one.files)},
                                 {"by", one.by},
                                 {"asked", one.asked},
                                 {"when", one.when},
                                 {"alone", one.alone}});
    }
    store.setting("landed:" + where, QJsonDocument(saved).toJson(QJsonDocument::Compact));
}
void Crew::arrived(const QString &where, const Pull &pull, const QString &commit) {
    auto all = landings(where);
    const auto undone = std::ranges::find_if(
        all, [&](const Landing &one) { return one.by && pull.jobs.contains(one.by); });
    if (undone != all.end()) {
        for (const int id : undone->jobs)
            store.note(id, "You", "undid it");
        const auto kept = "outcomes:" + where;
        auto outcomes = QJsonDocument::fromJson(store.setting(kept).toUtf8()).array();
        for (auto value : outcomes)
            if (auto one = value.toObject(); one["link"].toString() == undone->link) {
                one["how"] = "undone";
                value = one;
            }
        store.setting(kept, QJsonDocument(outcomes).toJson(QJsonDocument::Compact));
        all.erase(undone);
        doubt(where);
    } else if (const auto files = spaces.brought(home(where), commit, pull.head); !files.isEmpty())
        all.push_back({pull.link, commit, pull.jobs, files, 0, false,
                       QDateTime::currentMSecsSinceEpoch(), trip.alone});
    land(where, all);
}
bool Crew::undoing(const Landing &one) const {
    const auto found = std::ranges::find(works, one.by, &Work::id);
    return one.by && found != works.end() && found->ending != Ending::dropped;
}
bool Crew::restores(const QList<int> &jobs, const QString &head) const {
    const auto all = landings(project);
    const auto found = std::ranges::find_if(
        all, [&](const Landing &one) { return one.by && jobs == QList<int>{one.by}; });
    return found != all.end() && spaces.restored(home(project), found->commit, head);
}
QVariantList Crew::undoable() const {
    const auto called = [&](int id) {
        const auto found = std::ranges::find(works, id, &Work::id);
        return found == works.end() ? QString() : "\"" + found->title + "\"";
    };
    const auto all = landings(project);
    QVariantList shown;
    for (auto one = all.begin(); one != all.end(); ++one) {
        if (undoing(*one))
            continue;
        QStringList later;
        for (auto next = one + 1; next != all.end(); ++next)
            if (shares(one->files, next->files))
                for (const int id : next->jobs)
                    if (const auto name = called(id); !name.isEmpty())
                        later.append(name);
        for (const int id : one->jobs) {
            QStringList with;
            for (const int other : one->jobs)
                if (const auto name = called(other); other != id && !name.isEmpty())
                    with.append(name);
            QStringList said;
            if (!with.isEmpty())
                said.append("Undoing this also undoes " + with.join(", ") + ".");
            if (!later.isEmpty())
                said.append("Undoing it could affect " + later.join(", ") +
                            ", which changed the same files later.");
            shown.append(QVariantMap{{"job", id}, {"note", said.join(" ")}});
        }
    }
    return shown;
}
bool Crew::wished(const QString &where, const QList<int> &jobs) const {
    const auto all = landings(where);
    return !jobs.isEmpty() && std::ranges::all_of(jobs, [&](int id) {
        return std::ranges::any_of(all, [&](const Landing &one) { return one.asked && one.by == id; });
    });
}
void Crew::undo(int id) {
    revert(id, true);
}
void Crew::revert(int id, bool asked) {
    trouble.clear();
    auto all = landings(project);
    const auto found = std::ranges::find_if(
        all, [&](const Landing &one) { return one.jobs.contains(id) && !undoing(one); });
    const auto site = std::ranges::find(sites, project, &office::Project::id);
    if (practising(project) || found == all.end() || site == sites.end())
        return publish();
    const auto fail = [&](const QString &why) {
        trouble = why;
        publish();
    };
    const int revision = shelf(project).revision(project);
    if (!revision || site->readOnly)
        return fail("Turn on this project's rules first.");
    if (lead(project).isEmpty())
        return fail("Choose who works here first.");
    if (const auto why = spaces.reversible(home(project), found->commit); why != Refusal::none)
        return fail(refused(why));
    const auto *first = find(found->jobs.front());
    const auto name = first ? first->title : QString("the last change");
    const auto more =
        found->jobs.size() > 1 ? " and " + QString::number(found->jobs.size() - 1) + " more" : QString();
    if (!enlist({{"Undo " + name + more,
                  "Take out what \"" + name + "\"" + more + " added. Keep everything merged after it.",
                  people().front(),
                  found->files,
                  {}}},
                false))
        return publish();
    auto &w = works.back();
    assign(w);
    w.revision = revision;
    w.phase = Phase::ended;
    w.space = "job-" + QString::number(w.id);
    Space made;
    auto why = spaces.prepare(home(project), w.space, made);
    if (why == Refusal::none)
        why = spaces.reverse(made, found->commit);
    else
        w.space.clear();
    w.ending = why == Refusal::none ? Ending::finished : Ending::dropped;
    store.save(w);
    if (why != Refusal::none)
        return fail(refused(why));
    store.note(w.id, "The app", "took the change out in a copy");
    found->by = w.id;
    found->asked = asked;
    land(project, all);
    flows.insert(project);
    examine(w);
    publish();
}
}
