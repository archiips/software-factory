#include "chief.hpp"
#include "dispatch.hpp"
#include "review.hpp"
#include <QJsonArray>
#include <algorithm>
namespace live {
namespace {
constexpr size_t most = 8;
constexpr qsizetype wishes = 5;
QStringList words(const QVariant &value, qsizetype count, qsizetype length) {
    QStringList clean;
    for (const auto &entry : value.toStringList())
        if (const auto text = plain(entry, length); !text.isEmpty() && clean.size() < count)
            clean.append(text);
    return clean;
}
}
bool covered(const QString &file, const QStringList &paths) {
    return std::ranges::any_of(paths, [&](const QString &path) {
        const auto clean = office::tidyPath(path.toStdString());
        if (!clean)
            return false;
        const auto root = QString::fromStdString(*clean);
        return root.isEmpty() || file == root || file.startsWith(root + "/");
    });
}
QStringList tidyPaths(const QStringList &paths, bool &ok) {
    QStringList clean;
    for (const auto &path : paths) {
        const auto tidy = office::tidyPath(path.trimmed().toStdString());
        const auto name = tidy ? QString::fromStdString(*tidy) : QString();
        const auto parts = name.split('/');
        if (name.isEmpty() || name.contains('\n') || name.startsWith(".git", Qt::CaseInsensitive) ||
            parts.contains(".git", Qt::CaseInsensitive)) {
            ok = false;
            return paths;
        }
        if (!clean.contains(name))
            clean.append(name);
    }
    ok = true;
    return clean;
}
Draft readDraft(const QVariantMap &map) {
    Draft d;
    d.title = plain(map["title"].toString(), 80);
    d.goal = map["goal"].toString().trimmed().left(1000);
    d.owner = plain(map["owner"].toString(), 40);
    d.paths = words(map["paths"], 20, 200);
    d.expects = words(map["expects"], wishes, 200);
    d.bug = map["bug"].toBool();
    bool ok = false;
    d.paths = tidyPaths(d.paths, ok);
    return d;
}
QVariantMap showDraft(const Draft &d) {
    return {{"title", d.title}, {"goal", d.goal},       {"owner", d.owner},
            {"paths", d.paths}, {"expects", d.expects}, {"bug", d.bug}};
}
QString flaw(const Draft &d, const QStringList &people, const QStringList &limits) {
    if (d.title.isEmpty())
        return "Give this job a name.";
    if (!people.contains(d.owner))
        return "Choose who does this job.";
    if (d.paths.isEmpty())
        return "Add at least one file it may change.";
    bool ok = false;
    const auto paths = tidyPaths(d.paths, ok);
    if (!ok)
        return "Use file names inside the project, like notes/plan.md.";
    for (const auto &path : paths)
        if (!limits.isEmpty() && !covered(path, limits))
            return path + " is outside the files you allowed.";
    return {};
}
QJsonObject planTask(const QString &goal, const QStringList &limits, const QStringList &people) {
    return {{"ask", "plan"},
            {"goal", goal},
            {"limits", QJsonArray::fromStringList(limits)},
            {"people", QJsonArray::fromStringList(people)}};
}
std::optional<Plan> readPlan(const std::vector<QJsonObject> &heard, const QStringList &people) {
    const auto told = [](const QJsonObject &frame) { return frame["type"].toString() == "plan"; };
    if (std::ranges::count_if(heard, told) != 1)
        return {};
    const auto frame = *std::ranges::find_if(heard, told);
    Plan plan;
    plan.outcome = plain(frame["outcome"].toString(), 240);
    plan.bounds = plain(frame["bounds"].toString(), 240);
    for (const auto &value : frame["jobs"].toArray()) {
        auto draft = readDraft(value.toObject().toVariantMap());
        if (draft.title.isEmpty() && draft.goal.isEmpty())
            continue;
        if (plan.jobs.size() == most) {
            ++plan.left;
            continue;
        }
        if (!people.contains(draft.owner))
            draft.owner.clear();
        plan.jobs.push_back(draft);
    }
    if (plan.jobs.empty())
        return {};
    return plan;
}
QJsonObject updateTask(const std::vector<Fact> &facts) {
    QJsonArray jobs;
    for (const auto &fact : facts) {
        QJsonArray proof;
        for (const int id : fact.proof)
            proof.append(id);
        jobs.append(QJsonObject{{"job", fact.job},
                                {"title", fact.title},
                                {"owner", fact.owner},
                                {"standing", fact.standing},
                                {"proof", proof}});
    }
    return {{"ask", "update"}, {"jobs", jobs}};
}
Update readUpdate(const std::vector<QJsonObject> &heard, const std::vector<Fact> &facts) {
    Update update;
    for (const auto &frame : heard) {
        if (frame["type"].toString() != "claim")
            continue;
        const Claim claim{plain(frame["text"].toString(), 200), frame["job"].toInt(),
                          frame["standing"].toString(), frame["proof"].toInt()};
        const auto fact = std::ranges::find(facts, claim.job, &Fact::job);
        const bool backed =
            fact != facts.end() && !claim.text.isEmpty() && claim.standing == fact->standing &&
            (!claim.proof || std::ranges::find(fact->proof, claim.proof) != fact->proof.end()) &&
            std::ranges::find(update.claims, claim.job, &Claim::job) == update.claims.end();
        if (backed)
            update.claims.push_back(claim);
        else
            ++update.dropped;
    }
    return update;
}
}
