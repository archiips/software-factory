#include "crew.hpp"
#include "secrets.hpp"
#include "verdicts.hpp"
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <algorithm>
#include <ranges>
namespace live {
namespace {
using office::Ending;
using office::Hold;
using office::Phase;
using office::Work;
using policy::Result;
constexpr int most = 4;
QString explain(Refusal refusal) {
    switch (refusal) {
    case Refusal::unsaved:
        return "The project has unsaved changes. Commit or undo them first.";
    case Refusal::moved:
        return "The project changed after this was combined. Combine again.";
    case Refusal::notOurs:
        return "A work folder was moved or changed outside the app, so it was left alone.";
    case Refusal::leftovers:
        return "A work folder still has files in it, so it was kept.";
    case Refusal::notRepository:
        return "Bots need a git project with at least one commit, opened at its top folder.";
    default:
        return "Git could not finish that. Nothing was deleted.";
    }
}
}
const QStringList &Crew::people() {
    static const QStringList names{"Ada", "Bo", "Cleo"};
    return names;
}
Crew::Crew(const QString &database, const QString &root, Runtime program, const QString &rules,
           std::vector<Maker> hands, Post courierPost)
    : store(database), spaces(root + "/jobs"), folder(root + "/practice"), agent(std::move(program)),
      makers(std::move(hands)), pantry(root + "/packages"), proofs(root + "/proof"),
      references(root + "/references"), post(std::move(courierPost)) {
    closing.setSingleShot(true);
    connect(&closing, &QTimer::timeout, this, [this] {
        if (exams.empty() && probes.empty())
            chrome.reset();
        else
            closing.start();
    });
    copied = !QDir(QFileInfo(database).path() + "/copies").isEmpty();
    clearRooms();
    if (!Workspaces::sample(folder, "README.md", "# Practice\n\nA safe place to try jobs.\n"))
        trouble = "The practice project could not be created.";
    folder = QFileInfo(folder).canonicalFilePath();
    office::enrollPractice(store);
    if (!rules.isEmpty())
        office = std::make_unique<office::Store>(rules);
    survey();
    project = store.setting("project");
    if (std::ranges::find(sites, project, &office::Project::id) == sites.end())
        project = office::practiceProject();
    works = store.works();
    for (auto &w : works)
        if (w.phase == Phase::running) {
            w.phase = Phase::paused;
            w.ending = Ending::unknown;
            store.save(w);
            store.note(w.id, w.owner, "interrupted");
        }
    for (const auto &finding : store.findings())
        findings[finding.work].push_back(finding);
    std::vector<office::Finding> cut;
    for (const auto &w : works)
        for (const auto &[key, last] : [&] {
                 std::map<std::pair<policy::Id, int>, office::Finding> newest;
                 for (const auto &finding : findings[w.id])
                     newest.insert_or_assign({finding.rule, finding.part}, finding);
                 return newest;
             }())
            if (last.result == Result::running) {
                cut.push_back(last);
                cut.back().result = Result::error;
                cut.back().note = "The check was cut off when the app closed.";
            }
    judge(cut);
    settleIn();
    for (const auto &w : works)
        if (const auto space = spaces.find(w.space);
            space && w.phase == Phase::ended && w.ending == Ending::finished)
            if (const auto files = spaces.changed(*space))
                notice(w, *files);
    connect(&vigil, &Vigil::sleeping, this, &Crew::doze);
    connect(&vigil, &Vigil::woken, this, &Crew::wake);
    connect(&beat, &QTimer::timeout, this, &Crew::follow);
    beat.start(61000);
    aftermath();
    follow();
    gather();
    sweep();
}
Crew::~Crew() {
    while (!readings.empty())
        unread(readings.begin()->first);
    halt();
}
bool Crew::practising(const QString &where) const {
    return where == office::practiceProject();
}
const office::Store &Crew::shelf(const QString &where) const {
    return practising(where) || !office ? store : *office;
}
QString Crew::home(const QString &where) const {
    if (practising(where))
        return folder;
    const auto site = std::ranges::find(sites, where, &office::Project::id);
    return site == sites.end() ? QString() : site->folder;
}
QString Crew::slot(const QString &name) const {
    return practising(project) ? name : name + ":" + project;
}
int Crew::elsewhere() const {
    int count = 0;
    for (const auto &w : works)
        count += w.project != project && (runs.contains(w.id) || examining(w.id));
    return count;
}
void Crew::survey() {
    sites.clear();
    for (const auto &site : store.projects())
        if (practising(site.id))
            sites.push_back(site);
    if (!office)
        return;
    const auto known = store.projects();
    for (const auto &site : office->projects()) {
        if (site.folder.startsWith("sample:"))
            continue;
        if (std::ranges::find(known, site.id, &office::Project::id) == known.end())
            store.enroll(site);
        sites.push_back(site);
    }
}
void Crew::settleIn() {
    plan.reset();
    update.reset();
    hitch.clear();
    clash.clear();
    recall();
    merged = QJsonDocument::fromJson(store.setting(slot("combined")).toUtf8()).object().toVariantMap();
    pulls = recorded(project);
    round = 0;
    lately.clear();
    if (trip.watching)
        courier.reset();
    learn();
    fade();
    weigh();
    guided = !practising(project) && readGuide(home(project), "HEAD").found;
    retest();
}
void Crew::look() {
    survey();
    surveyed.clear();
    learn();
    weigh();
    follow();
    publish();
}
void Crew::choose(const QString &where) {
    survey();
    if (thinking() || where == project ||
        std::ranges::find(sites, where, &office::Project::id) == sites.end())
        return publish();
    trouble.clear();
    project = where;
    browsing = false;
    attic.clear();
    store.setting("project", project);
    settleIn();
    aftermath();
    follow();
    gather();
    ponder(project);
    publish();
}
Work *Crew::find(int id) {
    const auto w = std::ranges::find(works, id, &Work::id);
    return w == works.end() ? nullptr : &*w;
}
std::vector<office::Job> Crew::board(int resumed, bool strict) const {
    std::vector<office::Job> jobs;
    for (const auto &w : works) {
        if (w.phase == Phase::queued && w.id != resumed && !flows.contains(w.project) &&
            (strict || w.project != project))
            continue;
        office::Job job{w.id, w.project.toStdString(), w.owner.toStdString(), {}, w.phase};
        for (const auto &path : w.paths)
            job.paths.push_back(path.toStdString());
        for (const auto &who : w.contributors)
            job.contributors.insert(who.toStdString());
        if (w.id == resumed && job.phase == Phase::paused)
            job.phase = Phase::queued;
        jobs.push_back(std::move(job));
    }
    return jobs;
}
bool Crew::enlist(const std::vector<Draft> &drafts, bool planned) {
    std::vector<Work> fresh;
    store.transaction([&] {
        for (const auto &draft : drafts) {
            bool ok = false;
            Work w;
            w.project = project;
            w.title = draft.title;
            w.goal = draft.goal;
            w.owner = draft.owner;
            w.paths = tidyPaths(draft.paths, ok);
            w.expects = draft.expects;
            w.bug = draft.bug;
            auto choice = draft;
            choice.maker = allowed(project).contains(draft.maker) ? draft.maker : QString();
            if (const auto all = menu(project); !all.empty() || hired().isEmpty())
                live::fit(choice, all);
            w.maker = choice.maker;
            w.model = choice.model;
            w.effort = choice.effort;
            w.id = store.add(w);
            if (planned && !plan->own)
                store.note(w.id, "Chief", "suggested");
            if (planned && !plan->own && plan->limits.isEmpty())
                store.setting("roam:" + QString::number(w.id), "yes");
            if (planned)
                store.setting("clip:" + QString::number(w.id), store.setting(slot("clips")));
            store.note(w.id, "You", "created");
            fresh.push_back(w);
        }
        if (planned) {
            store.setting(slot("plan"), "");
            store.setting(slot("clips"), "");
        }
    });
    works.insert(works.end(), fresh.begin(), fresh.end());
    return !fresh.empty();
}
void Crew::add(const QVariantMap &job) {
    const auto draft = readDraft(job);
    trouble = flaw(draft, people(), {});
    if (!trouble.isEmpty())
        return publish();
    enlist({draft}, false);
    pump();
}
void Crew::addPractice() {
    if (!practising(project))
        return;
    const auto busy = std::ranges::any_of(works, [&](const Work &w) {
        return w.project == project && (w.phase != Phase::ended || w.ending == Ending::finished);
    });
    if (busy)
        return;
    trouble.clear();
    enlist({{"Write the welcome note",
             "Greet new people in one friendly paragraph.",
             "Ada",
             {"welcome.md"},
             {"It greets new people"}},
            {"List the opening hours",
             "Write down when the shop is open, and tidy up nearby files.",
             "Bo",
             {"hours.md"},
             {"It says when the shop is open"}},
            {"Reword the welcome note",
             "Make the greeting shorter.",
             "Cleo",
             {"welcome.md"},
             {"It's shorter"}},
            {"Draft the first post",
             "Announce the new shop.",
             "Cleo",
             {"posts/first.md"},
             {"It announces the shop", "It feels exciting to read"}},
            {"Add up the prices",
             "Work out the total of a basket.",
             "Ada",
             {"prices.py"},
             {"It adds up a list of prices"}}},
           false);
    pump();
}
void Crew::start() {
    trouble.clear();
    spent.clear();
    survey();
    learn();
    for (auto &w : works)
        if (w.project == project && !holdup(w).isEmpty() &&
            (w.maker.isEmpty() || allowed(project).contains(w.maker))) {
            w.phase = Phase::queued;
            w.ending = Ending::none;
            store.save(w);
        }
    flows.insert(project);
    pump();
}
void Crew::allow(int together) {
    if (together < 1 || together > most)
        return;
    limit = together;
    pump();
}
void Crew::pump() {
    for (const auto &wait : office::schedule(board(0, true), static_cast<size_t>(limit)))
        if (auto *w = find(wait.job); wait.hold == Hold::none && flows.contains(w->project)) {
            if (!w->revision)
                assign(*w);
            if (fit(w->maker).now == Fit::checking) {
                learn();
                continue;
            }
            if (const auto where = w->project; !launch(wait.job)) {
                flows.erase(where);
                const auto site = std::ranges::find(sites, where, &office::Project::id);
                if (where != project && site != sites.end() && !trouble.isEmpty())
                    trouble = site->name + ": " + trouble;
            }
        }
    const auto waits = office::schedule(board(0, true), static_cast<size_t>(limit));
    std::erase_if(flows, [&](const QString &where) {
        bool moving = false;
        bool stuck = false;
        for (const auto &w : works)
            if (w.project == where) {
                const auto wait = std::ranges::find(waits, w.id, &office::Wait::job);
                moving =
                    moving || w.phase == Phase::running ||
                    (w.phase == Phase::queued && (wait == waits.end() || wait->hold != Hold::overlap));
                stuck = stuck || !holdup(w).isEmpty();
            }
        return !moving && (stuck || std::ranges::none_of(works, [&](const Work &w) {
                               return w.project == where && w.phase == Phase::queued;
                           }));
    });
    publish();
}
bool Crew::launch(int id) {
    auto *w = find(id);
    auto jobs = board(id);
    if (!w || runs.contains(id) || !office::begin(jobs, id, static_cast<size_t>(limit)))
        return false;
    const int revision = w->revision ? w->revision : shelf(w->project).revision(w->project);
    const auto site = std::ranges::find(sites, w->project, &office::Project::id);
    if (!revision || site == sites.end() || site->readOnly) {
        trouble = "Turn on this project's rules first.";
        return false;
    }
    if (w->revision && book(*w).lost) {
        trouble = "The rules this job started with are gone. Leave it out and add it again.";
        return false;
    }
    if (!w->revision)
        assign(*w);
    if (!w->maker.isEmpty() && !allowed(w->project).contains(w->maker)) {
        trouble = called(w->maker) + " isn't allowed to work on this project any more.";
        return false;
    }
    if (const auto why = obstacle(w->maker); !why.isEmpty()) {
        trouble = why;
        return false;
    }
    std::optional<Space> space;
    if (!w->space.isEmpty())
        space = spaces.find(w->space);
    if (!space) {
        Space made;
        const auto name = "job-" + QString::number(id);
        const auto refusal =
            w->space.isEmpty() ? spaces.prepare(home(w->project), name, made) : Refusal::notOurs;
        if (refusal != Refusal::none) {
            trouble = explain(refusal);
            return false;
        }
        space = made;
        w->space = name;
    }
    const auto sofar = w->revision ? handover(*w, *space) : QJsonObject{};
    w->revision = revision;
    w->phase = Phase::running;
    w->ending = Ending::none;
    w->fingerprint.clear();
    const auto fixes = repairs(*w);
    store.save(*w);
    store.note(id, w->owner, w->maker.isEmpty() ? "worked" : "worked with " + called(w->maker));
    if (!w->contributors.contains(w->owner))
        w->contributors.append(w->owner);
    logs[id].clear();
    strays.erase(id);
    auto &run = runs[id];
    run.pipe = std::make_unique<Transport>();
    run.clock.start();
    run.from = spaces.fingerprint(*space);
    auto *pipe = run.pipe.get();
    const auto rules = QString::fromStdString(policy::brief(book(*w).profile, scope(*w)));
    const auto guide = readGuide(space->source, space->base);
    QJsonObject task{{"title", w->title},
                     {"goal", w->goal},
                     {"rules", rules},
                     {"expects", QJsonArray::fromStringList(w->expects)},
                     {"fixes", fixes},
                     {"paths", QJsonArray::fromStringList(w->paths)},
                     {"model", w->model},
                     {"effort", w->effort},
                     {"tested", testable(book(*w))},
                     {"guided", !w->maker.isEmpty() && guide.found},
                     {"tool", guide.tool},
                     {"wishes", QJsonArray::fromStringList(wishes(*w))},
                     {"reminders", QJsonArray::fromStringList(reminders(*w))},
                     {"decided", QJsonArray::fromStringList(decided(w->project))},
                     {"sofar", sofar}};
    equip(task, w->project, "clip:" + QString::number(id));
    connect(pipe, &Transport::started, this, [pipe, task] {
        if (!pipe->send(task))
            pipe->stop();
    });
    connect(pipe, &Transport::message, this, [this, id](const QJsonObject &frame) {
        const auto found = runs.find(id);
        const auto *w = find(id);
        if (!w || found == runs.end() || found->second.stopping)
            return;
        const auto type = frame["type"].toString();
        if (type == "step") {
            auto &log = logs[id];
            log.append(plain(frame["text"].toString(), 120));
            if (log.size() > 40)
                log.removeFirst();
        } else if (type == "trouble") {
            found->second.trouble = plain(frame["text"].toString(), 200);
            found->second.kind = frame["kind"].toString();
        } else if (type == "usage")
            found->second.usage = frame;
        else if (type == "summary")
            store.note(id, w->owner, "said: " + plain(frame["text"].toString(), 900));
        else if (type == "done") {
            found->second.finished = frame["ok"].toBool();
            found->second.failed = !frame["ok"].toBool();
        }
        publish();
    });
    connect(
        pipe, &Transport::ended, this, [this, id](bool clean) { ended(id, clean); },
        Qt::QueuedConnection);
    const auto hands = runtime(w->maker);
    pipe->launch(hands.binary, hands.args, space->tree,
                 {"FACTORY_DATA=" + space->data, "FACTORY_PORT=" + QString::number(space->port)},
                 hands.patience);
    return true;
}
void Crew::ended(int id, bool clean) {
    const auto found = runs.find(id);
    auto *w = find(id);
    if (found == runs.end() || !w)
        return;
    const bool finished = found->second.finished && clean;
    const bool failed = found->second.failed;
    const bool stopping = found->second.stopping;
    const auto why = stopping || finished || failed  ? QString()
                     : found->second.pipe->expired() ? "It took too long, so it was paused."
                                                     : found->second.trouble;
    if (!found->second.trouble.isEmpty()) {
        trouble = found->second.trouble;
        const bool out = ranOut(w->maker, found->second.kind, trouble);
        if (!out || !usable(lead(w->project)))
            flows.erase(w->project);
    }
    meter(id, w->owner, "work", w->maker, found->second.clock, found->second.usage);
    const auto from = found->second.from;
    found->second.pipe.release()->deleteLater();
    runs.erase(found);
    if (stopping || (!finished && !failed)) {
        w->phase = Phase::paused;
        w->ending = stopping || !why.isEmpty() ? Ending::stopped : Ending::unknown;
    } else {
        w->phase = Phase::ended;
        w->ending = finished ? Ending::finished : Ending::failed;
    }
    store.save(*w);
    store.note(id, w->owner,
               stopping         ? "stopped"
               : finished       ? "finished"
               : failed         ? "failed"
               : !why.isEmpty() ? "held: " + why
                                : "lost");
    if (w->ending == Ending::finished)
        examine(*w);
    if (const auto space = spaces.find(w->space);
        w->ending == Ending::failed && !w->maker.isEmpty() && space &&
        (spaces.fingerprint(*space) != from ? nudge(*w, "asked again") : insist(*w)))
        return;
    pump();
}
QJsonArray Crew::repairs(const Work &w) const {
    QJsonArray fixes;
    for (const auto id : policy::checked(book(w).profile, scope(w)))
        for (int part = 0; part < parts(w, id).size(); ++part) {
            const auto *last = latest(w, id, part);
            const bool gap = last && last->result == Result::missing && !last->note.isEmpty() &&
                             book(w).profile[static_cast<size_t>(id)].check == policy::Check::behavior;
            if (!last || (last->result != Result::fail && !gap))
                continue;
            if (book(w).profile[static_cast<size_t>(id)].check == policy::Check::behavior &&
                !practising(w.project)) {
                fixes.append(QJsonObject{{"rule", QString::fromStdString(policy::name(id))},
                                         {"what", last->note},
                                         {"command", book(w).label},
                                         {"output", last->places.join('\n')}});
                continue;
            }
            QJsonObject fix{{"rule", QString::fromStdString(policy::name(id))},
                            {"what", parts(w, id)[part]},
                            {"places", QJsonArray::fromStringList(last->places)}};
            if (!last->note.isEmpty())
                fix["why it isn't met"] = last->note;
            fixes.append(fix);
        }
    if (const auto seen = tryout(w.id); seen["result"].toInt() == int(Result::fail)) {
        fixes.append(QJsonObject{
            {"rule", "The project guide in .factory must keep working"},
            {"what", seen["note"]},
            {"output", QStringList(seen["output"].toVariant().toStringList()).join('\n').right(4000)}});
    }
    return fixes;
}
void Crew::notice(const Work &w, const QStringList &files) {
    strays.erase(w.id);
    const auto space = spaces.find(w.space);
    const bool explained = space && !w.maker.isEmpty() && readGuide(space->source, space->base).found;
    for (const auto &file : files)
        if (!covered(file, w.paths) && !(explained && describes(file)))
            strays[w.id].append(file);
}
void Crew::pause(int id) {
    const auto run = runs.find(id);
    if (run == runs.end() || run->second.stopping)
        return;
    run->second.stopping = true;
    run->second.pipe->stop();
    publish();
}
void Crew::resume(int id) {
    trouble.clear();
    const auto *w = find(id);
    if (!w || w->phase != Phase::paused)
        return;
    spent.erase(w->maker);
    if (!launch(id) && trouble.isEmpty())
        trouble = "There's no free spot, or another job needs those files first.";
    publish();
}
void Crew::hand(int id, const QString &owner) {
    auto *w = find(id);
    if (!w || !people().contains(owner) || !shelf(w->project).revision(w->project))
        return;
    auto jobs = board();
    const auto job = std::ranges::find(jobs, id, &office::Job::id);
    if (!office::transfer(*job, owner.toStdString()))
        return;
    store.note(id, w->owner, "handed over");
    w->owner = owner;
    store.save(*w);
    store.note(id, owner, "took over");
    publish();
}
void Crew::widen(int id) {
    auto *w = find(id);
    if (!w || !strays.contains(id) || w->phase != Phase::ended)
        return;
    trouble.clear();
    if (std::ranges::any_of(strays[id], [](const QString &file) { return hush(file) != file; })) {
        trouble =
            "One of those files has a key in its name, so it can't be allowed. Leave this job out, "
            "then replace that key.";
        return publish();
    }
    auto wider = board();
    const auto job = std::ranges::find(wider, id, &office::Job::id);
    for (const auto &file : strays[id])
        job->paths.push_back(file.toStdString());
    for (const auto &other : wider)
        if (other.id != id && (other.phase == Phase::running || other.phase == Phase::paused) &&
            office::overlaps(*job, other)) {
            trouble = "Another job is using those files right now. Wait for it to end.";
            return publish();
        }
    w->paths += strays[id];
    strays.erase(id);
    store.save(*w);
    store.note(id, "You", "allowed more files");
    if (const auto space = spaces.find(w->space);
        !space || w->fingerprint.isEmpty() || spaces.fingerprint(*space) != w->fingerprint)
        examine(*w);
    publish();
}
void Crew::drop(int id) {
    auto *w = find(id);
    if (!w || w->phase == Phase::running || w->ending == Ending::accepted ||
        w->ending == Ending::proposed || away(id))
        return;
    trouble.clear();
    clash.clear();
    if (const auto reading = reviews.find(id); reading != reviews.end()) {
        std::vector<office::Finding> skipped;
        for (const auto &q : reading->second.questions)
            skipped.push_back(
                {0, id, q.rule, q.part, Result::skipped, reading->second.who, {}, {}, w->fingerprint});
        meter(id, reading->second);
        reviews.erase(reading);
        judge(skipped);
    }
    unprobe(id);
    if (exams.erase(id) > 0)
        mark(*w, {Result::skipped});
    asks.erase(id);
    invigilate();
    w->phase = Phase::ended;
    w->ending = Ending::dropped;
    store.save(*w);
    store.note(id, "You", "left out");
    if (merged.value("jobs").toList().contains(id)) {
        forget();
    }
    pump();
}
QStringList Crew::wishes(const Work &w) const {
    QStringList all;
    for (const auto &n : store.notes(w.id))
        if (n.who == "You" && n.event.startsWith("wants: "))
            all.append(n.event.mid(7));
    if (!aside.isEmpty())
        all.append(aside);
    return all;
}
void Crew::redo(int id, const QString &words) {
    auto *w = find(id);
    if (w && w->ending == Ending::proposed)
        return reopen(id, words);
    const bool gaveUp = w && w->phase == Phase::ended && w->ending == Ending::failed;
    const auto wanted = w && !w->maker.isEmpty() ? plain(words, 500) : QString();
    if ((!gaveUp && (!w || !open(*w) || (wanted.isEmpty() && repairs(*w).isEmpty()))) || away(id))
        return;
    trouble.clear();
    clash.clear();
    const auto before = *w;
    w->phase = Phase::paused;
    aside = wanted;
    const bool going = launch(id);
    aside.clear();
    if (!going) {
        *w = before;
        if (trouble.isEmpty())
            trouble = "There's no free spot, or another job needs those files first.";
        return publish();
    }
    if (!wanted.isEmpty())
        store.note(id, "You", "wants: " + wanted);
    regret(before, wanted);
    store.note(id, "You", gaveUp ? "asked again" : "sent back");
    if (merged.value("jobs").toList().contains(id))
        forget();
    publish();
}
void Crew::remember() {
    store.setting(slot("combined"),
                  QJsonDocument(QJsonObject::fromVariantMap(merged)).toJson(QJsonDocument::Compact));
}
void Crew::forget() {
    exams.erase(0);
    unprobe(0);
    asks.erase(0);
    invigilate();
    if (const auto space = spaces.find(merged.value("space").toString()))
        spaces.release(*space);
    merged.clear();
    remember();
}
void Crew::combine() {
    trouble.clear();
    clash.clear();
    std::vector<Space> parts;
    QVariantList ids;
    const auto again = std::ranges::find_if(works, [&](const Work &w) {
        return w.project == project && ready(w) && !reopened(w.id).isEmpty();
    });
    const auto link = again == works.end() ? QString() : reopened(again->id);
    for (auto &w : works) {
        if (w.project != project || !ready(w) || (!link.isEmpty() && w.id != again->id))
            continue;
        const auto space = spaces.find(w.space);
        if (!space || spaces.fingerprint(*space) != w.fingerprint) {
            examine(w);
            trouble = "\"" + w.title + "\" changed after it was checked, so it's being checked again.";
            return publish();
        }
        parts.push_back(*space);
        ids.append(w.id);
    }
    if (parts.empty())
        return;
    forget();
    const int turn = store.setting("turn").toInt() + 1;
    store.setting("turn", QString::number(turn));
    Space made;
    const auto refusal =
        spaces.combine(home(project), "together-" + QString::number(turn), parts, made, clash);
    if (refusal != Refusal::none) {
        if (refusal != Refusal::conflict)
            trouble = explain(refusal);
        return publish();
    }
    save(made, ids);
    const auto files = spaces.changed(made).value_or(QStringList{});
    merged = {{"space", made.id},
              {"base", made.base.left(8)},
              {"jobs", ids},
              {"files", files},
              {"check", int(practising(project) ? inspect(made, files) : whole(made, files))},
              {"revision", shelf(project).revision(project)},
              {"fingerprint", spaces.fingerprint(made)}};
    if (!link.isEmpty())
        merged.insert("renews", link);
    prove();
    if (outbound())
        return offer();
    publish();
}
std::optional<Space> Crew::sound() {
    trouble.clear();
    const auto space = spaces.find(merged.value("space").toString());
    if (!space)
        return std::nullopt;
    if (!practising(project) &&
        std::ranges::any_of(merged.value("jobs").toList(), [&](const QVariant &id) {
            const auto *w = find(id.toInt());
            return !w || w->maker.isEmpty();
        })) {
        trouble = "These bots are pretend, so their work can't be added to a real project.";
        publish();
        return std::nullopt;
    }
    const auto reset = [&](const QString &reason) -> std::optional<Space> {
        trouble = reason;
        forget();
        publish();
        return std::nullopt;
    };
    if (merged.value("revision").toInt() != shelf(project).revision(project))
        return reset("The project rules changed. Combine again to check against the new ones.");
    const auto fingerprint = spaces.fingerprint(*space);
    if (fingerprint.isEmpty() || fingerprint != merged.value("fingerprint").toString())
        return reset("The combined files changed after they were checked. Combine again.");
    if (!practising(project) && !merged.contains("proven"))
        return reset("Combine again so the tests can run on the finished work.");
    if (merged.value("check").toInt() != int(Result::pass) || !merged.value("proven", true).toBool())
        return std::nullopt;
    return space;
}
bool Crew::accept() {
    if (std::ranges::any_of(merged.value("jobs").toList(),
                            [&](const QVariant &id) { return away(id.toInt()); }))
        return false;
    const auto space = sound();
    if (!space)
        return false;
    if (const auto refusal = spaces.accept(*space); refusal != Refusal::none) {
        if (refusal == Refusal::moved)
            forget();
        trouble = explain(refusal);
        publish();
        return false;
    }
    for (const auto &id : merged.value("jobs").toList())
        if (auto *w = find(id.toInt())) {
            w->ending = Ending::accepted;
            store.save(*w);
            store.note(w->id, "You", "accepted");
            if (const auto part = spaces.find(w->space))
                spaces.release(*part);
        }
    forget();
    guided = readGuide(home(project), "HEAD").found;
    weigh();
    publish();
    return true;
}
void Crew::rest(const QString &why) {
    flows.clear();
    for (auto &[id, run] : runs) {
        run.pipe.reset();
        if (auto *w = find(id)) {
            w->phase = Phase::paused;
            w->ending = Ending::stopped;
            store.save(*w);
            meter(id, w->owner, "work", w->maker, run.clock, run.usage);
            store.note(id, w->owner, run.stopping ? "stopped" : "held: " + why);
        }
    }
    runs.clear();
    std::vector<office::Finding> cut;
    for (const auto &[id, review] : reviews)
        if (const auto *w = find(id)) {
            meter(id, review);
            for (const auto &q : review.questions)
                cut.push_back(
                    {0, id, q.rule, q.part, Result::error, review.who, why, {}, w->fingerprint});
        }
    reviews.clear();
    judge(cut);
    while (!probes.empty()) {
        const int id = probes.begin()->first;
        unprobe(id);
        if (const auto *w = find(id))
            unfinished(*w, why);
        else
            proven({Result::error, why});
    }
    std::vector<int> going;
    for (const auto &[id, test] : exams)
        going.push_back(id);
    exams.clear();
    for (const int id : going)
        if (const auto *w = find(id))
            mark(*w, {Result::error, why});
        else
            proven({Result::error, why});
}
void Crew::halt() {
    chief.errand.reset();
    chief.waiting = false;
    courier.reset();
    rest("The app was closed.");
    vigil.keep(false);
}
void Crew::doze() {
    scout.reset();
    musing.errand.reset();
    if (runs.empty() && reviews.empty() && exams.empty() && probes.empty() && !thinking())
        return publish();
    trouble = "The Mac went to sleep, so the bots stopped. Nothing was lost.";
    if (thinking()) {
        chief.errand.reset();
        chief.waiting = false;
        hitch = "The Mac went to sleep before Chief finished. Ask again.";
    }
    Nap cut{flows, {}, {}, {}, {}};
    for (const auto &[id, run] : runs)
        if (!run.stopping)
            cut.runs.insert(id);
    for (const auto &id : reviews | std::views::keys)
        cut.reviews.insert(id);
    for (const auto &id : exams | std::views::keys)
        cut.exams.insert(id);
    for (const auto &id : probes | std::views::keys)
        cut.probes.insert(id);
    rest("The Mac went to sleep.");
    nap = std::move(cut);
    publish();
}
void Crew::wake() {
    const auto cut = std::exchange(nap, std::nullopt);
    if (!cut)
        return;
    trouble.clear();
    for (const int id : cut->runs)
        if (auto *w = find(id); w && w->phase == Phase::paused && !holdup(*w).isEmpty()) {
            w->phase = Phase::queued;
            w->ending = Ending::none;
            store.save(*w);
        }
    flows.insert(cut->flows.begin(), cut->flows.end());
    for (const int id : cut->reviews)
        if (auto *w = find(id); w && open(*w))
            examine(*w);
    for (const int id : cut->exams)
        if (auto *w = find(id); w && open(*w) && unchanged(*w))
            test(*w);
    for (const int id : cut->probes)
        if (auto *w = find(id); w && open(*w)) {
            auto record = current(*w).value_or(QJsonObject{});
            if (record.isEmpty())
                continue;
            record.remove("probed");
            record.remove("gap");
            tried(id, record);
            probe(*w);
        }
    if ((cut->exams.contains(0) || cut->probes.contains(0)) && !merged.isEmpty() && !examining(0))
        prove();
    pump();
    publish();
}
bool Crew::busy() const {
    return !runs.empty() || !reviews.empty() || !exams.empty() || !probes.empty() || thinking() ||
           (courier && !trip.watching);
}
QString Crew::holdup(const std::vector<office::Note> &notes) {
    for (const auto &n : notes | std::views::reverse) {
        if (n.event.startsWith("held: "))
            return n.event.mid(6);
        if (n.event == "interrupted")
            return "The app closed before it finished.";
        if (n.event == "stopped" || n.event == "lost")
            return {};
    }
    return {};
}
QString Crew::holdup(const Work &w) const {
    return w.phase == Phase::paused ? holdup(store.notes(w.id)) : QString();
}
void Crew::publish() {
    vigil.keep(busy());
    emit changed(state());
}
QVariantMap Crew::state() const {
    QVariantList jobs;
    const auto waits = office::schedule(board(), static_cast<size_t>(limit));
    int waiting = 0;
    int complete = 0;
    int running = 0;
    int checking = 0;
    int held = 0;
    const auto maker = hired();
    QStringList team;
    for (const auto &id : allowed(project))
        team.append(called(id));
    QVariantList choices;
    for (const auto &id : allowed(project))
        for (const auto &m : models.contains(id) ? models.at(id) : std::vector<Model>{})
            choices.append(QVariantMap{{"id", m.id},
                                       {"name", m.name},
                                       {"about", m.about},
                                       {"efforts", m.efforts},
                                       {"maker", m.maker}});
    for (const auto &w : works) {
        if (w.project != project)
            continue;
        running += runs.contains(w.id);
        checking += examining(w.id);
        const auto wait = std::ranges::find(waits, w.id, &office::Wait::job);
        const auto run = runs.find(w.id);
        const auto reading = reviews.find(w.id);
        QString behind;
        if (wait != waits.end() && wait->hold == Hold::overlap)
            behind = std::ranges::find(works, wait->behind, &Work::id)->title;
        const auto stray = strays.find(w.id);
        QStringList strayed;
        if (stray != strays.end())
            for (const auto &file : stray->second)
                strayed.append(hush(file));
        const auto log = logs.find(w.id);
        const auto space = spaces.find(w.space);
        QVariantList story;
        const auto notes = store.notes(w.id);
        for (const auto &n : notes)
            if (!n.event.startsWith("used: "))
                story.append(QVariantMap{{"who", n.who}, {"event", n.event}});
        const auto why = w.phase == Phase::paused ? holdup(notes) : QString();
        held += !why.isEmpty() && (w.maker.isEmpty() || allowed(project).contains(w.maker));
        QVariantList spare;
        const bool welcome = w.maker.isEmpty() || allowed(project).contains(w.maker);
        if (w.phase == Phase::paused && !w.maker.isEmpty() && (!why.isEmpty() || !welcome))
            for (const auto &id : others(w))
                spare.append(QVariantMap{{"id", id}, {"name", called(id)}});
        waiting += w.phase == Phase::queued;
        complete += ready(w);
        jobs.append(QVariantMap{{"id", w.id},
                                {"title", w.title},
                                {"goal", w.goal},
                                {"owner", w.owner},
                                {"paths", w.paths},
                                {"phase", int(w.phase)},
                                {"ending", int(w.ending)},
                                {"stopping", run != runs.end() && run->second.stopping},
                                {"hold", wait == waits.end() ? 0 : int(wait->hold)},
                                {"behind", behind},
                                {"why", why},
                                {"steps", log == logs.end() ? QStringList{} : log->second},
                                {"strays", strayed},
                                {"expects", w.expects},
                                {"bug", w.bug},
                                {"maker", called(w.revision || !w.maker.isEmpty() ? w.maker : maker)},
                                {"critic", judgedBy(w)},
                                {"apart", !workers(w).contains(judgedBy(w))},
                                {"others", spare},
                                {"used", bill(notes)},
                                {"welcome", welcome || !w.revision},
                                {"copy", !w.space.isEmpty()},
                                {"model", w.model},
                                {"effort", w.effort},
                                {"standing", standing(w)},
                                {"unexplained", explainable(w, notes)},
                                {"reviewer", reading == reviews.end() ? QString() : reading->second.who},
                                {"tester", probes.contains(w.id) ? probes.at(w.id).who : QString()},
                                {"testing", exams.contains(w.id)},
                                {"tried", shownTryout(current(w).value_or(QJsonObject{}))},
                                {"proof", proof(w)},
                                {"verdict", int(verdict(w).verdict)},
                                {"ready", ready(w)},
                                {"link", link(w.id)},
                                {"revision", w.revision},
                                {"contributors", w.contributors},
                                {"folder", space ? space->tree : QString()},
                                {"story", story}});
    }
    QVariantList places;
    QVariantMap here;
    for (const auto &site : sites) {
        const bool real = !practising(site.id);
        const bool ruled = shelf(site.id).revision(site.id) > 0 && !site.readOnly;
        const QVariantMap place{{"id", site.id},
                                {"name", site.name},
                                {"folder", real ? site.folder : folder},
                                {"real", real},
                                {"ruled", ruled},
                                {"reach", int(reach(site.id))},
                                {"picked", !real || !store.setting("reach:" + site.id).isEmpty()},
                                {"maker", site.id == project ? team.join(" and ") : QString()}};
        if (site.id == project)
            here = place;
        places.append(place);
    }
    return {{"jobs", jobs},
            {"people", people()},
            {"project", here},
            {"projects", places},
            {"elsewhere", elsewhere()},
            {"inbox", inbox()},
            {"opened", opened},
            {"merged", merged},
            {"ask", request()},
            {"tests",
             QJsonDocument::fromJson(store.setting("tests:" + project).toUtf8())["label"].toString()},
            {"guided", guided},
            {"clash", clash},
            {"copied", copied},
            {"trouble", trouble},
            {"makers", roster()},
            {"models", choices},
            {"flowing", flows.contains(project)},
            {"limit", limit},
            {"waiting", waiting},
            {"held", held},
            {"awake", vigil.keeping()},
            {"complete", complete},
            {"checking", checking},
            {"clips", pinned(slot("clips"))},
            {"brand", QVariantMap{{"files", pinned(slot("brand"))},
                                  {"notes", store.setting(slot("style"))},
                                  {"found", found.value(project)}}},
            {"clipped", clipped},
            {"plan", proposal()},
            {"update", report()},
            {"copies", shelves()},
            {"lessons", lessons()},
            {"decisions", settled()},
            {"github", github()},
            {"running", running}};
}
}
