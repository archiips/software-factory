#include "crew.hpp"
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
namespace live {
using office::Work;
using policy::Result;
namespace {
constexpr int together = 0;
QStringList failing(const QJsonObject &record) {
    QStringList all;
    for (const auto &item : record["items"].toArray())
        if (item[u"result"].toInt() == int(Result::fail))
            all.append(item[u"title"].toString());
    return all;
}
}
QString Crew::album(int id) const {
    return proofs + "/" + (id == together ? "all-" + project : QString::number(id));
}
QJsonObject Crew::entry(const Tried &one, const QString &place) {
    const auto saved = [](const QByteArray &png, const QString &name) {
        QFile file(name);
        return !png.isEmpty() && file.open(QIODevice::WriteOnly) && file.write(png) == png.size()
                   ? name
                   : QString();
    };
    return {
        {"title", one.title},
        {"result", int(one.result)},
        {"step", one.result == Result::fail ? one.step : QString()},
        {"note", one.note},
        {"change", one.change},
        {"steps", one.steps},
        {"complaints", QJsonArray::fromStringList(one.complaints)},
        {"screen", one.screen},
        {"printed", one.screen.contains("ran") ? one.screen["text"].toString().left(1500) : QString()},
        {"picture", saved(one.picture, place)},
        {"earlier", saved(one.earlier, place.chopped(4) + "-before.png")}};
}
QJsonObject Crew::keep(int id, const Tryout &seen, const QString &fingerprint) const {
    const auto place = album(id);
    QDir(place).removeRecursively();
    QDir().mkpath(place);
    QJsonArray items;
    for (const auto &one : seen.tried)
        items.append(entry(one, place + "/" + fingerprint.left(12) + "-" +
                                    QString::number(items.size()) + ".png"));
    return {{"fingerprint", fingerprint}, {"result", int(seen.result)},
            {"note", seen.note},          {"output", QJsonArray::fromStringList(seen.output)},
            {"opening", seen.opening},    {"items", items}};
}
QJsonObject Crew::tryout(int id) const {
    if (!trips.contains(id))
        trips[id] =
            QJsonDocument::fromJson(store.setting("tried:" + QString::number(id)).toUtf8()).object();
    return trips.at(id);
}
void Crew::carry(int id, QJsonObject &record, const std::vector<Act> &broke) const {
    const auto last = tryout(id);
    for (const auto &own : {"known", "broke"})
        if (const auto kept = last[own].toArray(); !kept.isEmpty())
            record[own] = kept;
    if (broke.empty())
        return;
    QJsonArray steps;
    for (const auto &act : broke)
        steps.append(QJsonArray{int(act.kind), act.what, act.where, act.line});
    record["broke"] = steps;
}
void Crew::tried(int id, const QJsonObject &record) {
    trips[id] = record;
    store.setting("tried:" + QString::number(id),
                  record.isEmpty()
                      ? QString("")
                      : QString::fromUtf8(QJsonDocument(record).toJson(QJsonDocument::Compact)));
}
std::optional<QJsonObject> Crew::current(const Work &w) const {
    const auto record = tryout(w.id);
    if (record.isEmpty() || w.fingerprint.isEmpty() || record["fingerprint"] != w.fingerprint)
        return {};
    return record;
}
bool Crew::tripped(const Work &w) const {
    const auto record = current(w);
    return record && (*record)["result"].toInt() == int(Result::fail);
}
QVariantMap Crew::shownTryout(const QJsonObject &record) {
    auto all = record.toVariantMap();
    for (const auto &own : {"fingerprint", "known", "probed", "broke"})
        all.remove(own);
    auto items = all.value("items").toList();
    for (auto &item : items) {
        auto one = item.toMap();
        one.remove("screen");
        item = one;
    }
    if (!items.isEmpty())
        all["items"] = items;
    return all;
}
void Crew::excuse(int id) {
    if (id == together)
        return overlook();
    trouble.clear();
    auto *w = find(id);
    if (!w || !open(*w) || !tripped(*w) || examining(id) || !unchanged(*w))
        return publish();
    auto record = tryout(id);
    record["fine"] = QJsonArray::fromStringList(failing(record));
    record["result"] = int(Result::skipped);
    record["note"] = "You said this is fine.";
    tried(id, record);
    store.note(id, "You", "excused what was tried");
    gather();
    publish();
}
bool Crew::excused(const Tryout &seen) const {
    QStringList fine;
    for (const auto &id : merged.value("jobs").toList())
        for (const auto &title : tryout(id.toInt())["fine"].toArray())
            fine.append(title.toString());
    return !seen.tried.empty() && std::ranges::all_of(seen.tried, [&](const Tried &one) {
        return one.result == Result::pass || one.result == Result::skipped ||
               (one.result == Result::fail && fine.contains(one.title));
    });
}
void Crew::later() {
    trouble.clear();
    std::vector<int> waiting;
    for (const auto &[id, wanted] : asks)
        if (concerns(id) &&
            std::ranges::none_of(wanted, [](const Command &command) { return command.use == "tests"; }))
            waiting.push_back(id);
    for (const int id : waiting) {
        asks.erase(id);
        if (id == together) {
            merged["later"] = true;
            prove();
            continue;
        }
        auto *w = find(id);
        if (!w || !awaiting(*w))
            continue;
        auto record = keep(id, {Result::skipped, "You said not now."}, w->fingerprint);
        record["later"] = true;
        carry(id, record);
        tried(id, record);
        test(*w);
    }
    gather();
    publish();
}
void Crew::introduce() {
    trouble.clear();
    if (practising(project) || guided)
        return publish();
    const auto same = [&](const Work &w) {
        return w.project == project && w.paths == QStringList{".factory"} &&
               (w.phase != office::Phase::ended || w.ending == office::Ending::finished);
    };
    if (std::ranges::none_of(works, same))
        enlist(
            {{"Write the project guide",
              "Write a short guide so the app can start this project and try it like a user would.\n"
              "1. .factory/project.json, for example {\"start\": \"npm run dev\", \"ready\": \"/\"}. "
              "start is the one command that starts the project. The app sets the PORT environment "
              "variable, so the project should listen on it. If it always uses its own port, add "
              "\"port\": with that number. ready is a page that answers once it's usable.\n"
              "If it's a command-line tool and not a website, write {\"run\": \"node cli.js\"} instead. "
              "run is how the tool is called, without any of its own words. The tool can't be asked "
              "questions while it runs.\n"
              "2. .factory/features/, with one Markdown page for each of the three to five main "
              "features. Start with \"# \" and the feature's name, then one sentence about what it "
              "does. Then \"## Try it\" with a list of steps. Then \"## Traps\" with anything that "
              "often goes wrong.\n"
              "Only these steps work, one per line, each starting with \"- \". For a website:\n" +
                  QString(vocabulary(false)) + "For a command-line tool:\n" + vocabulary(true) +
                  "run passes its words to the tool, and see looks at what the latest run printed. "
                  "The steps of one page share one copy of the project, and every page starts clean.\n"
                  "The first step opens a page, sends something or runs the tool, and at least one step "
                  "says what the "
                  "user should see. "
                  "If the project is an API, use post, put, patch and delete. After one, see looks at "
                  "the answer, which starts with \"Answered\" and its number, and shows JSON without "
                  "its "
                  "quotes, like title: Emma. "
                  "Copy button text and labels exactly from the code. Everything must work without the "
                  "internet, an account or a secret. Leave out features that need those, and say so in "
                  "your summary.\n"
                  "Steps say what should happen, and the app checks that it does. If the project has a "
                  "bug that makes a step fail today, keep the step right and add \"## Broken today\" "
                  "to that page, with one sentence about the bug. Say so in your summary too.",
              people().front(),
              {".factory"},
              {"It says how to start the project", "Each page is about one thing a user can do",
               "Each page says what you should see"}}},
            false);
    pump();
}
}
