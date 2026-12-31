#include "crew.hpp"
#include "lessons.hpp"
#include <QDate>
#include <QFileInfo>
#include <QRegularExpression>
#include <algorithm>
#include <ranges>
namespace live {
using office::Correction;
using office::Ending;
using office::Lesson;
using office::Phase;
using office::Work;
namespace {
constexpr int apart = -1;
const QString compared = "compared:";
const QString retouched = "changed it before merging";
std::optional<Lesson> pick(const std::vector<Lesson> &all, int id) {
    const auto found = std::ranges::find(all, id, &Lesson::id);
    return found == all.end() ? std::nullopt : std::optional(*found);
}
}
std::optional<Lesson> Crew::taught(const Work &w) const {
    for (const auto &lesson : store.lessons(w.project))
        if (lesson.work == w.id)
            return lesson;
    return {};
}
bool Crew::enforced(const Lesson &lesson) const {
    const auto w = std::ranges::find(works, lesson.work, &Work::id);
    return lesson.work && w != works.end() && w->ending == Ending::accepted;
}
bool Crew::teaching(const Lesson &lesson) const {
    const auto w = std::ranges::find(works, lesson.work, &Work::id);
    return lesson.work && w != works.end() && w->ending != Ending::accepted &&
           w->ending != Ending::dropped;
}
QStringList Crew::reminders(const Work &w) const {
    QStringList all;
    for (const auto &lesson : store.lessons(w.project))
        if (lesson.work != w.id && !enforced(lesson))
            all.append(lesson.title);
    return all;
}
void Crew::regret(const Work &w, const QString &words, const QStringList &files) {
    if (practising(w.project) || w.maker.isEmpty() || words.isEmpty() ||
        w.paths == QStringList{".factory"} || taught(w))
        return;
    Correction made{0, w.id, w.project, words};
    if (const auto space = spaces.find(w.space)) {
        made.commit = spaces.tip(*space);
        made.files = spaces.changed(*space).value_or(QStringList{});
    } else if (made.commit = spaces.pinned(home(w.project), "job-" + QString::number(w.id));
               !made.commit.isEmpty())
        made.files = files.isEmpty() ? spaces.touched(home(w.project), made.commit) : files;
    made.id = store.correct(made);
    if (!made.commit.isEmpty())
        spaces.pin(home(w.project), made.commit, "correction-" + QString::number(made.id));
    ponder(w.project);
}
void Crew::noticed(const QList<int> &jobs, const QString &sent, const Edits &edits) {
    std::vector<Work> kept;
    for (const int id : jobs)
        if (const auto *w = find(id)) {
            spaces.pin(home(w->project), sent, "job-" + QString::number(id));
            kept.push_back(*w);
        }
    if (kept.empty() || edits.files.isEmpty())
        return;
    const auto found = std::ranges::find_if(kept, [&](const Work &w) {
        return std::ranges::any_of(edits.files,
                                   [&](const QString &file) { return covered(file, w.paths); });
    });
    const auto &job = found == kept.end() ? kept.front() : *found;
    store.note(job.id, "You", retouched);
    const auto words = plain(spoken(edits.subjects), 500);
    if (words.isEmpty())
        return;
    store.note(job.id, "You", "why: " + words);
    regret(job, words, edits.files);
}
void Crew::ponder(const QString &where) {
    const auto lessons = store.lessons(where);
    auto loose = store.corrections(where);
    std::erase_if(loose, [](const Correction &one) { return one.lesson != 0; });
    const auto maker = lead(where);
    if (loose.empty() || loose.size() + lessons.size() < 2 ||
        loose.back().id <= store.setting(compared + where).toInt())
        return;
    if (musing.errand) {
        if (musing.where != where || musing.loose.back().id < loose.back().id)
            musing.again = where;
        return;
    }
    if (maker.isEmpty() || !usable(maker))
        return;
    musing.maker = maker;
    musing.where = where;
    musing.turn = ++turns;
    musing.loose = loose;
    musing.errand = std::make_unique<Errand>(runtime(maker), repeatsTask(loose, lessons));
    connect(musing.errand.get(), &Errand::finished, this,
            [this, turn = musing.turn](bool ok) { mused(turn, ok); });
}
void Crew::fade() {
    faded.clear();
    const auto said = store.corrections(project);
    for (const auto &lesson : store.lessons(project)) {
        if (enforced(lesson) || teaching(lesson))
            continue;
        const auto about = [&](const Correction &one) { return one.lesson == lesson.id; };
        if (std::ranges::any_of(said, about) && std::ranges::all_of(said, [&](const Correction &one) {
                return !about(one) || spaces.gone(home(project), one.files);
            }))
            faded.append(lesson.id);
    }
}
void Crew::mused(int turn, bool ok) {
    if (!musing.errand || musing.turn != turn)
        return;
    auto *errand = musing.errand.release();
    errand->deleteLater();
    if (ok) {
        const auto lessons = store.lessons(musing.where);
        const auto now = store.corrections(musing.where);
        store.transaction([&] {
            store.setting(compared + musing.where, QString::number(musing.loose.back().id));
            for (const auto &one : readRepeats(errand->answers(), musing.loose, lessons)) {
                const bool same = std::ranges::all_of(one.from, [&](int id) {
                    const auto found = std::ranges::find(now, id, &Correction::id);
                    return found != now.end() && found->lesson == 0;
                });
                if (!same)
                    continue;
                const int lesson = one.lesson ? one.lesson : store.teach({0, musing.where, one.title});
                for (const int id : one.from)
                    store.file(id, lesson);
            }
        });
    }
    if (const auto again = std::exchange(musing.again, {}); !again.isEmpty())
        ponder(again);
    publish();
}
void Crew::complain(int id, const QString &words) {
    const auto *w = find(id);
    const auto said = plain(words, 500);
    if (!w || said.isEmpty() || !explainable(*w, store.notes(id)))
        return;
    store.note(id, "You", "why: " + said);
    regret(*w, said);
    publish();
}
bool Crew::explainable(const Work &w, const std::vector<office::Note> &notes) const {
    const auto any = [&](const auto &test) { return std::ranges::any_of(notes, test); };
    const bool corrected =
        w.ending == Ending::dropped || (w.ending == Ending::accepted && any([](const auto &note) {
                                            return note.event == retouched || note.event == "undid it";
                                        }));
    return corrected && w.revision && !w.maker.isEmpty() && !practising(w.project) &&
           !any([](const auto &note) { return note.event.startsWith("why: "); });
}
void Crew::mind(int correction) {
    const auto all = store.corrections(project);
    const auto found = std::ranges::find(all, correction, &Correction::id);
    if (found == all.end() || found->lesson > 0)
        return;
    store.transaction(
        [&] { store.file(correction, store.teach({0, project, found->words.left(100)})); });
    publish();
}
void Crew::split(int correction) {
    const auto all = store.corrections(project);
    const auto found = std::ranges::find(all, correction, &Correction::id);
    if (found == all.end() || found->lesson <= 0)
        return;
    const auto lesson = pick(store.lessons(project), found->lesson);
    if (lesson && (teaching(*lesson) || enforced(*lesson)))
        return;
    store.file(correction, apart);
    if (std::ranges::count(all, found->lesson, &Correction::lesson) == 1)
        unlearn(found->lesson);
    publish();
}
void Crew::unlearn(int id) {
    auto lesson = pick(store.lessons(project), id);
    if (!lesson || teaching(*lesson))
        return;
    lesson->dropped = true;
    store.transaction([&] {
        store.save(*lesson);
        for (const auto &one : store.corrections(project))
            if (one.lesson == id)
                store.file(one.id, apart);
    });
    publish();
}
void Crew::rename(int id, const QString &words) {
    auto lesson = pick(store.lessons(project), id);
    const auto title = plain(words, 100);
    if (!lesson || title.isEmpty() || title == lesson->title || teaching(*lesson) || enforced(*lesson))
        return publish();
    lesson->dropped = true;
    store.transaction([&] {
        const int fresh = store.teach({0, project, title});
        for (const auto &one : store.corrections(project))
            if (one.lesson == id)
                store.file(one.id, fresh);
        store.save(*lesson);
    });
    publish();
}
bool Crew::provable() const {
    const int revision = practising(project) ? 0 : shelf(project).revision(project);
    if (!revision)
        return false;
    const auto &rules = book(project, revision);
    return testable(rules) && !tested(rules, policy::Scope::code).empty();
}
void Crew::train(int id) {
    trouble.clear();
    auto lesson = pick(store.lessons(project), id);
    if (!lesson || teaching(*lesson) || enforced(*lesson) || !provable())
        return publish();
    QStringList said;
    for (const auto &one : store.corrections(project))
        if (one.lesson == id)
            said.append(one.words);
    auto paths = spaces.top(home(project));
    paths.removeIf([&](const QString &name) {
        return name == "AGENTS.md" || name == "CLAUDE.md" ||
               (name.startsWith('.') && QFileInfo(home(project) + "/" + name).isDir());
    });
    if (testFiles(QStringList(paths).replaceInStrings(QRegularExpression("$"), "/x")).isEmpty())
        paths.append("tests");
    if (!enlist({exercise(*lesson, said, people().front(), paths)}, false))
        return publish();
    lesson->work = works.back().id;
    store.save(*lesson);
    pump();
}
std::vector<Past> Crew::pasts(const Lesson &lesson, const Space &space, const QStringList &files) const {
    std::vector<Past> all;
    const auto tests = testFiles(files);
    for (const auto &one : store.corrections(lesson.project)) {
        if (one.lesson != lesson.id || one.commit.isEmpty())
            continue;
        Past past{one.commit, {}};
        for (const auto &file : files)
            if ((tests.contains(file) || !one.files.contains(file)) && !file.startsWith(".factory/") &&
                QFileInfo::exists(space.tree + "/" + file))
                past.overlay.append(file);
        all.push_back(past);
    }
    return all;
}
void Crew::recognize(const Work &w, const QStringList &printed) {
    for (auto lesson : store.lessons(w.project))
        if (enforced(lesson) && bears(printed.join('\n'), lesson.id)) {
            lesson.caught = QDate::currentDate().toString(Qt::ISODate);
            store.save(lesson);
            store.note(w.id, "The app", "caught: " + lesson.title);
        }
}
QVariantMap Crew::lessons() const {
    if (practising(project))
        return {};
    const auto corrections = store.corrections(project);
    const auto shown = [&](int lesson) {
        QVariantList all;
        for (const auto &one : corrections) {
            if (one.lesson != lesson)
                continue;
            const auto w = std::ranges::find(works, one.work, &Work::id);
            all.append(QVariantMap{
                {"id", one.id}, {"words", one.words}, {"job", w == works.end() ? QString() : w->title}});
        }
        return all;
    };
    QVariantList all;
    for (const auto &lesson : store.lessons(project))
        all.append(QVariantMap{{"id", lesson.id},
                               {"title", lesson.title},
                               {"stage", enforced(lesson)   ? "checked"
                                         : teaching(lesson) ? "making"
                                                            : "told"},
                               {"work", lesson.work},
                               {"caught", lesson.caught},
                               {"faded", faded.contains(lesson.id)},
                               {"from", shown(lesson.id)}});
    return {{"all", all}, {"once", shown(0) + shown(apart)}, {"provable", provable()}};
}
}
