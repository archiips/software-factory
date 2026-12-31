#include "crew.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
namespace live {
using policy::Result;
namespace {
constexpr int watch = -1;
QString slotted(const QString &where) {
    return "after:" + where;
}
}
void Crew::recheck(const QString &where, const Pull &pull, const QString &commit) {
    if (spaces.same(home(where), pull.head, "HEAD")) {
        store.setting(slotted(where), "");
        return;
    }
    QJsonArray jobs;
    for (const int id : pull.jobs)
        jobs.append(id);
    store.setting(
        slotted(where),
        QJsonDocument(QJsonObject{{"jobs", jobs}, {"commit", commit}}).toJson(QJsonDocument::Compact));
}
void Crew::aftermath() {
    if (project.isEmpty() || exams.contains(watch) || practising(project))
        return;
    if (store.setting(slotted(project)).isEmpty())
        return;
    const auto stay = [&](const QString &why) {
        store.setting(slotted(project), "");
        lately = why;
    };
    const QString unsure = "Merged, but main isn't quite what was tested, and the app couldn't test it "
                           "again. Try it yourself.";
    const int turn = store.setting("turn").toInt() + 1;
    store.setting("turn", QString::number(turn));
    Space made;
    if (spaces.prepare(home(project), "together-" + QString::number(turn), made) != Refusal::none)
        return stay(unsure);
    const auto before = spaces.parent(made);
    const auto &rules = book(project, shelf(project).revision(project));
    const bool checks = testable(rules) && !tested(rules, policy::Scope::code).empty();
    auto next = prepare(project, made, made.base, rules, checks);
    if (before.isEmpty() || !next.asks.empty() || (!next.subject.tests && !next.subject.guide.found)) {
        spaces.release(made);
        return stay(unsure);
    }
    next.subject.base = before;
    next.subject.album = false;
    after = {project, made};
    lately = "Merged. Main isn't quite what was tested, so the app is testing it again.";
    enter(watch, std::move(next.subject));
}
void Crew::proved(const Marks &marks, const Tryout &seen, bool checks, bool walks) {
    const auto [where, space] = std::exchange(after, {});
    spaces.release(space);
    const auto saved = QJsonDocument::fromJson(store.setting(slotted(where)).toUtf8()).object();
    store.setting(slotted(where), "");
    const bool broke =
        (checks && marks.result == Result::fail) || (walks && seen.result == Result::fail);
    const bool sure = (!checks || marks.result == Result::pass) &&
                      (!walks || seen.result == Result::pass || seen.result == Result::skipped);
    if (broke)
        doubt(where);
    if (where != project)
        return publish();
    if (!broke) {
        lately = sure ? "Merged. The app tested main again, and it works."
                      : "Merged. The app tested main again, but isn't sure it works. Try it yourself.";
        return publish();
    }
    lately.clear();
    const auto why = checks && marks.result == Result::fail ? marks.note : seen.note;
    const auto ids = saved["jobs"].toArray();
    const auto had = works.size();
    if (!ids.isEmpty() && saved["commit"].toString() == space.base)
        revert(ids.first().toInt(), false);
    const auto next = works.size() > had && trouble.isEmpty()
                          ? QString("The app is getting an undo ready.")
                      : trouble.isEmpty() ? QString("Look at it before you merge more.")
                                          : "It couldn't be undone: " + trouble;
    trouble = ("Main broke after that merge. " + why).trimmed() + " " + next;
    publish();
}
}
