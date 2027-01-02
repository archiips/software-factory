#include "crew.hpp"
#include <QDateTime>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <ranges>
namespace live {
using office::Ending;
using office::Finding;
using office::Phase;
using office::Work;
using policy::Check;
using policy::Id;
using policy::Mode;
using policy::Result;
namespace {
constexpr int idle = 120000;
constexpr int together = 0;
constexpr size_t most = 2;
constexpr int tries = 2;
const QStringList runners{"npm", "pytest", "make"};
}
bool Crew::testable(const Rulebook &rules) {
    return runners.contains(rules.kind);
}
std::vector<Id> Crew::tested(const Rulebook &rules, policy::Scope scope) {
    std::vector<Id> all;
    for (const auto id : policy::checked(rules.profile, scope))
        if (rules.profile[static_cast<size_t>(id)].check == Check::behavior)
            all.push_back(id);
    return all;
}
QString Crew::permission(const QString &where, const Command &command) {
    return command.use + ":" + where;
}
bool Crew::permitted(const QString &where, const Command &command) const {
    if (reach(where) >= Reach::checks)
        return !command.text.isEmpty();
    const auto saved =
        QJsonDocument::fromJson(store.setting(permission(where, command)).toUtf8()).object();
    return !command.text.isEmpty() && saved["kind"].toString() == command.kind &&
           saved["target"].toString() == command.target && saved["text"].toString() == command.text;
}
bool Crew::examining(int id) const {
    return reviews.contains(id) || exams.contains(id) || probes.contains(id);
}
void Crew::mark(const Work &w, const Marks &marks) {
    std::vector<Finding> round;
    for (const auto id : tested(book(w), scope(w)))
        round.push_back(
            {0, w.id, id, 0, marks.result, "The app", marks.note, marks.output, w.fingerprint});
    judge(round);
}
void Crew::test(Work &w) {
    unprobe(w.id);
    exams.erase(w.id);
    asks.erase(w.id);
    const auto &rules = book(w);
    const auto space = spaces.find(w.space);
    if (practising(w.project) || w.fingerprint.isEmpty() || !space)
        return;
    const bool checks = testable(rules) && !tested(rules, scope(w)).empty();
    const auto files = spaces.changed(*space).value_or(QStringList{});
    const auto tip = spaces.tip(*space);
    if (files.isEmpty() || tip.isEmpty())
        return checks ? mark(w, {Result::missing, "Nothing was changed."}) : void();
    auto next = prepare(w.project, *space, tip, rules, checks);
    if (checks && !next.subject.tests)
        mark(w, {Result::unsupported, rules.label + " isn't in this project."});
    if (const auto last = current(w); last && (*last)["result"].toInt() == int(Result::skipped))
        next.leaveOut();
    else {
        QJsonObject kept;
        carry(w.id, kept);
        tried(w.id, kept);
    }
    if (!next.subject.tests && !next.subject.guide.found)
        return;
    if (!next.asks.empty()) {
        asks.insert_or_assign(w.id, next.asks);
        return next.subject.tests ? mark(w, {}) : void();
    }
    next.subject.bug = w.bug;
    if (const auto lesson = taught(w)) {
        next.subject.lesson = lesson->id;
        next.subject.pasts = pasts(*lesson, *space, files);
    }
    next.subject.files = files;
    for (const auto &step : tryout(w.id)["broke"].toArray())
        next.subject.replay.push_back({static_cast<Act::Kind>(step[0].toInt()), step[1].toString(),
                                       step[2].toString(), step[3].toString()});
    if (next.subject.tests)
        mark(w, {Result::running});
    enter(w.id, std::move(next.subject));
}
void Crew::Prepared::leaveOut() {
    subject.guide = {};
    std::erase_if(asks, [&](const Command &command) {
        return command.use == "start" || (!subject.tests && command.use == "packages");
    });
}
Crew::Prepared Crew::prepare(const QString &where, const Space &space, const QString &tip,
                             const Rulebook &rules, bool checks) const {
    const auto command = checks ? testCommand(space.tree, tip, rules.kind, rules.target) : std::nullopt;
    Prepared next{{{command.value_or(Command{}), space.tree, tip, home(where)}, space.base}, {}};
    next.subject.tests = command.has_value();
    next.subject.guide = readGuide(space.tree, tip);
    next.subject.rush = 20000;
    const auto &guide = next.subject.guide;
    if (command && !permitted(where, *command))
        next.asks.push_back(*command);
    const bool walks = guide.start && guide.trouble.isEmpty() && !guide.features.empty() &&
                       (guide.tool || !Browser::find().isEmpty());
    if (walks && !permitted(where, *guide.start))
        next.asks.push_back(*guide.start);
    if (!command && !walks)
        return next;
    const auto needs = supplies(space.tree, tip, rules.kind);
    if (!needs)
        return next;
    const auto here = supplies(home(where), "HEAD", rules.kind);
    if (pantry.holds(*needs)) {
        pantry.used(*needs);
        next.subject.order.installed = pantry.shelf(*needs);
    } else if (!here || here->key != needs->key ||
               !QFileInfo(home(where) + "/" + needs->folder).isDir()) {
        next.subject.packages = needs;
        next.subject.keep = pantry.shelf(*needs);
        if (!permitted(where, needs->command))
            next.asks.push_back(needs->command);
    }
    return next;
}
std::shared_ptr<Chrome> Crew::window() {
    if (!chrome || !chrome->alive())
        chrome = std::make_shared<Chrome>();
    closing.start(idle);
    return chrome;
}
void Crew::enter(int id, Subject subject) {
    if (subject.guide.found && !subject.guide.tool && !Browser::find().isEmpty())
        subject.chrome = window();
    auto &test = exams[id];
    test.turn = ++turns;
    test.began = false;
    test.checks = subject.tests;
    test.walks = subject.guide.found;
    test.exam = std::make_unique<Exam>(std::move(subject));
    connect(test.exam.get(), &Exam::finished, this,
            [this, id, turn = test.turn] { examined(id, turn); });
    invigilate();
}
void Crew::invigilate() {
    auto going = static_cast<size_t>(
        std::ranges::count_if(exams, [](const auto &entry) { return entry.second.began; }));
    for (auto &test : exams | std::views::values)
        if (!test.began && going < most) {
            test.began = true;
            ++going;
            test.exam->start();
        }
}
void Crew::examined(int id, int turn) {
    const auto found = exams.find(id);
    if (found == exams.end() || found->second.turn != turn)
        return;
    const auto marks = found->second.exam->marks();
    const auto seen = found->second.exam->tryout();
    const bool checks = found->second.checks;
    const bool walks = found->second.walks;
    found->second.exam.release()->deleteLater();
    exams.erase(found);
    pantry.trim();
    invigilate();
    if (id < together)
        return proved(marks, seen, checks, walks);
    if (checks && marks.old)
        ailing(id == together ? project : find(id) ? find(id)->project : QString());
    if (id == together) {
        QJsonObject whole;
        if (walks) {
            whole = keep(together, seen, QString::number(QDateTime::currentMSecsSinceEpoch(), 36));
            auto record = shownTryout(whole);
            if (seen.result == Result::fail && excused(seen))
                record["result"] = int(Result::skipped);
            merged["tried"] = record;
        }
        const auto graded = checks ? marks : Marks{Result::pass};
        proven(graded);
        if (merged.value("proven").toBool() && mingle(whole, graded))
            return publish();
        if (outbound())
            return offer();
        return publish();
    }
    if (auto *w = find(id)) {
        const auto space = spaces.find(w->space);
        const bool same = space && spaces.fingerprint(*space) == w->fingerprint;
        if (checks) {
            mark(*w, same ? marks : Marks{Result::stale, "The files changed while the tests ran."});
            store.note(id, "The app", "ran the tests");
            if (same && marks.result == Result::fail)
                recognize(*w, marks.output);
        }
        if (walks && same) {
            auto record = keep(id, seen, w->fingerprint);
            carry(id, record, seen.broke);
            tried(id, record);
            if (!seen.tried.empty())
                store.note(id, "The app", "tried it like a user");
        }
        if (rally(*w))
            return;
        gather();
    }
    publish();
}
bool Crew::rally(Work &w) {
    if (w.maker.isEmpty() || !open(w) || strays.contains(w.id) || repairs(w).isEmpty())
        return false;
    const auto now = standing(w);
    if (now != "broken" && now != "unchecked")
        return false;
    return nudge(w, "sent back");
}
bool Crew::nudge(Work &w, const QString &event) {
    int before = 0;
    for (const auto &n : store.notes(w.id) | std::views::reverse) {
        if (n.who == "You")
            break;
        before += n.who == "The app" && (n.event == "sent back" || n.event == "asked again");
    }
    if (before >= tries)
        return false;
    w.phase = Phase::queued;
    w.ending = Ending::none;
    store.save(w);
    store.note(w.id, "The app", event);
    flows.insert(w.project);
    pump();
    return true;
}
bool Crew::insist(Work &w) {
    for (const auto &n : store.notes(w.id) | std::views::reverse) {
        if (n.who == "You")
            break;
        if (n.who == "The app" && (n.event == "sent back" || n.event == "asked again"))
            return false;
    }
    if (const auto offered = models.find(w.maker); offered != models.end())
        if (const auto m = std::ranges::find(offered->second, w.model, &Model::id);
            m != offered->second.end())
            if (const auto at = m->efforts.indexOf(w.effort);
                at >= 0 && at + 1 < m->efforts.size() && w.effort != "high" && w.effort != "xhigh")
                w.effort = m->efforts[at + 1];
    return nudge(w, "asked again");
}
bool Crew::vouched() const {
    bool any = false;
    for (const auto &id : merged.value("jobs").toList()) {
        const auto w = std::ranges::find(works, id.toInt(), &Work::id);
        if (w == works.end())
            return false;
        for (const auto rule : tested(book(*w), scope(*w))) {
            if (outcome(*w, rule) != Result::pass)
                return false;
            const auto *last = latest(*w, rule, 0);
            any = any || (last && last->who == "You");
        }
    }
    return any;
}
void Crew::proven(const Marks &marks) {
    const auto &now = book(project, merged.value("revision").toInt());
    if (testable(now) && !tested(now, policy::Scope::code).empty())
        merged["tests"] =
            QVariantMap{{"result", int(marks.result)}, {"note", marks.note}, {"output", marks.output}};
    bool needed = false;
    for (const auto id : tested(now, policy::Scope::code))
        needed = needed || now.profile[static_cast<size_t>(id)].mode == Mode::require;
    merged["proven"] =
        merged.value("check").toInt() == int(Result::pass) &&
        merged.value("tried").toMap().value("result", int(Result::pass)).toInt() != int(Result::fail) &&
        (marks.result == Result::pass || (marks.result == Result::unsure && vouched()) ||
         (!needed && marks.result != Result::running));
    merged["waiting"] = marks.result == Result::running;
    remember();
}
void Crew::prove() {
    exams.erase(together);
    unprobe(together);
    asks.erase(together);
    merged.remove("tests");
    merged.remove("tried");
    merged["proven"] = merged.value("check").toInt() == int(Result::pass);
    remember();
    const auto &rules = book(project, merged.value("revision").toInt());
    if (practising(project) || !merged["proven"].toBool())
        return;
    const bool checks = testable(rules) && !tested(rules, policy::Scope::code).empty();
    const auto space = spaces.find(merged.value("space").toString());
    const auto tip = space ? spaces.tip(*space) : QString();
    if (tip.isEmpty())
        return checks ? proven({Result::error, "The combined files couldn't be read."}) : void();
    auto next = prepare(project, *space, tip, rules, checks);
    const auto put = merged.value("jobs").toList();
    if (merged.value("later").toBool() ||
        (!put.isEmpty() && std::ranges::all_of(put, [&](const QVariant &id) {
            return tryout(id.toInt())["later"].toBool();
        })))
        next.leaveOut();
    if (checks && !next.subject.tests && !next.subject.guide.found)
        return proven({Result::unsupported, rules.label + " isn't in this project."});
    if (!next.subject.tests && !next.subject.guide.found)
        return;
    proven({Result::running});
    if (!next.asks.empty()) {
        asks.insert_or_assign(together, next.asks);
        return;
    }
    next.subject.album = false;
    enter(together, std::move(next.subject));
}
void Crew::retest() {
    asks.clear();
    exams.erase(together);
    unprobe(together);
    if (practising(project))
        return;
    for (auto &w : works) {
        if (w.project != project || !open(w))
            continue;
        if (!testable(book(w))) {
            if (!w.fingerprint.isEmpty() && !current(w))
                test(w);
            continue;
        }
        const auto rules = tested(book(w), scope(w));
        if (rules.empty())
            continue;
        const auto now = outcome(w, rules.front());
        const auto *last = latest(w, rules.front(), 0);
        if (now == Result::stale || (now == Result::missing && (!last || last->note.isEmpty())))
            test(w);
    }
    if (merged.value("waiting").toBool())
        prove();
}
bool Crew::awaiting(const Work &w) const {
    return w.phase == office::Phase::ended && w.ending == office::Ending::finished &&
           !exams.contains(w.id);
}
void Crew::permit(const QStringList &texts) {
    trouble.clear();
    const auto wording = [](const std::vector<Command> &wanted) {
        QStringList all;
        for (const auto &command : wanted)
            all.append(command.text);
        return all;
    };
    const auto shown = std::ranges::find_if(asks, [&](const auto &entry) {
        return concerns(entry.first) && wording(entry.second) == texts;
    });
    if (shown == asks.end())
        return publish();
    const auto agreed = shown->second;
    for (const auto &command : agreed)
        store.setting(permission(project, command), QJsonDocument(QJsonObject{{"kind", command.kind},
                                                                              {"target", command.target},
                                                                              {"label", command.label},
                                                                              {"text", command.text}})
                                                        .toJson(QJsonDocument::Compact));
    std::vector<int> ready;
    for (const auto &[id, wanted] : asks)
        if (concerns(id))
            ready.push_back(id);
    for (const int id : ready)
        if (id == together)
            prove();
        else if (auto *w = find(id); w && awaiting(*w) && (reviews.contains(id) || unchanged(*w)))
            test(*w);
    publish();
}
bool Crew::concerns(int id) const {
    const auto w = std::ranges::find(works, id, &Work::id);
    return id == together || (w != works.end() && w->project == project);
}
void Crew::forbid() {
    trouble.clear();
    if (reach(project) != Reach::ask) {
        store.setting("reach:" + project, QString::number(int(Reach::ask)));
        store.setting(slot("deliver"), "no");
        doubt(project);
    }
    store.setting("tests:" + project, "");
    store.setting("packages:" + project, "");
    store.setting("start:" + project, "");
    std::vector<int> going;
    for (const auto &[id, exam] : exams)
        if (const auto *w = find(id); id == together || (w && w->project == project))
            going.push_back(id);
    for (const int id : going)
        if (id == together)
            prove();
        else
            test(*find(id));
    invigilate();
    publish();
}
QVariantMap Crew::request() const {
    const auto first =
        std::ranges::find_if(asks, [&](const auto &entry) { return concerns(entry.first); });
    if (first == asks.end())
        return {};
    QVariantList items;
    for (const auto &command : first->second) {
        const auto saved =
            QJsonDocument::fromJson(store.setting(permission(project, command)).toUtf8()).object();
        items.append(QVariantMap{{"label", command.label},
                                 {"text", command.text},
                                 {"before", saved["text"].toString()},
                                 {"use", command.use}});
    }
    QVariantList ids;
    for (const auto &[id, wanted] : asks)
        if (concerns(id) && wanted == first->second)
            ids.append(id);
    return {{"items", items}, {"jobs", ids}};
}
}
