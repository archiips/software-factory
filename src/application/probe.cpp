#include "crew.hpp"
#include <QDir>
#include <QJsonArray>
#include <QJsonObject>
#include <QRegularExpression>
namespace live {
using office::Work;
using policy::Result;
namespace {
constexpr qsizetype kept = 8;
constexpr int full = 10;
constexpr int together = 0;
const QString mixing = "these jobs work together";
bool runnable(int result) {
    return result == int(Result::pass) || result == int(Result::unsure);
}
std::vector<Try> repeated(const QJsonArray &known, bool tool) {
    std::vector<Try> all;
    for (const auto &one : known) {
        Feature page{{}, one[u"title"].toString()};
        for (const auto &line : one[u"lines"].toArray())
            if (const auto act = readAct(line.toString()))
                page.acts.push_back(*act);
        if (flaw(page.acts, tool).isEmpty())
            all.push_back({one[u"about"].toString(), page});
    }
    return all;
}
}
bool Crew::probe(Work &w) {
    const auto record = current(w);
    if (!record || w.maker.isEmpty() || examining(w.id) || !open(w) || strays.contains(w.id) ||
        scope(w) == policy::Scope::docs || (*record)["probed"].toBool() ||
        !runnable((*record)["result"].toInt()) || !repairs(w).isEmpty())
        return false;
    const auto items = (*record)["items"].toArray();
    const auto space = spaces.find(w.space);
    const auto tip = space ? spaces.tip(*space) : QString();
    const auto maker = critic(w);
    QStringList fresh;
    for (const auto &name : people())
        if (!w.contributors.contains(name))
            fresh.append(name);
    const auto files = space ? spaces.changed(*space).value_or(QStringList{}) : QStringList{};
    if (items.isEmpty() || tip.isEmpty() ||
        std::ranges::all_of(files, [](const QString &file) { return file.startsWith(".factory/"); }))
        return false;
    if (fresh.isEmpty() || !usable(maker)) {
        unfinished(w, "No other bot was free.");
        return false;
    }
    auto next = prepare(w.project, *space, tip, book(w), false);
    if (!next.asks.empty() || !next.subject.guide.start)
        return false;
    const auto read = reviewer(w);
    const auto other = std::ranges::find_if(fresh, [&](const QString &name) { return name != read; });
    Mission mission{{next.subject.order, next.subject.guide},
                    next.subject.base,
                    w.title,
                    (QStringList{w.goal} + wishes(w)).join("\nLater the person asked: "),
                    w.expects.isEmpty() ? QStringList{w.goal} : w.expects,
                    files,
                    (*record)["opening"].toObject(),
                    {},
                    repeated((*record)["known"].toArray(), next.subject.guide.tool)};
    std::erase_if(mission.journey.guide.features, [&](const Feature &page) {
        return std::ranges::none_of(items, [&](const QJsonValue &item) {
            return item[u"title"].toString() == page.title &&
                   item[u"result"].toInt() == int(Result::pass);
        });
    });
    for (const auto &item : items) {
        Tried one;
        one.title = item[u"title"].toString();
        one.screen = item[u"screen"].toObject();
        mission.screens.push_back(one);
    }
    if (!mission.journey.guide.tool)
        mission.journey.chrome = window();
    auto &going = probes[w.id];
    going.turn = ++turns;
    going.who = other == fresh.end() ? fresh.front() : *other;
    going.maker = maker;
    going.clock.start();
    going.tester = std::make_unique<Tester>(std::move(mission), runtime(maker));
    connect(
        going.tester.get(), &Tester::finished, this,
        [this, id = w.id, turn = going.turn] { probed(id, turn); }, Qt::QueuedConnection);
    going.tester->start();
    return true;
}
bool Crew::weigh(Work &w) {
    const auto record = current(w);
    if (!record || !(*record)["probed"].toBool() || (*record)["weighed"].toBool() || examining(w.id) ||
        !open(w) || !runnable((*record)["result"].toInt()) || strays.contains(w.id))
        return false;
    std::vector<Question> questions;
    QString who;
    const auto &rules = book(w).profile;
    for (const auto rule : policy::checked(rules, scope(w)))
        for (int part = 0; part < parts(w, rule).size(); ++part) {
            const auto check = rules[static_cast<size_t>(rule)].check;
            const auto *last = latest(w, rule, part);
            if ((check != policy::Check::criteria && check != policy::Check::independent) || !last ||
                last->result != Result::unsure || last->fingerprint != w.fingerprint ||
                last->who == "You" || last->who == "The app")
                continue;
            who = last->who;
            questions.push_back({rule, part, parts(w, rule)[part]});
        }
    QJsonArray tries;
    bool worked = false;
    for (const auto &one : (*record)["known"].toArray()) {
        QJsonObject told{{"title", one[u"title"]}, {"steps", one[u"lines"]}, {"worked", one[u"works"]}};
        for (const auto &item : (*record)["items"].toArray())
            if (item[u"title"] == one[u"title"] && !item[u"by"].toString().isEmpty())
                told["page at the end"] = item[u"screen"][u"text"].toString().left(800);
        worked |= one[u"works"].toBool();
        tries.append(told);
    }
    const auto maker = critic(w);
    const auto space = spaces.find(w.space);
    const auto files = space ? spaces.changed(*space) : std::nullopt;
    if (questions.empty() || !worked || !usable(maker) || !files ||
        spaces.fingerprint(*space) != w.fingerprint)
        return false;
    auto seen = *record;
    seen["weighed"] = true;
    tried(w.id, seen);
    auto &review = reviews[w.id];
    review.turn = ++turns;
    review.who = who;
    review.maker = maker;
    review.clock.start();
    review.questions = questions;
    review.change = spaces.added(*space, *files);
    review.again = true;
    review.errand = std::make_unique<Errand>(
        runtime(maker), reviewTask(questions, review.change, tries, spaces.uses(*space, review.change),
                                   wishes(w), reminders(w)));
    connect(review.errand.get(), &Errand::finished, this,
            [this, id = w.id, turn = review.turn](bool ok) { reviewed(id, turn, ok); });
    return true;
}
bool Crew::mingle(const QJsonObject &record, const Marks &marks) {
    QJsonArray jobs;
    QStringList busy;
    const Work *first = nullptr;
    for (const auto &id : merged.value("jobs").toList()) {
        const auto *w = find(id.toInt());
        if (!w || w->maker.isEmpty())
            return false;
        if (scope(*w) == policy::Scope::docs || w->paths == QStringList{".factory"})
            continue;
        first = first ? first : w;
        busy += w->contributors;
        jobs.append(QJsonObject{{"title", w->title},
                                {"task", w->goal},
                                {"promises", QJsonArray::fromStringList(w->expects)}});
    }
    const auto items = record["items"].toArray();
    const auto space = spaces.find(merged.value("space").toString());
    const auto tip = space ? spaces.tip(*space) : QString();
    if (!first || jobs.size() < 2 || items.isEmpty() || tip.isEmpty() ||
        !runnable(record["result"].toInt()))
        return false;
    const auto maker = critic(*first);
    const auto everyone = people();
    const auto fresh =
        std::ranges::find_if(everyone, [&](const QString &name) { return !busy.contains(name); });
    if (fresh == everyone.end() || !usable(maker))
        return false;
    auto next = prepare(project, *space, tip, book(project, merged.value("revision").toInt()), false);
    if (!next.asks.empty() || !next.subject.guide.start)
        return false;
    Mission mission{{next.subject.order, next.subject.guide},
                    next.subject.base,
                    "Finished work, put together",
                    {},
                    {mixing},
                    merged.value("files").toStringList(),
                    record["opening"].toObject()};
    mission.jobs = jobs;
    for (const auto &item : items) {
        Tried one;
        one.title = item[u"title"].toString();
        one.screen = item[u"screen"].toObject();
        mission.screens.push_back(one);
    }
    if (!mission.journey.guide.tool)
        mission.journey.chrome = window();
    auto &going = probes[together];
    going.turn = ++turns;
    going.who = *fresh;
    going.maker = maker;
    going.payer = first->id;
    going.marks = marks;
    going.clock.start();
    going.tester = std::make_unique<Tester>(std::move(mission), runtime(maker));
    connect(
        going.tester.get(), &Tester::finished, this, [this, turn = going.turn] { mingled(turn); },
        Qt::QueuedConnection);
    merged["proven"] = false;
    merged["waiting"] = true;
    remember();
    going.tester->start();
    return true;
}
void Crew::mingled(int turn) {
    const auto found = probes.find(together);
    if (found == probes.end() || found->second.turn != turn)
        return;
    const auto tester = std::move(found->second.tester);
    const auto who = found->second.who;
    const auto maker = found->second.maker;
    const auto marks = found->second.marks;
    meter(found->second.payer, who, "test", maker, found->second.clock, tester->usage());
    probes.erase(found);
    if (!tester->trouble().isEmpty())
        trouble = tester->trouble();
    ranOut(maker, tester->kind(), tester->trouble());
    auto record = merged.value("tried").toMap();
    if (tester->result() == Result::fail) {
        const auto bad = std::ranges::find(tester->probed(), Result::fail, &Probed::result);
        record["result"] = int(Result::fail);
        record["note"] =
            plain(bad->seen.title + ": " + (bad->note.isEmpty() ? bad->seen.note : bad->note), 300);
        record["mixed"] = true;
    }
    if (tester->result() != Result::error)
        for (const auto &id : merged.value("jobs").toList())
            store.note(id.toInt(), who, "tried the jobs together");
    merged["tried"] = record;
    proven(marks);
    if (merged.value("proven").toBool() && delivering())
        return offer();
    publish();
}
void Crew::overlook() {
    trouble.clear();
    auto record = merged.value("tried").toMap();
    if (!record.value("mixed").toBool() || merged.value("waiting").toBool())
        return publish();
    record["result"] = int(Result::skipped);
    record["mixed"] = false;
    record["note"] = "You said this is fine.";
    merged["tried"] = record;
    const auto tests = merged.value("tests").toMap();
    proven({static_cast<Result>(tests.value("result", int(Result::pass)).toInt()),
            tests.value("note").toString(), tests.value("output").toStringList()});
    if (merged.value("proven").toBool() && delivering())
        return offer();
    publish();
}
void Crew::unfinished(const Work &w, const QString &why) {
    auto record = current(w).value_or(QJsonObject{});
    if (record.isEmpty())
        return;
    record["probed"] = true;
    record["gap"] = "No bot finished testing this. " + why;
    tried(w.id, record);
}
void Crew::unprobe(int id) {
    const auto found = probes.find(id);
    if (found == probes.end())
        return;
    meter(id == together ? found->second.payer : id, found->second.who, "test", found->second.maker,
          found->second.clock, found->second.tester->usage());
    probes.erase(found);
}
void Crew::probed(int id, int turn) {
    const auto found = probes.find(id);
    if (found == probes.end() || found->second.turn != turn)
        return;
    const auto who = found->second.who;
    const auto maker = found->second.maker;
    const auto tester = std::move(found->second.tester);
    meter(id, who, "test", maker, found->second.clock, tester->usage());
    probes.erase(found);
    auto *w = find(id);
    const auto space = w ? spaces.find(w->space) : std::nullopt;
    if (!w || !current(*w) || !space || spaces.fingerprint(*space) != w->fingerprint)
        return publish();
    if (!tester->trouble().isEmpty())
        trouble = tester->trouble();
    if (ranOut(maker, tester->kind(), tester->trouble()) && usable(critic(*w)) && probe(*w))
        return publish();
    auto record = tryout(id);
    auto items = record["items"].toArray();
    QJsonArray known;
    QStringList seen;
    QStringList output;
    for (const auto &one : tester->probed()) {
        if (one.result == Result::skipped)
            continue;
        auto shown = one.seen;
        shown.result = one.result == Result::missing ? Result::unsure : one.result;
        if (!one.note.isEmpty())
            shown.note = one.note;
        auto item = entry(shown, album(id) + "/" + w->fingerprint.left(12) + "-" +
                                     QString::number(items.size()) + ".png");
        item["by"] = who;
        items.append(item);
        if (known.size() < kept && (one.result == Result::pass || one.result == Result::fail))
            known.append(QJsonObject{{"title", one.seen.title},
                                     {"about", one.about},
                                     {"works", one.result == Result::pass},
                                     {"lines", QJsonArray::fromStringList(one.steps)}});
        if (one.result == Result::pass)
            seen.append(one.about);
        if (one.result == Result::fail)
            output << one.seen.title + ":" << one.steps
                   << "Stopped at: " + one.seen.step + ". " + one.seen.note << one.note
                   << one.seen.complaints << shownBy(one.seen);
    }
    QStringList untested;
    for (const auto &promise : w->expects)
        if (!seen.contains(promise))
            untested.append(promise);
    record["items"] = items;
    record["known"] = known;
    record["probed"] = true;
    if (tester->result() == Result::error)
        record["gap"] = "No bot finished testing this. " + tester->note();
    else
        record["untested"] = QJsonArray::fromStringList(untested);
    if (tester->result() == Result::fail) {
        record["result"] = int(Result::fail);
        record["note"] = tester->note();
        record["output"] = QJsonArray::fromStringList(output);
    }
    tried(id, record);
    store.note(id, who, maker.isEmpty() ? "tested it" : "tested it with " + called(maker));
    if (rally(*w))
        return;
    gather();
    publish();
}
void Crew::save(const Space &made, const QVariantList &jobs) const {
    if (!readGuide(made.tree, "HEAD").start)
        return;
    const QDir pages(made.tree + "/.factory/features");
    auto room = full - pages.entryList({"*.md"}, QDir::Files).size();
    for (const auto &id : jobs) {
        const auto w = std::ranges::find(works, id.toInt(), &Work::id);
        if (w == works.end() || !current(*w))
            continue;
        const auto known = tryout(id.toInt())["known"].toArray();
        int saved = 0;
        for (const auto &one : known) {
            if (room <= 0 || saved == 2)
                break;
            if (!w->expects.contains(one[u"about"].toString()) || !one[u"works"].toBool())
                continue;
            const auto title = one[u"title"].toString();
            auto name = title.toLower().replace(QRegularExpression("[^a-z0-9]+"), "-").left(50);
            name.remove(QRegularExpression("^-|-$"));
            QFile file(pages.filePath((name.isEmpty() ? "job-" + id.toString() : name) + ".md"));
            if (file.exists() || !pages.mkpath("."))
                continue;
            QString text =
                "# " + title + "\n\n" + one[u"about"].toString().simplified() + "\n\n## Try it\n\n";
            for (const auto &step : one[u"lines"].toArray())
                text += "- " + step.toString() + "\n";
            if (file.open(QIODevice::WriteOnly) && file.write(text.toUtf8()) > 0) {
                ++saved;
                --room;
            }
        }
    }
    spaces.commit(made, "Keep what was tried");
}
}
