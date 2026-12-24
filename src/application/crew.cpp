#include "crew.hpp"
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStringDecoder>
#include <algorithm>
namespace live {
namespace {
using office::Ending;
using office::Hold;
using office::Phase;
using office::Work;
using policy::Check;
using policy::Id;
using policy::Mode;
using policy::Result;
const QString project = "sample-practice";
constexpr int most = 4;
QString explain(Refusal refusal) {
    switch (refusal) {
    case Refusal::unsaved:
        return "The practice project has unsaved changes. Save or undo them first.";
    case Refusal::moved:
        return "The practice project changed after this was combined. Combine again.";
    case Refusal::notOurs:
        return "A work folder was moved or changed outside the app, so it was left alone.";
    case Refusal::leftovers:
        return "A work folder still has files in it, so it was kept.";
    default:
        return "Git could not finish that. Nothing was deleted.";
    }
}
Result inspect(const Space &space, const QStringList &files) {
    if (files.isEmpty())
        return Result::missing;
    for (const auto &name : files) {
        QFile file(space.tree + "/" + name);
        if (QFileInfo(file.fileName()).isSymLink() || file.size() > (1 << 20) ||
            !file.open(QIODevice::ReadOnly))
            return Result::fail;
        const auto bytes = file.readAll();
        QStringDecoder decoder(QStringDecoder::Utf8);
        const QString text = decoder(bytes);
        if (decoder.hasError() || text.trimmed().isEmpty() || text.contains("<<<<<<<"))
            return Result::fail;
    }
    return Result::pass;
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
}
const QStringList &Crew::people() {
    static const QStringList names{"Ada", "Bo", "Cleo"};
    return names;
}
Crew::Crew(const QString &database, const QString &root, Runtime program)
    : store(database), spaces(root + "/jobs"), folder(root + "/practice"), agent(std::move(program)) {
    if (!Workspaces::sample(folder, "README.md", "# Practice\n\nA safe place to try jobs.\n"))
        trouble = "The practice project could not be created.";
    folder = QFileInfo(folder).canonicalFilePath();
    const auto known = store.projects();
    if (std::ranges::find(known, project, &office::Project::id) == known.end())
        store.enroll({project, "Practice", "sample:practice", false});
    store.activate(project, 0, {{Id::boundaries, {Mode::off, Check::none}}},
                   "Practice files don't depend on each other",
                   R"({"behavior":{"kind":"sample","target":"files","label":"Practice file check"}})");
    if (const int saved = store.setting("limit").toInt(); saved >= 1 && saved <= most)
        limit = saved;
    works = store.works();
    for (auto &w : works)
        if (w.phase == Phase::running) {
            w.phase = Phase::paused;
            w.ending = Ending::unknown;
            store.save(w);
            store.note(w.id, w.owner, "interrupted");
        }
    merged = QJsonDocument::fromJson(store.setting("combined").toUtf8()).object().toVariantMap();
    for (const auto &w : works)
        if (const auto space = spaces.find(w.space);
            space && w.phase == Phase::ended && w.ending == Ending::finished)
            if (const auto files = spaces.changed(*space))
                for (const auto &file : *files)
                    if (!covered(file, w.paths))
                        strays[w.id].append(file);
}
Crew::~Crew() {
    halt();
}
Work *Crew::find(int id) {
    const auto w = std::ranges::find(works, id, &Work::id);
    return w == works.end() ? nullptr : &*w;
}
std::vector<office::Job> Crew::board(int resumed) const {
    std::vector<office::Job> jobs;
    for (const auto &w : works) {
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
void Crew::add(const QString &title, const QString &goal, const QString &owner,
               const QStringList &paths) {
    trouble.clear();
    QStringList clean;
    for (const auto &path : paths) {
        const auto tidy = office::tidyPath(path.trimmed().toStdString());
        if (!tidy || tidy->empty() || QString::fromStdString(*tidy).startsWith(".git") ||
            path.contains('\n')) {
            trouble = "Use file names inside the project, like notes/plan.md.";
            return publish();
        }
        clean.append(QString::fromStdString(*tidy));
    }
    if (title.trimmed().isEmpty() || clean.isEmpty() || !people().contains(owner)) {
        trouble = "A job needs a name, an agent and at least one file.";
        return publish();
    }
    Work w;
    w.project = project;
    w.title = title.trimmed().left(80);
    w.goal = goal.trimmed().left(1000);
    w.owner = owner;
    w.paths = clean;
    w.id = store.add(w);
    store.note(w.id, "You", "created");
    works.push_back(w);
    pump();
}
void Crew::addPractice() {
    const auto busy = std::ranges::any_of(
        works, [](const Work &w) { return w.phase != Phase::ended || w.ending == Ending::finished; });
    if (busy)
        return;
    add("Write the welcome note", "Greet new people in one friendly paragraph.", "Ada", {"welcome.md"});
    add("List the opening hours", "Write down when the shop is open, and tidy up nearby files.", "Bo",
        {"hours.md"});
    add("Reword the welcome note", "Make the greeting shorter.", "Cleo", {"welcome.md"});
    add("Draft the first post", "Announce the new shop.", "Cleo", {"posts/first.md"});
}
void Crew::start() {
    trouble.clear();
    flowing = true;
    pump();
}
void Crew::allow(int together) {
    if (together < 1 || together > most)
        return;
    limit = together;
    store.setting("limit", QString::number(limit));
    pump();
}
void Crew::pump() {
    if (flowing)
        for (const auto &wait : office::schedule(board(), static_cast<size_t>(limit)))
            if (wait.hold == Hold::none && !launch(wait.job)) {
                flowing = false;
                break;
            }
    publish();
}
bool Crew::launch(int id) {
    auto *w = find(id);
    auto jobs = board(id);
    if (!w || runs.contains(id) || !office::begin(jobs, id, static_cast<size_t>(limit)))
        return false;
    std::optional<Space> space;
    if (!w->space.isEmpty())
        space = spaces.find(w->space);
    if (!space) {
        Space made;
        const auto name = "job-" + QString::number(id);
        const auto refusal = w->space.isEmpty() ? spaces.prepare(folder, name, made) : Refusal::notOurs;
        if (refusal != Refusal::none) {
            trouble = explain(refusal);
            return false;
        }
        space = made;
        w->space = name;
    }
    if (!w->revision)
        w->revision = store.revision(project);
    w->phase = Phase::running;
    w->ending = Ending::none;
    w->check = Result::missing;
    w->fingerprint.clear();
    store.save(*w);
    store.note(id, w->owner, "worked");
    if (!w->contributors.contains(w->owner))
        w->contributors.append(w->owner);
    logs[id].clear();
    strays.erase(id);
    auto &run = runs[id];
    run.pipe = std::make_unique<Transport>();
    auto *pipe = run.pipe.get();
    const auto rules = QString::fromStdString(
        policy::brief(store.snapshot(w->project, w->revision), policy::Scope::code));
    const QJsonObject task{{"title", w->title},
                           {"goal", w->goal},
                           {"rules", rules},
                           {"paths", QJsonArray::fromStringList(w->paths)}};
    connect(pipe, &Transport::started, this, [pipe, task] {
        if (!pipe->send(task))
            pipe->stop();
    });
    connect(pipe, &Transport::message, this, [this, id](const QJsonObject &frame) {
        const auto found = runs.find(id);
        if (found == runs.end() || found->second.stopping)
            return;
        const auto type = frame["type"].toString();
        if (type == "step") {
            auto &log = logs[id];
            log.append(frame["text"].toString().simplified().left(120));
            if (log.size() > 40)
                log.removeFirst();
        } else if (type == "done") {
            found->second.finished = frame["ok"].toBool();
            found->second.failed = !frame["ok"].toBool();
        }
        publish();
    });
    connect(
        pipe, &Transport::ended, this, [this, id](bool clean) { ended(id, clean); },
        Qt::QueuedConnection);
    pipe->launch(agent.binary, agent.args, space->tree,
                 {"FACTORY_DATA=" + space->data, "FACTORY_PORT=" + QString::number(space->port)});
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
    found->second.pipe.release()->deleteLater();
    runs.erase(found);
    if (stopping || (!finished && !failed)) {
        w->phase = Phase::paused;
        w->ending = stopping ? Ending::stopped : Ending::unknown;
    } else {
        w->phase = Phase::ended;
        w->ending = finished ? Ending::finished : Ending::failed;
        if (finished)
            judge(*w);
    }
    store.save(*w);
    store.note(id, w->owner, stopping ? "stopped" : finished ? "finished" : failed ? "failed" : "lost");
    pump();
}
void Crew::judge(Work &w) {
    strays.erase(w.id);
    w.check = Result::error;
    w.fingerprint.clear();
    const auto space = spaces.find(w.space);
    if (!space || spaces.commit(*space, w.title) != Refusal::none)
        return;
    const auto before = spaces.fingerprint(*space);
    const auto files = spaces.changed(*space);
    if (!files || before.isEmpty())
        return;
    for (const auto &file : *files)
        if (!covered(file, w.paths))
            strays[w.id].append(file);
    const auto result = inspect(*space, *files);
    if (spaces.fingerprint(*space) != before)
        return;
    w.check = result;
    w.fingerprint = before;
}
policy::Decision Crew::verdict(const Work &w) const {
    if (!w.revision)
        return {policy::Verdict::unverified, false};
    const auto run = w.phase == Phase::running     ? policy::Run::running
                     : w.ending == Ending::failed  ? policy::Run::failed
                     : w.ending == Ending::stopped ? policy::Run::cancelled
                     : w.ending == Ending::finished || w.ending == Ending::accepted
                         ? policy::Run::succeeded
                         : policy::Run::unknown;
    const auto criteria = w.check == Result::pass ? Result::pass : Result::missing;
    return policy::preview(store.snapshot(w.project, w.revision), policy::Scope::code, run,
                           {{Check::behavior, w.check}, {Check::criteria, criteria}});
}
bool Crew::ready(const Work &w) const {
    return w.phase == Phase::ended && w.ending == Ending::finished && !strays.contains(w.id) &&
           verdict(w).verdict == policy::Verdict::verified;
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
    if (!launch(id) && trouble.isEmpty())
        trouble = "There's no free spot, or another job needs those files first.";
    publish();
}
void Crew::hand(int id, const QString &owner) {
    auto *w = find(id);
    if (!w || !people().contains(owner) || !store.revision(project))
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
    store.note(id, "You", "allowed more files");
    judge(*w);
    store.save(*w);
    publish();
}
void Crew::drop(int id) {
    auto *w = find(id);
    if (!w || w->phase == Phase::running || w->ending == Ending::accepted)
        return;
    trouble.clear();
    clash.clear();
    w->phase = Phase::ended;
    w->ending = Ending::dropped;
    store.save(*w);
    store.note(id, "You", "left out");
    if (merged["jobs"].toList().contains(id)) {
        forget();
    }
    pump();
}
void Crew::remember() {
    store.setting("combined",
                  QJsonDocument(QJsonObject::fromVariantMap(merged)).toJson(QJsonDocument::Compact));
}
void Crew::forget() {
    if (const auto space = spaces.find(merged["space"].toString()))
        spaces.release(*space);
    merged.clear();
    remember();
}
void Crew::combine() {
    trouble.clear();
    clash.clear();
    std::vector<Space> parts;
    QVariantList ids;
    for (auto &w : works) {
        if (!ready(w))
            continue;
        const auto space = spaces.find(w.space);
        if (!space || spaces.fingerprint(*space) != w.fingerprint) {
            if (space)
                judge(w);
            else
                w.check = Result::stale;
            store.save(w);
            trouble = "\"" + w.title + "\" changed after it was checked. Look at it again first.";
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
    const auto refusal = spaces.combine(folder, "together-" + QString::number(turn), parts, made, clash);
    if (refusal != Refusal::none) {
        if (refusal != Refusal::conflict)
            trouble = explain(refusal);
        return publish();
    }
    const auto files = spaces.changed(made).value_or(QStringList{});
    merged = {{"space", made.id},
              {"base", made.base.left(8)},
              {"jobs", ids},
              {"files", files},
              {"check", int(inspect(made, files))},
              {"revision", store.revision(project)},
              {"fingerprint", spaces.fingerprint(made)}};
    remember();
    publish();
}
void Crew::accept() {
    trouble.clear();
    const auto space = spaces.find(merged["space"].toString());
    if (!space)
        return;
    const auto reset = [&](const QString &reason) {
        trouble = reason;
        forget();
        publish();
    };
    if (merged["revision"].toInt() != store.revision(project))
        return reset("The project rules changed. Combine again to check against the new ones.");
    const auto fingerprint = spaces.fingerprint(*space);
    if (fingerprint.isEmpty() || fingerprint != merged["fingerprint"].toString())
        return reset("The combined files changed after they were checked. Combine again.");
    if (merged["check"].toInt() != int(Result::pass))
        return;
    if (const auto refusal = spaces.accept(*space); refusal != Refusal::none) {
        if (refusal == Refusal::moved)
            return reset(explain(refusal));
        trouble = explain(refusal);
        return publish();
    }
    for (const auto &id : merged["jobs"].toList())
        if (auto *w = find(id.toInt())) {
            w->ending = Ending::accepted;
            store.save(*w);
            store.note(w->id, "You", "accepted");
            if (const auto part = spaces.find(w->space))
                spaces.release(*part);
        }
    forget();
    publish();
}
void Crew::halt() {
    flowing = false;
    for (auto &[id, run] : runs) {
        run.pipe.reset();
        if (auto *w = find(id)) {
            w->phase = Phase::paused;
            w->ending = Ending::stopped;
            store.save(*w);
            store.note(id, w->owner, "stopped");
        }
    }
    runs.clear();
}
void Crew::publish() {
    emit changed(state());
}
QVariantMap Crew::state() const {
    QVariantList jobs;
    const auto waits = office::schedule(board(), static_cast<size_t>(limit));
    int waiting = 0;
    int complete = 0;
    for (const auto &w : works) {
        const auto wait = std::ranges::find(waits, w.id, &office::Wait::job);
        const auto run = runs.find(w.id);
        QString behind;
        if (wait != waits.end() && wait->hold == Hold::overlap)
            behind = std::ranges::find(works, wait->behind, &Work::id)->title;
        const auto stray = strays.find(w.id);
        const auto log = logs.find(w.id);
        const auto space = spaces.find(w.space);
        QVariantList story;
        for (const auto &n : store.notes(w.id))
            story.append(QVariantMap{{"who", n.who}, {"event", n.event}});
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
                                {"steps", log == logs.end() ? QStringList{} : log->second},
                                {"strays", stray == strays.end() ? QStringList{} : stray->second},
                                {"check", int(w.check)},
                                {"verdict", int(verdict(w).verdict)},
                                {"ready", ready(w)},
                                {"revision", w.revision},
                                {"contributors", w.contributors},
                                {"folder", space ? space->tree : QString()},
                                {"story", story}});
    }
    return {{"jobs", jobs},
            {"people", people()},
            {"merged", merged},
            {"clash", clash},
            {"trouble", trouble},
            {"flowing", flowing},
            {"limit", limit},
            {"most", most},
            {"waiting", waiting},
            {"complete", complete},
            {"running", int(runs.size())}};
}
}
