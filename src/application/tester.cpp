#include "tester.hpp"
#include "review.hpp"
#include <algorithm>
namespace live {
using policy::Result;
namespace {
constexpr int most = 3;
constexpr size_t batch = 5;
constexpr qsizetype longest = 15;
const QString other = "still works";
QJsonObject shown(const QJsonObject &screen) {
    auto seen = screen;
    seen["text"] = screen["text"].toString().left(1500);
    return seen;
}
QStringList lines(const Feature &page) {
    QStringList all;
    for (const auto &act : page.acts)
        all.append(act.line);
    return all;
}
}
std::vector<Try> readTries(const QJsonObject &answer, const QStringList &promises, int round,
                           bool tool) {
    std::vector<Try> all;
    for (const auto &value : answer["tries"].toArray()) {
        if (all.size() == batch)
            break;
        const auto title = plain(value[u"title"].toString(), 80);
        const auto about = value[u"about"].toString();
        const auto steps = value[u"steps"].toArray();
        if (title.isEmpty() || steps.isEmpty())
            continue;
        Feature page{"try-" + QString::number(round) + "-" + QString::number(all.size() + 1), title};
        for (const auto &step : steps) {
            const auto line = step.toString().trimmed();
            const auto act = readAct(line.startsWith("- ") ? line.mid(2) : line);
            if (!act || static_cast<qsizetype>(page.acts.size()) == longest) {
                page.trouble = act ? "It has too many steps."
                                   : "The app can't follow this step: " + plain(line, 120);
                break;
            }
            page.acts.push_back(*act);
        }
        if (page.trouble.isEmpty())
            page.trouble = flaw(page.acts, tool);
        all.push_back({promises.contains(about) ? about : other, page});
    }
    return all;
}
Tester::Tester(Mission what, Runtime with, Limits limit)
    : mission(std::move(what)), agent(std::move(with)), limits(limit) {
    int number = 0;
    for (auto &one : mission.known)
        one.page.file = "known-" + QString::number(++number);
}
Tester::~Tester() = default;
void Tester::start() {
    if (mission.known.empty())
        return ask();
    round = mission.known;
    go();
}
QJsonObject Tester::task() const {
    QJsonArray guide;
    for (const auto &page : mission.journey.guide.features)
        guide.append(QJsonObject{{"title", page.title},
                                 {"about", page.about},
                                 {"steps", QJsonArray::fromStringList(lines(page))}});
    QJsonArray screens;
    const auto add = [&](const QString &when, const QJsonObject &screen) {
        auto one = shown(screen);
        one["when"] = when;
        if (!screen.isEmpty() && screens.size() < 7)
            screens.append(one);
    };
    add("just started", mission.opening);
    QStringList known;
    for (const auto &one : mission.screens) {
        const auto page = one.screen["page"].toString() + one.screen["ran"].toString();
        if (!known.contains(page))
            add("after " + one.title, one.screen);
        known.append(page);
    }
    QJsonArray results;
    for (const auto &one : all) {
        const bool fresh =
            std::ranges::any_of(round, [&](const Try &t) { return t.page.file == one.seen.feature; });
        const bool worked = one.seen.result == Result::pass;
        QJsonObject said{{"key", one.seen.feature},
                         {"title", one.seen.title},
                         {"about", one.about},
                         {"worked", worked}};
        if (fresh) {
            said["steps"] = QJsonArray::fromStringList(one.steps);
            said["screen at the end"] = shown(one.seen.screen);
            if (!one.seen.complaints.isEmpty())
                said["errors on the page"] = QJsonArray::fromStringList(one.seen.complaints);
            if (!worked) {
                said["stopped at"] = one.seen.step;
                said["because"] = one.seen.note;
            }
        } else if (!worked)
            continue;
        results.append(said);
    }
    return {{"ask", "test"},
            {"tool", mission.journey.guide.tool},
            {"jobs", mission.jobs},
            {"title", mission.title},
            {"goal", mission.goal},
            {"promises", QJsonArray::fromStringList(mission.promises)},
            {"files", QJsonArray::fromStringList(mission.files)},
            {"guide", guide},
            {"screens", screens},
            {"results", results},
            {"last", rounds + 1 >= most}};
}
void Tester::ask() {
    stage = Stage::asking;
    if (errand) {
        errand->disconnect(this);
        errand.release()->deleteLater();
    }
    errand = std::make_unique<Errand>(agent, task());
    connect(errand.get(), &Errand::finished, this, &Tester::answered);
}
void Tester::answered(bool ok) {
    if (stage != Stage::asking)
        return;
    ++rounds;
    QJsonObject answer;
    for (const auto &frame : errand->answers())
        if (frame["type"] == "tries")
            answer = frame;
        else if (frame["type"] == "usage")
            bills.push_back(frame);
    if (!ok || answer.isEmpty()) {
        failure = errand->trouble();
        stuck = errand->kind();
        if (all.empty())
            return end(Result::error,
                       failure.isEmpty() ? "The tester didn't give a clear answer." : failure);
        return settle();
    }
    judge(answer);
    round = readTries(answer, mission.promises, rounds, mission.journey.guide.tool);
    const bool broken =
        std::ranges::any_of(all, [](const Probed &one) { return one.result == Result::fail; });
    if (broken || round.empty() || rounds >= most)
        return settle();
    go();
}
void Tester::judge(const QJsonObject &answer) {
    for (const auto &value : answer["verdicts"].toArray()) {
        const auto one = std::ranges::find_if(
            all, [&](const Probed &p) { return p.seen.feature == value[u"key"].toString(); });
        if (one == all.end() || one->seen.result == Result::pass || one->result == Result::fail ||
            one->result == Result::skipped)
            continue;
        const auto said = value[u"answer"].toString();
        one->result = said == "broken" && one->seen.result == Result::fail ? Result::fail
                      : said == "mistake"                                  ? Result::skipped
                                                                           : Result::unsure;
        one->note = plain(value[u"note"].toString(), 300);
    }
}
void Tester::stroll(Journey journey, void (Tester::*then)()) {
    if (walk) {
        walk->disconnect(this);
        walk.release()->deleteLater();
    }
    journey.apart = true;
    walk = std::make_unique<Walk>(std::move(journey), limits);
    connect(walk.get(), &Walk::finished, this, then, Qt::QueuedConnection);
    walk->start();
}
void Tester::go() {
    stage = Stage::trying;
    auto journey = mission.journey;
    journey.guide.features.clear();
    for (const auto &one : round)
        journey.guide.features.push_back(one.page);
    stroll(std::move(journey), &Tester::walked);
}
void Tester::walked() {
    if (stage != Stage::trying)
        return;
    const bool crashed = walk->result() == Result::error && walk->theirs() && !walk->tried().empty();
    if (walk->result() == Result::error && !crashed)
        return end(Result::error, walk->note());
    for (const auto &one : round) {
        const auto found = std::ranges::find(walk->tried(), one.page.file, &Tried::feature);
        Probed now{found == walk->tried().end() ? Tried{one.page.file, one.page.title} : *found,
                   one.about, lines(one.page)};
        if (crashed && now.seen.result == Result::missing && !now.seen.step.isEmpty()) {
            now.seen.result = Result::fail;
            now.seen.note = walk->note();
        }
        if (now.seen.result == Result::missing && now.seen.note.isEmpty())
            now.seen.note = "It wasn't tried.";
        now.result = now.seen.result == Result::pass ? Result::pass : Result::missing;
        all.push_back(now);
    }
    ask();
}
void Tester::settle() {
    std::vector<Feature> doubts;
    for (const auto &one : all)
        if (one.result == Result::fail && one.about == other) {
            Feature page{one.seen.feature, one.seen.title};
            for (const auto &line : one.steps)
                if (const auto act = readAct(line))
                    page.acts.push_back(*act);
            doubts.push_back(page);
        }
    if (doubts.empty())
        return compared();
    stage = Stage::comparing;
    auto journey = mission.journey;
    journey.order.commit = mission.base;
    journey.guide.features = doubts;
    stroll(std::move(journey), &Tester::compared);
}
void Tester::compared() {
    if (stage == Stage::comparing)
        for (auto &one : all) {
            if (one.result != Result::fail || one.about != other)
                continue;
            const auto before = std::ranges::find(walk->tried(), one.seen.feature, &Tried::feature);
            if (before != walk->tried().end() && before->result == Result::pass)
                continue;
            one.result = Result::unsure;
            one.note += " It was already like that before this job.";
        }
    const auto count = [&](Result result) { return std::ranges::count(all, result, &Probed::result); };
    if (count(Result::fail))
        return end(Result::fail, "Something doesn't work for a user.");
    if (count(Result::pass))
        return end(Result::pass, {});
    end(Result::unsure, "The tester found nothing it could prove.");
}
QJsonObject Tester::usage() const {
    qint64 read = 0;
    qint64 wrote = 0;
    for (const auto &bill : bills) {
        read += bill["read"].toInteger();
        wrote += bill["wrote"].toInteger();
    }
    return bills.empty() ? QJsonObject{} : QJsonObject{{"read", read}, {"wrote", wrote}};
}
void Tester::end(Result result, const QString &note) {
    if (stage == Stage::over)
        return;
    stage = Stage::over;
    verdict = result;
    why = note;
    emit finished();
}
}
