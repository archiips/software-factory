#include "rules.hpp"
#include "store.hpp"
#include "verdicts.hpp"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUuid>
#include <algorithm>
namespace office {
namespace {
using policy::Check;
using policy::Id;
using policy::Mode;
using policy::Result;
QByteArray pack(const QJsonObject &bindings) {
    return bindings.isEmpty() ? QByteArray("") : QJsonDocument(bindings).toJson(QJsonDocument::Compact);
}
QJsonObject unpack(const QByteArray &bytes) {
    return QJsonDocument::fromJson(bytes).object();
}
Result outcome(const policy::Checks &available, Check check, int example) {
    if (!available.contains(check))
        return Result::unsupported;
    if (example == 1 && (check == Check::behavior || check == Check::manual))
        return Result::fail;
    if (example == 2 && check == Check::criteria)
        return Result::missing;
    if (example == 3 && check == Check::independent)
        return Result::missing;
    return Result::pass;
}
QVariantMap verdict(const policy::Profile &profile, const policy::Checks &available, int example) {
    policy::Evidence evidence;
    for (auto check : {Check::manual, Check::behavior, Check::dependency, Check::criteria,
                       Check::mutation, Check::proof, Check::independent})
        evidence[check] = outcome(available, check, example);
    const auto d = policy::preview(profile, policy::Scope::code, policy::Run::succeeded, evidence);
    return {{"verdict", int(d.verdict)}, {"warning", d.warning}};
}
}
const QString &Rules::home(const QString &project) const {
    return !practice.isEmpty() && project == practiceProject() ? practice : path;
}
std::vector<Project> Rules::projects() const {
    auto all = Store(path).projects();
    if (!practice.isEmpty())
        for (const auto &p : Store(practice).projects())
            if (p.id == practiceProject())
                all.push_back(p);
    return all;
}
Rules::Rules(QString database, QString jobs) : path(std::move(database)), practice(std::move(jobs)) {
    attempt([&] {
        Store db(path);
        enrollSamples(db);
        if (!practice.isEmpty()) {
            Store other(practice);
            enrollPractice(other);
        }
        current = db.projects().front().id;
        open();
    });
}
void Rules::attempt(const std::function<void()> &body) {
    trouble.clear();
    try {
        body();
    } catch (const std::exception &) {
        trouble = "The saved rules could not be opened.";
    }
    publish();
}
policy::Checks Rules::available(const QJsonObject &bindings) {
    policy::Checks checks{Check::criteria, Check::independent};
    if (!bindings["behavior"].toObject()["kind"].toString().isEmpty())
        checks.insert(Check::behavior);
    const auto steps = bindings["manual"].toArray();
    if (!steps.isEmpty() && std::ranges::all_of(steps, [](const QJsonValue &v) {
            const auto step = v.toObject();
            return !step["action"].toString().trimmed().isEmpty() &&
                   !step["expected"].toString().trimmed().isEmpty();
        }))
        checks.insert(Check::manual);
    return checks;
}
Rules::Edit Rules::saved(const QString &project) const {
    const auto past = Store(home(project)).revisions(project);
    if (past.empty())
        return guesses.contains(project) ? guesses.at(project) : Edit{};
    return {past.front().number, past.front().overrides.value_or(policy::Draft{}),
            unpack(past.front().bindings)};
}
void Rules::open() {
    const auto all = projects();
    const auto found = std::ranges::find(all, current, &Project::id);
    if (found == all.end())
        return;
    conflict = false;
    candidates = found->folder.startsWith("sample:") ? std::vector<Candidate>{} : scout(found->folder);
    guesses.erase(current);
    if (candidates.size() == 1) {
        const auto &only = candidates.front();
        guesses[current].bindings["behavior"] =
            QJsonObject{{"kind", only.kind}, {"target", only.target}, {"label", only.label}};
    }
    if (!edits.contains(current))
        edits[current] = saved(current);
}
void Rules::select(QString project) {
    attempt([&] {
        const auto all = projects();
        if (std::ranges::find(all, project, &Project::id) == all.end())
            return;
        current = project;
        open();
    });
}
void Rules::add(QUrl folder) {
    QString problem;
    attempt([&] {
        const auto root = QFileInfo(folder.toLocalFile()).canonicalFilePath();
        if (root.isEmpty() || !QFileInfo(root).isDir()) {
            problem = "That folder could not be opened.";
            return;
        }
        if (root == "/" || root == QDir::home().canonicalPath()) {
            problem = "Pick one project folder, not your whole home folder.";
            return;
        }
        Store db(path);
        const auto projects = db.projects();
        const auto known = std::ranges::find(projects, root, &Project::folder);
        if (known == projects.end()) {
            current = QUuid::createUuid().toString(QUuid::WithoutBraces);
            db.enroll({current, QFileInfo(root).fileName(), root, false});
        } else
            current = known->id;
        open();
    });
    if (!problem.isEmpty()) {
        trouble = problem;
        publish();
    }
}
void Rules::set(int rule, int mode) {
    if (!edits.contains(current) || rule < 0 || rule > int(Id::review) || mode < 0 ||
        mode > int(Mode::require))
        return;
    const auto id = Id(rule);
    auto &edit = edits[current];
    const auto next = Mode(mode);
    const bool checked = next == Mode::warn || next == Mode::require;
    auto check = Check::none;
    if (checked) {
        const auto choices = policy::options(id);
        const auto ready = available(edit.bindings);
        const auto now = policy::resolve(edit.overrides)->at(static_cast<size_t>(rule)).check;
        const auto bound = std::ranges::find_if(choices, [&](Check c) { return ready.contains(c); });
        check = now != Check::none ? now : bound != choices.end() ? *bound : choices.front();
    }
    edit.overrides[id] = {next, check};
    publish();
}
void Rules::check(int rule, int check) {
    if (!edits.contains(current) || rule < 0 || rule > int(Id::review))
        return;
    auto &edit = edits[current];
    auto next = edit.overrides;
    const auto mode = policy::resolve(edit.overrides)->at(static_cast<size_t>(rule)).mode;
    next[Id(rule)] = {mode, Check(check)};
    if (policy::resolve(next))
        edit.overrides = next;
    publish();
}
void Rules::inherit(int rule) {
    if (!edits.contains(current) || rule < 0 || rule > int(Id::review))
        return;
    edits[current].overrides.erase(Id(rule));
    publish();
}
void Rules::inheritAll() {
    if (!edits.contains(current))
        return;
    edits[current].overrides.clear();
    publish();
}
void Rules::bind(int candidate) {
    if (!edits.contains(current) || candidate < 0 || candidate >= int(candidates.size()))
        return;
    const auto &c = candidates[static_cast<size_t>(candidate)];
    edits[current].bindings["behavior"] =
        QJsonObject{{"kind", c.kind}, {"target", c.target}, {"label", c.label}};
    publish();
}
void Rules::steps(QVariantList steps) {
    if (!edits.contains(current) || steps.size() > 20)
        return;
    QJsonArray list;
    for (const auto &entry : steps) {
        const auto step = entry.toMap();
        list.append(QJsonObject{{"action", step["action"].toString().left(200)},
                                {"expected", step["expected"].toString().left(200)}});
    }
    auto &bindings = edits[current].bindings;
    if (list.isEmpty())
        bindings.remove("manual");
    else
        bindings["manual"] = list;
    publish();
}
void Rules::discard() {
    attempt([&] {
        if (!edits.contains(current))
            return;
        edits[current] = saved(current);
        conflict = false;
    });
}
void Rules::restore(int revision) {
    attempt([&] {
        if (!edits.contains(current))
            return;
        for (const auto &r : Store(home(current)).revisions(current))
            if (r.number == revision && r.overrides) {
                edits[current].overrides = *r.overrides;
                edits[current].bindings = unpack(r.bindings);
            }
    });
}
void Rules::forget(const QString &project) {
    attempt([&] {
        edits.erase(project);
        const auto all = projects();
        if (std::ranges::find(all, current, &Project::id) == all.end())
            current = all.front().id;
        open();
    });
}
void Rules::catchUp() {
    attempt([&] {
        if (!edits.contains(current))
            return;
        edits[current].base = saved(current).base;
        conflict = false;
    });
}
void Rules::keepReadOnly() {
    attempt([&] {
        Store db(home(current));
        if (db.revision(current) == 0)
            db.readOnly(current, true);
    });
}
void Rules::save(QString reason) {
    if (!view["savable"].toBool())
        return;
    if (view["reasoned"].toBool() && reason.trimmed().isEmpty()) {
        trouble = "Say why, so you can look back on it later.";
        publish();
        return;
    }
    bool stale = false;
    attempt([&] {
        Store db(home(current));
        const auto &edit = edits[current];
        if (!db.activate(current, edit.base, edit.overrides, reason.trimmed().left(400),
                         pack(edit.bindings))) {
            stale = true;
            return;
        }
        db.readOnly(current, false);
        edits[current] = saved(current);
        conflict = false;
    });
    if (!stale && trouble.isEmpty())
        emit activated();
    if (stale) {
        conflict = true;
        publish();
    }
}
void Rules::publish() {
    QVariantMap out{{"trouble", trouble}, {"conflict", conflict}, {"project", current}};
    try {
        const Store db(home(current));
        QVariantList listed;
        bool readOnly = false;
        for (const auto &p : projects()) {
            const bool sample = p.folder.startsWith("sample:");
            const auto dirty = edits.contains(p.id) && !(edits.at(p.id) == saved(p.id));
            listed.append(QVariantMap{{"id", p.id},
                                      {"name", p.name},
                                      {"folder", sample ? QString() : p.folder},
                                      {"sample", sample},
                                      {"readOnly", p.readOnly},
                                      {"practice", p.id == practiceProject()},
                                      {"dirty", dirty}});
            if (p.id == current)
                readOnly = p.readOnly;
        }
        out["projects"] = listed;
        if (edits.contains(current)) {
            const auto &edit = edits.at(current);
            const auto past = db.revisions(current);
            const auto old = saved(current);
            const auto before = *policy::resolve(old.overrides);
            const auto after = *policy::resolve(edit.overrides);
            const auto defaults = *policy::resolve({});
            const auto ready = available(edit.bindings);
            const auto changes = policy::compare(before, after);
            const auto missing = policy::unbound(after, ready);
            QVariantList rules;
            for (int i = 0; i <= int(Id::review); ++i) {
                const auto index = static_cast<size_t>(i);
                const auto change =
                    std::ranges::find_if(changes, [&](const auto &c) { return c.id == Id(i); });
                QVariantList choices;
                for (auto c : policy::options(Id(i)))
                    choices.append(QVariantMap{{"check", int(c)}, {"ready", ready.contains(c)}});
                rules.append(QVariantMap{{"id", i},
                                         {"mode", int(after[index].mode)},
                                         {"check", int(after[index].check)},
                                         {"was", int(before[index].mode)},
                                         {"wasCheck", int(before[index].check)},
                                         {"usual", int(defaults[index].mode)},
                                         {"inherited", !edit.overrides.contains(Id(i))},
                                         {"changed", change != changes.end()},
                                         {"weaker", change != changes.end() && change->weaker},
                                         {"ready", ready.contains(after[index].check)},
                                         {"blocked", std::ranges::find(missing, Id(i)) != missing.end()},
                                         {"options", choices}});
            }
            QVariantList examples;
            for (int i = 0; i < 4; ++i)
                examples.append(QVariantMap{
                    {"before", old.base ? verdict(before, available(old.bindings), i) : QVariantMap{}},
                    {"after", verdict(after, ready, i)}});
            QVariantList history;
            for (const auto &r : past)
                history.append(QVariantMap{{"number", r.number},
                                           {"reason", r.reason},
                                           {"created", r.created},
                                           {"restorable", r.overrides.has_value()}});
            QStringList found;
            for (const auto &c : candidates)
                found.append(c.label);
            const bool swapped = old.base > 0 && old.bindings != edit.bindings;
            const bool weaker = std::ranges::any_of(changes, [](const auto &c) { return c.weaker; });
            const bool dirty = old.overrides != edit.overrides || old.bindings != edit.bindings;
            out["rules"] = rules;
            out["examples"] = examples;
            out["history"] = history;
            out["candidates"] = found;
            out["runner"] = edit.bindings["behavior"].toObject()["label"].toString();
            out["steps"] = edit.bindings["manual"].toArray().toVariantList();
            out["revision"] = old.base;
            out["readOnly"] = readOnly;
            out["dirty"] = dirty;
            out["changes"] = int(changes.size());
            out["weaker"] = weaker;
            out["swapped"] = swapped;
            out["reasoned"] = weaker || swapped;
            out["savable"] = missing.empty() && (dirty || old.base == 0);
        }
    } catch (const std::exception &) {
        out["trouble"] = "The saved rules could not be opened.";
    }
    view = out;
    emit changed();
}
}
