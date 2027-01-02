#include "exam.hpp"
#include "lessons.hpp"
#include <QRegularExpression>
namespace live {
using policy::Result;
QStringList testFiles(const QStringList &files) {
    static const QRegularExpression named("(^|/)(tests?|specs?|__tests__)/|(^|/)test_[^/"
                                          "]*$|[._-](test|tests|spec)\\.[^/.]+$|(^|/)conftest\\.py$",
                                          QRegularExpression::CaseInsensitiveOption);
    return files.filter(named);
}
Exam::Exam(Subject what, Limits most) : subject(std::move(what)), limits(most) {}
Exam::~Exam() = default;
void Exam::start() {
    if (!subject.packages)
        return begin();
    run(Stage::install, shopping(subject.order, *subject.packages, subject.keep));
}
void Exam::begin() {
    if (subject.tests)
        return run(Stage::change, subject.order);
    stroll(subject.order.commit, subject.guide);
}
void Exam::run(Stage next, const Outing &order) {
    stage = next;
    if (cell) {
        cell->disconnect(this);
        cell.release()->deleteLater();
    }
    cell = std::make_unique<Cell>();
    connect(cell.get(), &Cell::finished, this, &Exam::heard);
    cell->start(order, limits);
}
void Exam::end(Result how, const QString &note) {
    result.result = how;
    result.note = note;
    if (how == Result::fail || how == Result::unsure || how == Result::error)
        result.output = first.tail.split('\n', Qt::SkipEmptyParts);
    if (stage == Stage::install)
        seen = {Result::error, note, result.output};
    if (!subject.guide.found || how == Result::fail || stage == Stage::install)
        return emit finished();
    stroll(subject.order.commit, subject.guide);
}
void Exam::stroll(const QString &commit, const Guide &guide) {
    if (walk) {
        walk->disconnect(this);
        walk.release()->deleteLater();
    }
    auto order = subject.order;
    order.commit = commit;
    Journey journey{order, guide};
    journey.chrome = subject.chrome;
    walk = std::make_unique<Walk>(std::move(journey), limits);
    const bool again = commit != subject.order.commit;
    connect(walk.get(), &Walk::finished, this, again ? &Exam::rewalked : &Exam::walked,
            Qt::QueuedConnection);
    walk->start();
}
std::vector<Tried> Exam::changed() const {
    std::vector<Tried> all;
    for (const auto &one : seen.tried) {
        const auto page = [&](const Guide &guide) {
            return std::ranges::find(guide.features, one.feature, &Feature::file);
        };
        const auto old = page(before);
        if (one.result == Result::fail && !page(subject.guide)->broken.isEmpty())
            continue;
        if ((one.result == Result::fail || one.result == Result::missing) &&
            (old == before.features.end() || old->acts != page(subject.guide)->acts ||
             old->trouble != page(subject.guide)->trouble))
            all.push_back(one);
    }
    return all;
}
void Exam::compare() {
    for (auto &one : seen.tried) {
        const auto now = std::ranges::find(subject.guide.features, one.feature, &Feature::file);
        const auto old = std::ranges::find(before.features, one.feature, &Feature::file);
        if (old == before.features.end() && !before.features.empty())
            one.change = "This job added this check.";
        else if (old != before.features.end() && now != subject.guide.features.end() &&
                 old->acts != now->acts)
            one.change = "This job changed how this is checked.";
        if (one.result == Result::pass && now != subject.guide.features.end() && !now->broken.isEmpty())
            one.note = "This was a known problem, and it works now.";
    }
    for (const auto &old : before.features)
        if (std::ranges::find(subject.guide.features, old.file, &Feature::file) ==
            subject.guide.features.end()) {
            Tried gone{old.file, old.title, Result::skipped};
            gone.change = "This job removed this check.";
            seen.tried.push_back(gone);
        }
}
void Exam::blame() {
    seen.result = Result::fail;
    for (const auto &one : seen.tried)
        if (one.result == Result::fail || one.result == Result::missing)
            seen.output << one.title + ": " +
                               (one.step.isEmpty() ? one.note : one.step + ". " + one.note)
                        << one.complaints << shownBy(one);
    emit finished();
}
void Exam::walked() {
    if (walk->result() == Result::error && walk->theirs() && !restarted) {
        restarted = true;
        return stroll(subject.order.commit, subject.guide);
    }
    seen = {walk->result(), walk->note(), walk->printed(), walk->tried(), walk->opening()};
    const auto &guide = subject.guide;
    before = readGuide(subject.order.folder, subject.base);
    compare();
    if (seen.result == Result::pass)
        return poke();
    if (seen.result == Result::error && !walk->theirs())
        return emit finished();
    if (!guide.trouble.isEmpty())
        return guide.trouble == before.trouble ? emit finished() : blame();
    if (guide.features.empty())
        return before.found && before.features.empty() ? emit finished() : blame();
    if (seen.result == Result::error && !before.found)
        return blame();
    if (seen.result != Result::error) {
        if (!changed().empty())
            return blame();
        if (seen.result != Result::fail)
            return emit finished();
    }
    auto earlier = before.found ? before : guide;
    earlier.start = guide.start;
    if (seen.result == Result::fail) {
        earlier.features.clear();
        for (const auto &one : seen.tried) {
            if (one.result != Result::fail)
                continue;
            const auto now = std::ranges::find(guide.features, one.feature, &Feature::file);
            const auto old = std::ranges::find(before.features, one.feature, &Feature::file);
            earlier.features.push_back(old == before.features.end() ? *now : *old);
        }
    }
    stroll(subject.base, earlier);
}
void Exam::poke() {
    static const QRegularExpression words("^\\.factory/|\\.md$");
    const bool shows =
        std::ranges::any_of(subject.files, [](const QString &file) { return !file.contains(words); });
    if (!subject.rush || !subject.album || subject.guide.tool || !shows)
        return pose();
    repeating = !subject.replay.empty();
    hurry(subject.order.commit, subject.replay);
}
void Exam::hurry(const QString &commit, std::vector<Act> replay) {
    if (rush) {
        rush->disconnect(this);
        rush.release()->deleteLater();
    }
    auto order = subject.order;
    order.commit = commit;
    Journey journey{order, subject.guide};
    journey.chrome = subject.chrome;
    rush = std::make_unique<Rush>(std::move(journey), subject.order.commit.left(8).toUInt(nullptr, 16),
                                  subject.rush, std::move(replay), limits);
    connect(
        rush.get(), &Rush::finished, this,
        [this, old = commit != subject.order.commit] { old ? repoked(rushed) : poked(); },
        Qt::QueuedConnection);
    rush->start();
}
void Exam::poked() {
    if (!rush->ran())
        return pose();
    if (rush->broke()) {
        rushed = *rush->broke();
        return hurry(subject.base, rushed.steps);
    }
    if (std::exchange(repeating, false))
        return hurry(subject.order.commit, {});
    Tried calm{{}, "Random clicking", Result::pass};
    calm.note = "Pressed and typed at random " + QString::number(rush->presses()) +
                " times. Nothing broke, but that doesn't mean nothing can.";
    seen.tried.push_back(calm);
    pose();
}
void Exam::repoked(const Broke &broke) {
    const bool old = rush->ran() && rush->broke();
    QStringList steps;
    for (const auto &act : broke.steps)
        steps << act.line;
    Tried found{{}, "Random clicking", old ? Result::skipped : Result::fail};
    const auto &ready = subject.guide.ready;
    found.note = (old ? "This was there before this job. " : "") + broke.note +
                 (broke.note.endsWith('.') ? "" : ".") + " To see it, open " +
                 (ready == "/" ? "the first page" : ready) + ", then " + steps.join(", then ") + ".";
    seen.tried.push_back(found);
    if (old)
        return pose();
    seen.broke = broke.steps;
    seen.note = "Something broke when the app pressed and typed at random.";
    blame();
}
void Exam::pose() {
    auto earlier = before;
    earlier.start = subject.guide.start;
    std::erase_if(earlier.features, [&](const Feature &old) {
        return std::ranges::find(seen.tried, old.file, &Tried::feature) == seen.tried.end();
    });
    const bool shows = std::ranges::any_of(
        subject.files, [](const QString &file) { return !file.startsWith(".factory/"); });
    if (!subject.album || subject.guide.tool || !shows || !before.trouble.isEmpty() ||
        earlier.features.empty())
        return emit finished();
    posing = true;
    stroll(subject.base, earlier);
}
void Exam::posed() {
    for (auto &one : seen.tried) {
        const auto old = std::ranges::find(walk->tried(), one.feature, &Tried::feature);
        if (old != walk->tried().end() && old->result == Result::pass && old->picture != one.picture)
            one.earlier = old->picture;
    }
    emit finished();
}
void Exam::rewalked() {
    if (posing)
        return posed();
    const auto worked = [&](const Tried &one) {
        const auto old = std::ranges::find(walk->tried(), one.feature, &Tried::feature);
        return old != walk->tried().end() && old->result == Result::pass;
    };
    const auto then = walk->result();
    const bool ran = then == Result::pass || then == Result::fail;
    if (seen.result == Result::error ? ran : std::ranges::any_of(seen.tried, [&](const Tried &one) {
            return one.result == Result::fail && worked(one);
        }))
        return blame();
    for (auto &one : seen.tried)
        if (const auto page = std::ranges::find(subject.guide.features, one.feature, &Feature::file);
            one.result == Result::fail && page != subject.guide.features.end() &&
            !page->broken.isEmpty())
            one.note = "Known problem: " + page->broken;
    seen.result = Result::unsure;
    seen.note += " It was already like that before this job.";
    emit finished();
}
void Exam::relive() {
    if (subject.pasts.empty())
        return end(Result::missing, "There's no old version left to try this check on.");
    const auto &past = subject.pasts[back];
    if (past.overlay.isEmpty())
        return end(Result::missing, "Nothing checks for this mistake yet.");
    auto earlier = subject.order;
    earlier.commit = past.commit;
    earlier.later = subject.order.commit;
    earlier.overlay = past.overlay;
    run(Stage::past, earlier);
}
void Exam::heard() {
    const auto seen = cell->outcome();
    const auto counted = [&] {
        return QString::number(first.count) + (first.count == 1 ? " test passed" : " tests passed");
    };
    if (stage == Stage::install) {
        first = seen;
        if (seen.how != Ran::passed)
            return end(Result::error, seen.how == Ran::late
                                          ? "Installing the packages took too long, so it was stopped."
                                          : "The project's packages couldn't be installed.");
        subject.order.installed = subject.keep;
        return begin();
    }
    if (stage == Stage::before) {
        result.old = seen.how == Ran::failed;
        if (result.old)
            return end(Result::unsure, "The tests fail, but they failed before this job too.");
        worked = seen.how == Ran::passed;
        return run(Stage::again, subject.order);
    }
    if (stage == Stage::again)
        return seen.how == Ran::passed
                   ? end(Result::unsure,
                         "The tests failed once and then passed, so they may be unreliable.")
                   : end(Result::fail, worked ? "The tests failed. They passed before this job."
                                              : "The tests failed.");
    if (stage == Stage::unfixed)
        return seen.how == Ran::failed
                   ? end(Result::pass, counted() + ", and they fail without the fix.")
               : seen.how == Ran::passed
                   ? end(Result::missing,
                         "The new test passes without the fix too, so it proves nothing.")
                   : end(Result::unsure, "The tests pass, but they couldn't be tried without the fix.");
    if (stage == Stage::past) {
        const auto all = subject.pasts.size();
        if (seen.how != Ran::passed && seen.how != Ran::failed)
            return end(Result::unsure,
                       "The tests pass, but the check couldn't be tried on the work you sent back.");
        if (seen.how == Ran::failed && !bears(seen.tail, subject.lesson))
            return end(Result::missing, "The tests fail on the work you sent back, but the new check "
                                        "isn't what fails. Put \"" +
                                            sign(subject.lesson) + "\" in its name.");
        caught += seen.how == Ran::failed;
        if (++back < all)
            return relive();
        if (!caught)
            return end(Result::missing, "The new check passes on the work you sent back, so it doesn't "
                                        "catch the mistake.");
        if (caught < all)
            return end(Result::unsure, "The new check catches " + QString::number(caught) + " of the " +
                                           QString::number(all) + " versions you sent back.");
        return end(Result::pass, counted() + ", and the new check catches the work you sent back.");
    }
    first = seen;
    auto earlier = subject.order;
    earlier.commit = subject.base;
    switch (seen.how) {
    case Ran::failed:
        return run(Stage::before, earlier);
    case Ran::passed: {
        if (subject.lesson)
            return relive();
        if (!subject.bug)
            return end(Result::pass, counted() + ".");
        const auto tests = testFiles(subject.files);
        if (tests.isEmpty())
            return end(Result::missing,
                       "Nothing proves this fix. It needs a test that fails without it.");
        earlier.later = subject.order.commit;
        earlier.overlay = tests;
        return run(Stage::unfixed, earlier);
    }
    case Ran::nothing:
        return end(Result::missing, "No tests were found.");
    case Ran::unseen:
        return end(Result::unsure, "The tests finished without saying how many ran.");
    case Ran::late:
        return end(Result::error, "The tests took too long, so they were stopped.");
    case Ran::full:
        return end(Result::error, "The tests used too much disk space, so they were stopped.");
    case Ran::stopped:
    case Ran::broken:
        return end(Result::error, "The tests couldn't be started.");
    }
}
}
