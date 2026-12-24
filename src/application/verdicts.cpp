#include "verdicts.hpp"
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
namespace office {
namespace {
using policy::Check;
using policy::Id;
using policy::Mode;
using policy::Result;
using policy::Run;
QString label(const Key &key) {
    return QString::fromStdString(key.provider) + " #" + QString::number(key.native);
}
Run outcome(const Session &s) {
    if (!s.online)
        return Run::unknown;
    switch (s.state) {
    case State::finished:
        return Run::succeeded;
    case State::failed:
        return Run::failed;
    case State::stopped:
        return Run::cancelled;
    default:
        return Run::running;
    }
}
}
void enrollSamples(Store &db) {
    const auto known = db.projects();
    const auto enroll = [&](const QString &id, const QString &name) {
        if (std::ranges::find(known, "sample-" + id, &Project::id) == known.end())
            db.enroll({"sample-" + id, name, "sample:" + id, false});
    };
    const auto runner =
        QJsonDocument(QJsonObject{{"behavior", QJsonObject{{"kind", "sample"},
                                                           {"target", "test"},
                                                           {"label", "Sample test run"}}}})
            .toJson(QJsonDocument::Compact);
    const policy::Setting second{Mode::require, Check::independent};
    enroll("storefront", "Storefront");
    db.activate("sample-storefront", 0, {}, "Started with the defaults", runner);
    db.activate("sample-storefront", 1, {{Id::review, second}}, "Checkout changes need a second opinion",
                runner);
    enroll("design", "Design system");
    db.activate("sample-design", 0, {{Id::tests, {Mode::warn, Check::none}}, {Id::review, second}},
                "Still a prototype, so there are no tests yet");
    enroll("help", "Help center");
}
QString practiceProject() {
    return "sample-practice";
}
void enrollPractice(Store &db) {
    const auto id = practiceProject();
    const QByteArray files =
        R"({"behavior":{"kind":"sample","target":"files","label":"Practice file check"}})";
    const policy::Setting off{Mode::off, Check::none};
    const auto known = db.projects();
    if (std::ranges::find(known, id, &Project::id) == known.end())
        db.enroll({id, "Practice", "sample:practice", false});
    db.activate(id, 0, {{Id::boundaries, off}}, "Practice files don't depend on each other", files);
    db.activate(id, 1, {{Id::boundaries, off}, {Id::comments, {Mode::require, Check::independent}}},
                "Another bot now checks the comments", files);
}
void assignSamples(Store &db, const Rows &rows) {
    const std::map<Key, QString> homes{
        {{"Orbit", 7}, "sample-storefront"}, {{"Relay", 7}, "sample-storefront"},
        {{"Relay", 9}, "sample-storefront"}, {{"Orbit", 8}, "sample-design"},
        {{"Orbit", 10}, "sample-design"},    {{"Relay", 11}, "sample-design"}};
    std::vector<Task> tasks;
    for (const auto &row : rows)
        if (const auto home = homes.find(row.key); home != homes.end())
            tasks.push_back({row.key, home->second, db.revision(home->second)});
    std::vector<Receipt> receipts;
    const auto record = [&](const Key &key, Check check, Result result) {
        if (std::ranges::find(tasks, key, &Task::key) != tasks.end())
            receipts.push_back({key, check, 1, result, "Sample result"});
    };
    record({"Orbit", 8}, Check::criteria, Result::pass);
    record({"Orbit", 8}, Check::dependency, Result::pass);
    record({"Relay", 9}, Check::behavior, Result::fail);
    db.adopt(tasks, receipts);
}
QVariantMap assess(const Store &db, const Rows &rows) {
    QVariantMap all;
    const auto projects = db.projects();
    const auto receipts = db.receipts();
    for (const auto &task : db.tasks()) {
        const auto row = std::ranges::find(rows, task.key, &Session::key);
        const auto project = std::ranges::find(projects, task.project, &Project::id);
        if (row == rows.end() || project == projects.end())
            continue;
        const auto profile = db.snapshot(task.project, task.revision);
        policy::Evidence evidence;
        std::map<Check, Receipt> latest;
        for (const auto &r : receipts)
            if (r.key == task.key) {
                evidence[r.check] = r.result;
                latest.insert_or_assign(r.check, r);
            }
        const auto run = outcome(*row);
        const auto decision = policy::preview(profile, policy::Scope::code, run, evidence);
        QVariantList rules;
        int next = -1;
        bool failing = false;
        for (int i = 0; i <= int(Id::review); ++i) {
            const auto setting = profile[static_cast<size_t>(i)];
            if (setting.mode == Mode::off || !policy::applies(Id(i), policy::Scope::code))
                continue;
            const auto found = latest.find(setting.check);
            const auto result = found == latest.end() ? Result::missing : found->second.result;
            if (setting.mode == Mode::require && result != Result::pass &&
                (next < 0 || (result == Result::fail && !failing))) {
                next = i;
                failing = result == Result::fail;
            }
            rules.append(
                QVariantMap{{"rule", i},
                            {"mode", int(setting.mode)},
                            {"check", int(setting.check)},
                            {"result", int(result)},
                            {"attempt", found == latest.end() ? 0 : found->second.attempt},
                            {"source", found == latest.end() ? QString() : found->second.source}});
        }
        all[label(task.key)] = QVariantMap{{"project", project->name},
                                           {"projectId", project->id},
                                           {"revision", task.revision},
                                           {"current", db.revision(task.project)},
                                           {"ended", run != Run::running && run != Run::unknown},
                                           {"verdict", int(decision.verdict)},
                                           {"warning", decision.warning},
                                           {"next", next},
                                           {"rules", rules}};
    }
    return all;
}
}
