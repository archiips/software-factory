#include "chief.hpp"
#include "dispatch.hpp"
#include "review.hpp"
#include "secrets.hpp"
#include <QJsonArray>
#include <QRegularExpression>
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
        if (name.isEmpty() || name.contains('\n') ||
            (name.startsWith(".git", Qt::CaseInsensitive) && name != ".gitignore") ||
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
    d.goal = hush(map["goal"].toString()).trimmed().left(1000);
    d.owner = plain(map["owner"].toString(), 40);
    d.paths = words(map["paths"], 20, 200);
    d.expects = words(map["expects"], wishes, 200);
    d.bug = map["bug"].toBool();
    d.model = plain(map["model"].toString(), 60);
    d.effort = plain(map["effort"].toString(), 20);
    d.why = plain(map["why"].toString(), 200);
    d.maker = plain(map["maker"].toString(), 20);
    bool ok = false;
    d.paths = tidyPaths(d.paths, ok);
    return d;
}
QVariantMap showDraft(const Draft &d) {
    return {{"title", d.title},     {"goal", d.goal},  {"owner", d.owner}, {"paths", d.paths},
            {"expects", d.expects}, {"bug", d.bug},    {"model", d.model}, {"effort", d.effort},
            {"why", d.why},         {"maker", d.maker}};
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
QString slug(const QString &text) {
    static const QStringList dull{"a",   "an",   "the",    "write", "list",  "draft", "make",
                                  "add", "up",   "of",     "for",   "to",    "our",   "my",
                                  "out", "work", "create", "new",   "please"};
    QStringList kept;
    static const QRegularExpression gap("[^a-z0-9]+");
    for (const auto &word : text.toLower().split(gap, Qt::SkipEmptyParts))
        if (!dull.contains(word) && kept.size() < 3)
            kept.append(word);
    return kept.isEmpty() ? "notes" : kept.join('-');
}
Draft sketch(const QString &goal, const QStringList &limits, const QString &owner) {
    static const QRegularExpression named(
        "(?<![\\w/.])[\\w-][\\w./-]*\\.[A-Za-z][A-Za-z0-9]{0,7}(?![\\w/])");
    static const QRegularExpression stop("[\\n.!?](?:\\s|$)");
    Draft d;
    d.goal = goal;
    d.owner = owner;
    const auto first = plain(goal.section(stop, 0, 0), 60);
    d.title = first.left(1).toUpper() + first.mid(1);
    for (auto found = named.globalMatch(goal); found.hasNext() && d.paths.size() < 20;)
        if (const auto file = found.next().captured(); !d.paths.contains(file))
            d.paths.append(file);
    if (d.paths.isEmpty()) {
        const auto room = limits.value(0);
        d.paths = {room.contains('.') ? room : (room.isEmpty() ? "" : room + "/") + slug(goal) + ".md"};
    }
    return d;
}
QJsonObject planTask(const QString &goal, const QStringList &limits, const QStringList &people,
                     const std::vector<Model> &models, const QStringList &fixes, const QString &said,
                     const QStringList &decided) {
    QJsonArray choices;
    const bool mixed =
        std::ranges::any_of(models, [&](const Model &m) { return m.maker != models.front().maker; });
    for (const auto &m : models) {
        QJsonObject one{
            {"id", m.id}, {"about", m.about}, {"efforts", QJsonArray::fromStringList(m.efforts)}};
        if (mixed)
            one["provider"] = m.maker;
        choices.append(one);
    }
    return {{"ask", "plan"},
            {"models", choices},
            {"goal", goal},
            {"limits", QJsonArray::fromStringList(limits)},
            {"fixes", QJsonArray::fromStringList(fixes)},
            {"said", said},
            {"decided", QJsonArray::fromStringList(decided)},
            {"people", QJsonArray::fromStringList(people)}};
}
std::vector<Model> readModels(const std::vector<QJsonObject> &heard) {
    std::vector<Model> models;
    for (const auto &frame : heard)
        if (frame["type"].toString() == "model" && models.size() < 12)
            models.push_back({plain(frame["id"].toString(), 60), plain(frame["name"].toString(), 40),
                              plain(frame["about"].toString(), 120),
                              words(frame["efforts"].toVariant(), 6, 20)});
    return models;
}
void fit(Draft &d, const std::vector<Model> &models) {
    const auto known = std::ranges::find(models, d.model, &Model::id);
    if (known == models.end())
        d.model.clear();
    if (known == models.end() || !known->efforts.contains(d.effort))
        d.effort.clear();
    if (known != models.end() && !known->maker.isEmpty())
        d.maker = known->maker;
}
std::vector<Choice> readChoices(const QJsonArray &values) {
    std::vector<Choice> all;
    for (const auto &value : values) {
        Choice one{plain(value[u"ask"].toString(), 160), words(value[u"options"].toVariant(), 4, 48),
                   plain(value[u"took"].toString(), 48)};
        one.options.removeDuplicates();
        if (!one.ask.isEmpty() && one.options.size() > 1 && one.options.contains(one.took) &&
            std::ranges::find(all, one.ask, &Choice::ask) == all.end() && all.size() < 2)
            all.push_back(one);
    }
    return all;
}
QJsonArray showChoices(const std::vector<Choice> &all) {
    QJsonArray shown;
    for (const auto &one : all)
        shown.append(QJsonObject{
            {"ask", one.ask}, {"options", QJsonArray::fromStringList(one.options)}, {"took", one.took}});
    return shown;
}
std::optional<Plan> readPlan(const std::vector<QJsonObject> &heard, const QStringList &people) {
    const auto told = [](const QJsonObject &frame) { return frame["type"].toString() == "plan"; };
    if (std::ranges::count_if(heard, told) != 1)
        return {};
    const auto frame = *std::ranges::find_if(heard, told);
    Plan plan;
    plan.outcome = plain(frame["outcome"].toString(), 240);
    plan.bounds = plain(frame["bounds"].toString(), 240);
    plan.asks = readChoices(frame["questions"].toArray());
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
