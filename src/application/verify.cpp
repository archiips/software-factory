#include "crew.hpp"
#include "verdicts.hpp"
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStringDecoder>
#include <algorithm>
namespace live {
using office::Ending;
using office::Finding;
using office::Phase;
using office::Work;
using policy::Check;
using policy::Id;
using policy::Mode;
using policy::Result;
Result inspect(const Space &space, const QStringList &files) {
    if (files.isEmpty())
        return Result::missing;
    for (const auto &name : files) {
        QFile file(space.tree + "/" + name);
        const QFileInfo info(file.fileName());
        if (!info.isSymLink() && !info.exists())
            continue;
        if (info.isSymLink() || file.size() > (1 << 20) || !file.open(QIODevice::ReadOnly))
            return Result::fail;
        const auto bytes = file.readAll();
        QStringDecoder decoder(QStringDecoder::Utf8);
        const QString text = decoder(bytes);
        if (decoder.hasError() || text.trimmed().isEmpty() || text.contains("<<<<<<<"))
            return Result::fail;
    }
    return Result::pass;
}
Result whole(const Space &space, const QStringList &files) {
    if (files.isEmpty())
        return Result::missing;
    for (const auto &name : files) {
        QFile file(space.tree + "/" + name);
        const QFileInfo info(file.fileName());
        if (info.isSymLink())
            return Result::fail;
        if (!info.exists())
            continue;
        if (!file.open(QIODevice::ReadOnly))
            return Result::fail;
        while (!file.atEnd())
            if (file.readLine(4096).startsWith("<<<<<<< "))
                return Result::fail;
    }
    return Result::pass;
}
namespace {
Finding finding(const Work &w, Id rule, int part, Result result, const QString &who,
                const QString &note = {}, const QStringList &places = {}) {
    return {0, w.id, rule, part, result, who, note, places, w.fingerprint};
}
bool judged(Check check) {
    return check == Check::independent || check == Check::criteria;
}
}
const Crew::Rulebook &Crew::book(const QString &where, int revision) const {
    const std::pair key{where, revision};
    if (const auto known = books.find(key); known != books.end())
        return known->second;
    const auto &from = shelf(where);
    const auto all = from.revisions(where);
    Rulebook fresh{policy::resolve({}).value(), {}};
    fresh.lost = !std::ranges::contains(all, revision, &office::Revision::number);
    if (!fresh.lost)
        fresh.profile = from.snapshot(where, revision);
    for (const auto &r : all)
        if (r.number == revision) {
            const auto bound = QJsonDocument::fromJson(r.bindings).object();
            for (const auto &entry : bound["manual"].toArray())
                fresh.steps.push_back(
                    {entry.toObject()["action"].toString(), entry.toObject()["expected"].toString()});
            const auto runner = bound["behavior"].toObject();
            fresh.kind = runner["kind"].toString();
            fresh.target = runner["target"].toString();
            fresh.label = runner["label"].toString();
        }
    return books.emplace(key, std::move(fresh)).first->second;
}
const Crew::Rulebook &Crew::book(const Work &w) const {
    return book(w.project, w.revision);
}
policy::Scope Crew::scope(const Work &w) {
    return w.bug ? policy::Scope::bug : policy::Scope::code;
}
QStringList Crew::parts(const Work &w, Id id) const {
    const auto &rules = book(w);
    const auto check = rules.profile[static_cast<size_t>(id)].check;
    if (check == Check::criteria)
        return !w.expects.isEmpty() ? w.expects : QStringList{w.goal.isEmpty() ? w.title : w.goal};
    if (check != Check::manual)
        return {QString::fromStdString(policy::question(id))};
    QStringList steps;
    for (const auto &step : rules.steps)
        steps.append(step.action);
    return steps;
}
const Finding *Crew::latest(const Work &w, Id id, int part) const {
    const auto known = findings.find(w.id);
    if (known == findings.end())
        return nullptr;
    const auto &all = known->second;
    const auto last = std::find_if(all.rbegin(), all.rend(),
                                   [&](const Finding &f) { return f.rule == id && f.part == part; });
    return last == all.rend() ? nullptr : &*last;
}
Result Crew::outcome(const Work &w, Id id, int part) const {
    const auto check = book(w).profile[static_cast<size_t>(id)].check;
    if (check != Check::manual && !judged(check) &&
        (check != Check::behavior || (!practising(w.project) && !testable(book(w)))))
        return Result::unsupported;
    const auto *last = latest(w, id, part);
    if (!last)
        return Result::missing;
    return !w.fingerprint.isEmpty() && last->fingerprint == w.fingerprint ? last->result : Result::stale;
}
Result Crew::outcome(const Work &w, Id id) const {
    std::vector<Result> all;
    const auto expected = parts(w, id).size();
    for (int part = 0; part < expected; ++part)
        all.push_back(outcome(w, id, part));
    if (std::ranges::find(all, Result::unsure) != all.end() &&
        std::ranges::find(all, Result::fail) == all.end())
        return Result::unsure;
    return policy::coverage(static_cast<size_t>(expected), all, true);
}
void Crew::judge(std::vector<Finding> round) {
    if (round.empty())
        return;
    store.judge(round);
    for (const auto &f : round)
        findings[f.work].push_back(f);
}
QString Crew::reviewer(const Work &w) const {
    const auto jobs = board();
    const auto job = std::ranges::find(jobs, w.id, &office::Job::id);
    QStringList fresh;
    for (const auto &name : people())
        if (office::independent(*job, name.toStdString()))
            fresh.append(name);
    return fresh.isEmpty() ? QString() : fresh[w.id % fresh.size()];
}
void Crew::examine(Work &w) {
    if (const auto old = reviews.find(w.id); old != reviews.end()) {
        meter(w.id, old->second);
        reviews.erase(old);
    }
    w.fingerprint.clear();
    const auto space = spaces.find(w.space);
    const bool saved = space && spaces.commit(*space, w.title) == Refusal::none;
    const auto files = saved ? spaces.changed(*space) : std::nullopt;
    if (files) {
        w.fingerprint = spaces.fingerprint(*space);
        notice(w, *files);
        broaden(w);
    }
    store.save(w);
    const auto &rules = book(w).profile;
    const auto change = files ? spaces.added(*space, *files) : std::vector<Added>{};
    const auto who = reviewer(w);
    const QString hurdle = w.fingerprint.isEmpty() ? "The files couldn't be read."
                           : files->isEmpty()      ? "Nothing was changed."
                           : !readable(change)     ? "This change is too big for a reviewer."
                           : who.isEmpty() ? "Every bot has worked on this, so none can review it."
                                           : "";
    const auto held = w.fingerprint.isEmpty() ? Result::error
                      : files->isEmpty()      ? Result::missing
                                              : Result::unsure;
    std::vector<Finding> round;
    std::vector<Question> questions;
    for (const auto id : policy::checked(rules, scope(w))) {
        const auto check = rules[static_cast<size_t>(id)].check;
        if (check == Check::behavior && practising(w.project))
            round.push_back(finding(
                w, id, 0, w.fingerprint.isEmpty() ? Result::error : inspect(*space, *files), "The app"));
        if (!judged(check))
            continue;
        const auto asked = parts(w, id);
        for (int part = 0; part < asked.size(); ++part) {
            if (hurdle.isEmpty())
                questions.push_back({id, part, asked[part]});
            round.push_back(finding(w, id, part, hurdle.isEmpty() ? Result::running : held,
                                    hurdle.isEmpty() ? who : "The app", hurdle));
        }
    }
    judge(round);
    test(w);
    if (questions.empty())
        return;
    auto &review = reviews[w.id];
    review.turn = ++turns;
    review.who = who;
    review.maker = critic(w);
    review.clock.start();
    review.questions = questions;
    review.change = change;
    review.errand =
        std::make_unique<Errand>(runtime(review.maker), inquiry(w, *space, questions, change, {}));
    connect(review.errand.get(), &Errand::finished, this,
            [this, id = w.id, turn = review.turn](bool ok) { reviewed(id, turn, ok); });
}
QJsonObject Crew::inquiry(const Work &w, const Space &space, const std::vector<Question> &questions,
                          const std::vector<Added> &change, const QJsonArray &tries) const {
    const auto uses = spaces.uses(space, change);
    auto task = reviewTask(questions, change, tries, uses, wishes(w), reminders(w), decided(w.project));
    QJsonArray around;
    for (const auto &[file, text] : spaces.around(space, change, uses))
        around.append(QJsonObject{{"file", file}, {"text", text}});
    if (!around.isEmpty())
        task["around"] = around;
    return task;
}
void Crew::reviewed(int id, int turn, bool ok) {
    const auto found = reviews.find(id);
    auto *w = find(id);
    if (!w || found == reviews.end() || found->second.turn != turn)
        return;
    auto review = std::move(found->second);
    reviews.erase(found);
    meter(id, review);
    if (!ok && ranOut(review.maker, review.errand->kind(), review.errand->trouble()) && !review.again) {
        const auto next = critic(*w);
        if (!next.isEmpty() && usable(next)) {
            review.errand.release()->deleteLater();
            examine(*w);
            return publish();
        }
    }
    const auto space = spaces.find(w->space);
    const bool same = space && spaces.fingerprint(*space) == w->fingerprint;
    std::vector<Finding> round;
    for (const auto &q : review.questions) {
        const auto answer = same
                                ? readAnswer(q, review.change, review.errand->answers(), ok)
                                : Answer{Result::stale, "The files changed while they were being read."};
        if (review.again && (answer.result == Result::error || answer.result == Result::missing))
            continue;
        round.push_back(
            finding(*w, q.rule, q.part, answer.result, review.who, answer.note, answer.places));
    }
    if (const auto said = review.errand->trouble(); !said.isEmpty())
        trouble = said;
    review.errand.release()->deleteLater();
    judge(round);
    store.note(id, review.who,
               !ok || !same             ? "could not check"
               : review.again           ? "read what was tried"
               : review.maker.isEmpty() ? "checked"
                                        : "checked with " + called(review.maker));
    if (rally(*w))
        return;
    gather();
    publish();
}
bool Crew::open(const Work &w) const {
    return w.phase == Phase::ended && w.ending == Ending::finished && !examining(w.id);
}
bool Crew::unchanged(Work &w) {
    const auto space = spaces.find(w.space);
    if (space && !w.fingerprint.isEmpty() && spaces.fingerprint(*space) == w.fingerprint)
        return true;
    trouble = "The files changed after they were checked, so they're being checked again.";
    examine(w);
    return false;
}
void Crew::answered(Work &w) {
    store.note(w.id, "You", "answered");
    if (!ready(w) && merged.value("jobs").toList().contains(w.id))
        forget();
}
void Crew::check(int id) {
    auto *w = find(id);
    if (w && w->phase == Phase::ended && w->ending == Ending::failed) {
        w->ending = Ending::finished;
        store.note(id, "You", "asked for a check");
    }
    if (!w || !open(*w))
        return;
    trouble.clear();
    if (book(*w).lost) {
        store.save(*w);
        return publish();
    }
    const auto asked = policy::checked(book(*w).profile, scope(*w));
    const bool read = std::ranges::all_of(asked, [&](Id rule) {
        const auto check = book(*w).profile[static_cast<size_t>(rule)].check;
        const auto result = outcome(*w, rule);
        return !judged(check) || result == Result::pass || result == Result::fail ||
               result == Result::unsure;
    });
    if (!read || practising(w->project) || !testable(book(*w)) || tested(book(*w), scope(*w)).empty())
        examine(*w);
    else if (unchanged(*w))
        test(*w);
    if (merged.value("jobs").toList().contains(id))
        forget();
    publish();
}
bool Crew::settleable(const Work &w, Id rule) const {
    const auto check = book(w).profile[static_cast<size_t>(rule)].check;
    const auto *last = latest(w, rule, 0);
    return judged(check) || (check == Check::behavior && last && last->fingerprint == w.fingerprint &&
                             (last->result == Result::unsure || last->who == "You"));
}
void Crew::settle(int id, int rule, int part, bool met) {
    auto *w = find(id);
    if (!w || !open(*w) || rule < 0 || rule > int(Id::review))
        return;
    const auto asked = policy::checked(book(*w).profile, scope(*w));
    if (std::ranges::find(asked, Id(rule)) == asked.end() || !settleable(*w, Id(rule)) || part < 0 ||
        part >= parts(*w, Id(rule)).size())
        return;
    trouble.clear();
    if (unchanged(*w)) {
        judge({finding(*w, Id(rule), part, met ? Result::pass : Result::fail, "You")});
        answered(*w);
        gather();
    }
    publish();
}
void Crew::tick(int id, int step, bool worked) {
    auto *w = find(id);
    if (!w || !open(*w) || step < 0 || step >= int(book(*w).steps.size()))
        return;
    const auto &rules = book(*w);
    trouble.clear();
    if (unchanged(*w)) {
        std::vector<Finding> round;
        for (const auto rule : policy::checked(rules.profile, scope(*w)))
            if (rules.profile[static_cast<size_t>(rule)].check == Check::manual)
                round.push_back(
                    finding(*w, rule, step, worked ? Result::pass : Result::fail, "You",
                            worked ? rules.steps[static_cast<size_t>(step)].expected : QString()));
        if (!round.empty()) {
            judge(round);
            answered(*w);
        }
    }
    publish();
}
policy::Decision Crew::verdict(const Work &w) const {
    if (!w.revision || book(w).lost)
        return {policy::Verdict::unverified, false};
    const auto run =
        w.phase == Phase::running     ? policy::Run::running
        : w.ending == Ending::failed  ? policy::Run::failed
        : w.ending == Ending::stopped ? policy::Run::cancelled
        : w.ending == Ending::finished || w.ending == Ending::accepted || w.ending == Ending::proposed
            ? policy::Run::succeeded
            : policy::Run::unknown;
    const auto &rules = book(w).profile;
    policy::Findings all;
    for (const auto id : policy::checked(rules, scope(w)))
        all[id] = outcome(w, id);
    return policy::judge(rules, scope(w), run, all);
}
bool Crew::ready(const Work &w) const {
    return open(w) && !strays.contains(w.id) && !asks.contains(w.id) && !tripped(w) &&
           verdict(w).verdict == policy::Verdict::verified;
}
QString Crew::standing(const Work &w) const {
    if (w.phase == Phase::queued)
        return "waiting";
    if (w.phase == Phase::running)
        return "working";
    if (w.phase == Phase::paused)
        return !holdup(w).isEmpty() ? "held" : w.ending == Ending::stopped ? "paused" : "lost";
    if (w.ending != Ending::finished)
        return w.ending == Ending::accepted   ? "kept"
               : w.ending == Ending::proposed ? "reviewing"
               : w.ending == Ending::dropped  ? "left out"
                                              : "failed";
    if (examining(w.id))
        return asks.contains(w.id) ? "permit" : "checking";
    if (strays.contains(w.id))
        return "strayed";
    if (ready(w))
        return std::ranges::any_of(policy::checked(book(w).profile, scope(w)),
                                   [&](Id id) {
                                       const auto result = outcome(w, id);
                                       return book(w).profile[static_cast<size_t>(id)].mode ==
                                                  Mode::warn &&
                                              result != Result::pass && result != Result::unsupported;
                                   })
                   ? "warned"
                   : "done";
    if (tripped(w))
        return "broken";
    if (book(w).lost)
        return "ruleless";
    const auto &rules = book(w).profile;
    QString worst = asks.contains(w.id) ? "permit" : "untested";
    const auto raise = [&](const QString &next) {
        static const QStringList order{"untested", "unchecked", "ticking", "asking", "permit"};
        if (order.indexOf(next) > order.indexOf(worst))
            worst = next;
    };
    for (const auto id : policy::checked(rules, scope(w))) {
        const auto &setting = rules[static_cast<size_t>(id)];
        if (setting.mode != Mode::require)
            continue;
        const auto result = outcome(w, id);
        if (result == Result::fail)
            return "broken";
        if (setting.check == Check::behavior && asks.contains(w.id))
            raise("permit");
        else if (result == Result::unsure)
            raise("asking");
        else if (result != Result::pass && result != Result::unsupported)
            raise(setting.check == Check::manual ? "ticking" : "unchecked");
    }
    return worst;
}
QString Crew::overruled(const Work &w, Id rule, int part) const {
    const auto *last = latest(w, rule, part);
    if (!last || last->who != "You" || !judged(book(w).profile[static_cast<size_t>(rule)].check))
        return {};
    const auto &past = findings.at(w.id);
    const auto before = std::find_if(past.rbegin(), past.rend(), [&](const Finding &f) {
        return f.rule == rule && f.part == part && f.who != "You" && f.fingerprint == w.fingerprint;
    });
    return before != past.rend() && before->result != last->result &&
                   (before->result == Result::pass || before->result == Result::fail)
               ? before->who
               : QString();
}
int Crew::doubts(const Work &w, Id rule) const {
    return static_cast<int>(std::ranges::count_if(works, [&](const Work &one) {
        if (one.project != w.project || one.revision != w.revision)
            return false;
        const auto count = static_cast<int>(parts(one, rule).size());
        for (int part = 0; part < count; ++part)
            if (!overruled(one, rule, part).isEmpty() && latest(one, rule, part)->result == Result::pass)
                return true;
        return false;
    }));
}
QVariantList Crew::proof(const Work &w) const {
    QVariantList all;
    if (!w.revision || book(w).lost)
        return all;
    const auto &rules = book(w);
    for (const auto id : policy::checked(rules.profile, scope(w))) {
        const auto &setting = rules.profile[static_cast<size_t>(id)];
        const auto names = parts(w, id);
        QVariantList lines;
        bool differed = false;
        for (int part = 0; part < names.size(); ++part) {
            const auto result = outcome(w, id, part);
            const auto *last = latest(w, id, part);
            if ((result == Result::missing || result == Result::unsupported) && last &&
                (setting.check != Check::behavior || last->note.isEmpty()))
                last = nullptr;
            const auto over = last ? overruled(w, id, part) : QString();
            differed = differed || (!over.isEmpty() && last->result == Result::pass);
            lines.append(QVariantMap{{"text", names[part]},
                                     {"expected", setting.check == Check::manual
                                                      ? rules.steps[static_cast<size_t>(part)].expected
                                                      : QString()},
                                     {"result", int(result)},
                                     {"who", last ? last->who : QString()},
                                     {"note", last ? last->note : QString()},
                                     {"places", last ? last->places : QStringList()},
                                     {"over", over}});
        }
        all.append(QVariantMap{{"rule", int(id)},
                               {"mode", int(setting.mode)},
                               {"check", int(setting.check)},
                               {"judged", judged(setting.check)},
                               {"yours", settleable(w, id)},
                               {"doubted", differed ? doubts(w, id) : 0},
                               {"result", int(outcome(w, id))},
                               {"parts", lines}});
    }
    return all;
}
}
