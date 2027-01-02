#include "crew.hpp"
#include "verdicts.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <algorithm>
namespace live {
using office::Ending;
using office::Phase;
using policy::Result;
bool Crew::thinking() const {
    return chief.errand || chief.waiting;
}
void Crew::talk(bool planning) {
    chief.planning = planning;
    chief.maker = hired();
    chief.waiting = settling(chief.maker);
    hitch.clear();
    if (chief.waiting)
        return learn();
    if (hitch = obstacle(chief.maker); !hitch.isEmpty())
        return;
    if (planning && known(chief.maker) && !models.contains(chief.maker)) {
        hitch = called(chief.maker) + " isn't answering. Check that it's installed and signed in.";
        return;
    }
    auto task = planning && plan ? planTask(plan->goal, plan->limits, people(), menu(project),
                                            corrections(), plan->outcome, decided(project))
                                 : updateTask(chief.facts);
    if (planning)
        equip(task, project, slot("clips"));
    chief.turn = ++turns;
    chief.errand = std::make_unique<Errand>(
        runtime(chief.maker), task, planning && !chief.maker.isEmpty() ? home(project) : QString());
    connect(chief.errand.get(), &Errand::finished, this,
            [this, turn = chief.turn](bool ok) { heard(turn, ok); });
}
std::optional<QStringList> Crew::begin(const QString &wish, const QStringList &limits) {
    QStringList wanted;
    for (const auto &path : limits)
        if (!path.trimmed().isEmpty())
            wanted.append(path);
    bool ok = false;
    const auto clean = tidyPaths(wanted, ok);
    hitch = wish.isEmpty() ? "Say what you want done first."
            : digesting()  ? "Still reading your files. Try again in a moment."
            : ok           ? ""
                           : "Use file or folder names inside the project, like notes.";
    chief.planning = true;
    if (hitch.isEmpty())
        return clean;
    return {};
}
void Crew::propose(const QString &goal, const QStringList &limits) {
    chief.errand.reset();
    chief.waiting = false;
    chief.fix.clear();
    const auto wish = goal.trimmed().left(1000);
    if (const auto clean = begin(wish, limits)) {
        plan = Plan{wish, *clean, {}, {}, {}, 0, false};
        spent.erase(hired());
        talk(true);
        keepPlan();
    }
    publish();
}
void Crew::sketch(const QString &goal, const QStringList &limits) {
    chief.errand.reset();
    chief.waiting = false;
    chief.fix.clear();
    const auto wish = goal.trimmed().left(1000);
    if (const auto clean = begin(wish, limits)) {
        plan = Plan{wish, *clean, {}, {}, {live::sketch(wish, *clean, people().front())}, 0, true};
        ++plans;
        keepPlan();
    }
    publish();
}
QStringList Crew::corrections() const {
    auto all = plan ? plan->fixes : QStringList{};
    if (!chief.fix.isEmpty())
        all.append(chief.fix);
    return all.mid(qMax(0, int(all.size()) - 6));
}
void Crew::correct(const QString &meant) {
    const auto said = plain(meant, 400);
    if (!plan || plan->own || plan->jobs.empty() || said.isEmpty() || thinking())
        return;
    chief.fix = said;
    spent.erase(hired());
    talk(true);
    publish();
}
void Crew::heard(int turn, bool ok) {
    if (!chief.errand || chief.turn != turn)
        return;
    auto *errand = chief.errand.release();
    errand->deleteLater();
    if (!ok && ranOut(chief.maker, errand->kind(), errand->trouble()) && usable(hired())) {
        talk(chief.planning);
        return publish();
    }
    if (!chief.planning) {
        if (ok)
            update = readUpdate(errand->answers(), chief.facts);
        else if (hitch = errand->trouble(); hitch.isEmpty())
            hitch = "Chief stopped before answering. Try again.";
        return publish();
    }
    auto made = ok ? readPlan(errand->answers(), people()) : std::nullopt;
    if (made && plan) {
        for (auto &draft : made->jobs)
            live::fit(draft, menu(project));
        made->goal = plan->goal;
        made->limits = plan->limits;
        made->fixes = corrections();
        if (!plan->changes.isEmpty())
            made->asks.clear();
        const auto known = decisions(project);
        std::erase_if(made->asks, [&](const Choice &one) {
            return std::ranges::find(known, one.ask, &Decision::ask) != known.end();
        });
        chief.fix.clear();
        plan = made;
        ++plans;
        if (reach(project) >= Reach::hands) {
            keepPlan();
            embark();
        }
    } else if (hitch = errand->trouble(); hitch.isEmpty())
        hitch = "Chief couldn't turn that into jobs. Try saying it another way.";
    keepPlan();
    publish();
}
void Crew::keepPlan() {
    if (!plan) {
        store.setting(slot("plan"), "");
        return;
    }
    QJsonArray jobs;
    for (const auto &draft : plan->jobs)
        jobs.append(QJsonObject::fromVariantMap(showDraft(draft)));
    const QJsonObject saved{{"goal", plan->goal},
                            {"limits", QJsonArray::fromStringList(plan->limits)},
                            {"outcome", plan->outcome},
                            {"bounds", plan->bounds},
                            {"left", plan->left},
                            {"jobs", jobs},
                            {"own", plan->own},
                            {"fixes", QJsonArray::fromStringList(plan->fixes)},
                            {"asks", showChoices(plan->asks)},
                            {"changes", QJsonArray::fromStringList(plan->changes)}};
    store.setting(slot("plan"), QJsonDocument(saved).toJson(QJsonDocument::Compact));
}
void Crew::recall() {
    const auto saved = QJsonDocument::fromJson(store.setting(slot("plan")).toUtf8()).object();
    if (saved.isEmpty())
        return;
    plan = Plan{saved["goal"].toString(),
                saved["limits"].toVariant().toStringList(),
                saved["outcome"].toString(),
                saved["bounds"].toString(),
                {},
                saved["left"].toInt(),
                saved["own"].toBool(),
                saved["fixes"].toVariant().toStringList(),
                readChoices(saved["asks"].toArray()),
                saved["changes"].toVariant().toStringList()};
    for (const auto &job : saved["jobs"].toArray())
        plan->jobs.push_back(readDraft(job.toObject().toVariantMap()));
    ++plans;
}
bool Crew::amend(const QVariantList &jobs, const QStringList &limits) {
    if (!plan || thinking() || jobs.isEmpty() || jobs.size() > 8)
        return false;
    plan->jobs.clear();
    for (const auto &job : jobs)
        plan->jobs.push_back(readDraft(job.toMap()));
    plan->limits.clear();
    for (const auto &path : limits)
        if (!path.trimmed().isEmpty())
            plan->limits.append(path.trimmed());
    bool ok = false;
    plan->limits = tidyPaths(plan->limits, ok);
    hitch = ok ? QString() : "Use file or folder names inside the project, like notes.";
    chief.fix.clear();
    keepPlan();
    publish();
    return ok;
}
void Crew::approve(const QVariantList &jobs, const QStringList &limits, bool go) {
    if (!amend(jobs, limits) || std::ranges::any_of(plan->jobs, [&](const Draft &d) {
            return !flaw(d, people(), plan->limits).isEmpty();
        }))
        return;
    trouble.clear();
    enlist(plan->jobs, true);
    plan.reset();
    if (go)
        flows.insert(project);
    pump();
}
void Crew::dismiss() {
    if (chief.planning) {
        const bool again = thinking() && !chief.fix.isEmpty();
        chief.fix.clear();
        chief.errand.reset();
        chief.waiting = false;
        if (again) {
            hitch.clear();
            return publish();
        }
    }
    plan.reset();
    hitch.clear();
    keepPlan();
    publish();
}
std::vector<Fact> Crew::facts() const {
    std::vector<Fact> all;
    for (const auto &w : works) {
        if (w.project != project || w.ending == Ending::accepted || w.ending == Ending::dropped ||
            w.ending == Ending::proposed)
            continue;
        Fact fact{w.id, w.title, w.owner, standing(w), {}};
        if (w.revision && w.phase == Phase::ended)
            for (const auto id : policy::checked(book(w).profile, scope(w)))
                for (int part = 0; part < parts(w, id).size(); ++part)
                    if (const auto result = outcome(w, id, part);
                        result == Result::fail || result == Result::unsure)
                        fact.proof.push_back(latest(w, id, part)->id);
        all.push_back(std::move(fact));
    }
    return all;
}
void Crew::ask() {
    if (thinking())
        return;
    chief.facts = facts();
    update.reset();
    if (chief.facts.empty())
        return publish();
    talk(false);
    publish();
}
QVariantMap Crew::proposal() const {
    if (!plan)
        return {{"trouble", chief.planning ? hitch : QString()}, {"thinking", false}};
    QVariantList jobs;
    for (size_t i = 0; i < plan->jobs.size(); ++i) {
        auto job = showDraft(plan->jobs[i]);
        job["flaw"] = flaw(plan->jobs[i], people(), plan->limits);
        QString behind;
        const auto shape = [](const Draft &d) {
            office::Job made{0, "plan", d.owner.toStdString(), {}};
            for (const auto &path : d.paths)
                made.paths.push_back(path.toStdString());
            return made;
        };
        for (size_t j = 0; j < i && behind.isEmpty(); ++j)
            if (!plan->jobs[i].paths.isEmpty() && !plan->jobs[j].paths.isEmpty() &&
                office::overlaps(shape(plan->jobs[i]), shape(plan->jobs[j])))
                behind = plan->jobs[j].title;
        job["behind"] = behind;
        jobs.append(job);
    }
    QVariantList rules;
    if (const int revision = shelf(project).revision(project))
        for (const auto id : policy::checked(book(project, revision).profile, policy::Scope::code))
            rules.append(int(id));
    return {{"number", plans},
            {"goal", plan->goal},
            {"limits", plan->limits},
            {"outcome", plan->outcome},
            {"bounds", plan->bounds},
            {"left", plan->left},
            {"own", plan->own},
            {"jobs", jobs},
            {"asks", showChoices(plan->asks).toVariantList()},
            {"changed", !plan->changes.isEmpty()},
            {"rules", rules},
            {"thinking", thinking() && chief.planning},
            {"trouble", chief.fix.isEmpty() ? hitch : QString()},
            {"slip", chief.fix.isEmpty() ? QString() : hitch}};
}
QVariantMap Crew::report() const {
    QVariantMap all{{"thinking", thinking() && !chief.planning},
                    {"trouble", chief.planning ? QString() : hitch}};
    if (!update)
        return all;
    const auto now = facts();
    QVariantList claims;
    int old = 0;
    for (const auto &claim : update->claims) {
        const auto fact = std::ranges::find(now, claim.job, &Fact::job);
        if (fact == now.end() || fact->standing != claim.standing ||
            (claim.proof && std::ranges::find(fact->proof, claim.proof) == fact->proof.end())) {
            ++old;
            continue;
        }
        QVariantMap line{{"text", claim.text}, {"job", claim.job}, {"title", fact->title}};
        if (claim.proof) {
            const auto &known = findings.at(claim.job);
            const auto f = std::ranges::find(known, claim.proof, &office::Finding::id);
            line["rule"] = int(f->rule);
            line["who"] = f->who;
        }
        claims.append(line);
    }
    all["claims"] = claims;
    all["old"] = old;
    all["dropped"] = update->dropped;
    return all;
}
}
