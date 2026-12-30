#include "crew.hpp"
#include "fence.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <algorithm>
#include <ranges>
namespace live {
using office::Phase;
using office::Work;
namespace {
const QString doing = "worked with ";
const QString reading = "checked with ";
}
const Maker *Crew::known(const QString &maker) const {
    const auto found = std::ranges::find(makers, maker, &Maker::id);
    return found == makers.end() ? nullptr : &*found;
}
QString Crew::called(const QString &maker) const {
    const auto *found = known(maker);
    return found ? found->name : QString();
}
QStringList Crew::allowed(const QString &where) const {
    QStringList all;
    if (practising(where))
        return all;
    const auto saved = store.setting("maker:" + where).split(',');
    for (const auto &maker : makers)
        if (saved.contains(maker.id))
            all.append(maker.id);
    return all;
}
QString Crew::placed(const QString &maker) const {
    const auto *found = known(maker);
    if (!found)
        return agent.binary;
    if (!found->places)
        return found->runtime.binary;
    for (const auto &place : found->places())
        if (const auto key = fenceKey(place); !key.isEmpty() && store.setting("fence:" + key) == "held")
            return place;
    return {};
}
Runtime Crew::runtime(const QString &maker) const {
    const auto *found = known(maker);
    if (!found)
        return agent;
    auto made = found->runtime;
    if (found->places)
        made.args.append(placed(maker));
    return made;
}
Crew::Fit Crew::fit(const QString &maker) const {
    const auto *found = known(maker);
    if (!found || !found->places || !placed(maker).isEmpty())
        return {Fit::ready, {}};
    const auto places = found->places();
    if (places.isEmpty())
        return {Fit::missing, found->name + " isn't installed on this Mac."};
    QString hole;
    for (const auto &place : places | std::views::take(3)) {
        const auto key = fenceKey(place);
        const auto said = store.setting("fence:" + key);
        if (said.isEmpty() && !surveyed.contains(key))
            return {Fit::checking, "Checking that " + found->name + " stays inside its copy."};
        if (hole.isEmpty())
            hole = said;
    }
    return hole.isEmpty() ? Fit{Fit::broken, found->name + " couldn't be tested, so bots won't use it. "
                                                           "Check that it opens in Terminal."}
                          : Fit{Fit::unsafe, "Bots won't use this version of " + found->name +
                                                 ". In a test it could " + hole + "."};
}
bool Crew::settling(const QString &maker) const {
    const auto now = fit(maker).now;
    return now == Fit::checking || (now == Fit::ready && known(maker) && !models.contains(maker) &&
                                    !surveyed.contains("models:" + maker));
}
bool Crew::usable(const QString &maker) const {
    return fit(maker).now == Fit::ready && !spent.contains(maker);
}
QString Crew::lead(const QString &where) const {
    const auto all = allowed(where);
    for (const auto &maker : all)
        if (usable(maker))
            return maker;
    for (const auto &maker : all)
        if (fit(maker).now == Fit::checking)
            return maker;
    return all.value(0);
}
QString Crew::hired() const {
    return lead(project);
}
QStringList Crew::others(const Work &w) const {
    QStringList all;
    for (const auto &maker : allowed(w.project))
        if (maker != w.maker && usable(maker))
            all.append(maker);
    return all;
}
QString Crew::obstacle(const QString &maker) const {
    if (const auto how = fit(maker); how.now != Fit::ready)
        return how.about;
    const auto out = spent.find(maker);
    return out == spent.end() ? QString() : out->second;
}
bool Crew::ranOut(const QString &maker, const QString &kind, const QString &why) {
    if (kind == "taken back")
        return true;
    static const QStringList kinds{"limit", "sign in", "missing"};
    if (maker.isEmpty() || !kinds.contains(kind))
        return false;
    spent[maker] = why;
    return true;
}
void Crew::assign(Work &w) {
    const auto all = allowed(w.project);
    if (all.contains(w.maker) && (usable(w.maker) || fit(w.maker).now == Fit::checking))
        return;
    const auto next = lead(w.project);
    if (next == w.maker)
        return;
    if (!w.maker.isEmpty() && !next.isEmpty())
        store.note(w.id, w.owner, "moved to " + called(next));
    if (!w.maker.isEmpty() || next.isEmpty()) {
        w.model.clear();
        w.effort.clear();
    }
    w.maker = next;
    if (const auto found = models.find(next);
        found != models.end() &&
        std::ranges::find(found->second, w.model, &Model::id) == found->second.end()) {
        w.model.clear();
        w.effort.clear();
    }
    store.save(w);
}
std::vector<Model> Crew::menu(const QString &where) const {
    std::vector<Model> all;
    for (const auto &maker : allowed(where))
        if (const auto found = models.find(maker); found != models.end() && usable(maker))
            all.insert(all.end(), found->second.begin(), found->second.end());
    return all;
}
void Crew::learn() {
    if (scout)
        return;
    auto wanted = allowed(project);
    for (const auto &where : flows)
        for (const auto &maker : allowed(where))
            if (!wanted.contains(maker))
                wanted.append(maker);
    for (const auto &maker : wanted) {
        const auto *found = known(maker);
        if (found->places)
            for (const auto &place : found->places() | std::views::take(3)) {
                const auto key = fenceKey(place);
                const auto said = store.setting("fence:" + key);
                if (said == "held")
                    break;
                if (said.isEmpty() && !surveyed.contains(key))
                    return test(*found, place, key);
            }
        if (fit(maker).now == Fit::ready && !models.contains(maker) &&
            !surveyed.contains("models:" + maker))
            return survey(*found);
    }
}
void Crew::test(const Maker &maker, const QString &place, const QString &key) {
    auto how = maker.runtime;
    how.args.append(place);
    how.patience = 120000;
    scout = std::make_unique<Errand>(how, QJsonObject{{"ask", "fence"}});
    connect(scout.get(), &Errand::finished, this, [this, key](bool ok) {
        surveyed.insert(key);
        for (const auto &frame : scout->answers())
            if (frame["type"] == "fence" && frame["worked"].toBool()) {
                const auto holes = frame["holes"].toVariant().toStringList();
                if (ok && holes.isEmpty())
                    store.setting("fence:" + key, "held");
                else if (!holes.isEmpty())
                    store.setting("fence:" + key, holes.join(", "));
            }
        scouted();
    });
}
void Crew::survey(const Maker &maker) {
    scout = std::make_unique<Errand>(runtime(maker.id), QJsonObject{{"ask", "models"}});
    connect(scout.get(), &Errand::finished, this, [this, id = maker.id](bool ok) {
        surveyed.insert("models:" + id);
        auto found = ok ? readModels(scout->answers()) : std::vector<Model>{};
        for (auto &model : found)
            model.maker = id;
        if (found.empty())
            trouble = called(id) + " isn't answering. Check that it's installed and signed in.";
        else
            models[id] = found;
        scouted();
    });
}
void Crew::scouted() {
    scout.release()->deleteLater();
    learn();
    if (chief.waiting && !settling(hired()))
        talk(chief.planning);
    ponder(project);
    pump();
}
void Crew::hire(const QStringList &chosen) {
    if (practising(project) ||
        std::ranges::any_of(chosen, [&](const QString &maker) { return !known(maker); }))
        return publish();
    trouble.clear();
    const auto before = allowed(project);
    store.setting(slot("maker"), chosen.join(','));
    for (const auto &maker : before)
        if (!chosen.contains(maker))
            dismissed(maker);
    for (const auto &maker : chosen)
        if (!before.contains(maker))
            spent.erase(maker);
    surveyed.clear();
    learn();
    pump();
}
void Crew::dismissed(const QString &maker) {
    const auto why = "You took back " + called(maker) + "'s permission here.";
    if (chief.maker == maker && (chief.errand || chief.waiting)) {
        chief.errand.reset();
        chief.waiting = false;
        hitch = why;
    }
    if (musing.maker == maker && musing.where == project)
        musing.errand.reset();
    std::vector<office::Finding> cut;
    std::erase_if(reviews, [&](const auto &entry) {
        const auto *w = find(entry.first);
        if (!w || w->project != project || entry.second.maker != maker)
            return false;
        for (const auto &q : entry.second.questions)
            cut.push_back({0,
                           w->id,
                           q.rule,
                           q.part,
                           policy::Result::error,
                           entry.second.who,
                           why,
                           {},
                           w->fingerprint});
        meter(w->id, entry.second);
        return true;
    });
    judge(cut);
    for (auto &[id, run] : runs)
        if (const auto *w = find(id); w && w->project == project && w->maker == maker) {
            run.trouble = why;
            run.kind = "taken back";
            run.pipe->stop();
        }
}
void Crew::shift(int id, const QString &maker) {
    auto *w = find(id);
    if (!w || w->phase != Phase::paused || w->maker.isEmpty() || !others(*w).contains(maker))
        return;
    trouble.clear();
    const auto before = *w;
    w->maker = maker;
    w->model.clear();
    w->effort.clear();
    if (!launch(id)) {
        *w = before;
        if (trouble.isEmpty())
            trouble = "There's no free spot, or another job needs those files first.";
        return publish();
    }
    flows.insert(w->project);
    pump();
}
QStringList Crew::workers(const Work &w) const {
    QStringList all;
    for (const auto &n : store.notes(w.id))
        if (n.event.startsWith(doing) && !all.contains(n.event.mid(doing.size())))
            all.append(n.event.mid(doing.size()));
    if (all.isEmpty() && !w.maker.isEmpty())
        all.append(called(w.maker));
    return all;
}
QString Crew::critic(const Work &w) const {
    if (w.maker.isEmpty())
        return {};
    const auto did = workers(w);
    for (const auto &maker : allowed(w.project))
        if (usable(maker) && !did.contains(called(maker)))
            return maker;
    return allowed(w.project).contains(w.maker) && usable(w.maker) ? w.maker : lead(w.project);
}
QString Crew::judgedBy(const Work &w) const {
    if (const auto found = reviews.find(w.id); found != reviews.end())
        return called(found->second.maker);
    for (const auto &n : store.notes(w.id) | std::views::reverse) {
        if (n.event.startsWith(reading))
            return n.event.mid(reading.size());
        if (n.event == "checked")
            return called(w.maker);
    }
    return called(critic(w));
}
QJsonObject Crew::handover(const Work &w, const Space &space) const {
    const auto files = spaces.changed(space).value_or(QStringList{});
    if (files.isEmpty())
        return {};
    QStringList passed;
    QStringList left;
    for (const auto id : policy::checked(book(w).profile, scope(w))) {
        const auto names = parts(w, id);
        for (int part = 0; part < names.size(); ++part)
            if (const auto *last = latest(w, id, part))
                (last->result == policy::Result::pass ? passed : left).append(names[part]);
    }
    QString said;
    for (const auto &n : store.notes(w.id))
        if (n.event.startsWith("said: "))
            said = n.event.mid(6);
    return {{"files already changed here", QJsonArray::fromStringList(files.mid(0, 40))},
            {"what the last bot said about it", said},
            {"checks that passed before", QJsonArray::fromStringList(passed)},
            {"checks still open", QJsonArray::fromStringList(left)}};
}
void Crew::meter(int id, const QString &who, const QString &what, const QString &maker,
                 const QElapsedTimer &clock, const QJsonObject &usage) {
    if (maker.isEmpty())
        return;
    const auto read = usage["read"].toInteger(-1);
    const auto wrote = usage["wrote"].toInteger(-1);
    const QJsonObject line{{"what", what},
                           {"maker", called(maker)},
                           {"seconds", clock.elapsed() / 1000},
                           {"tokens", read < 0 || wrote < 0 ? -1 : read + wrote}};
    store.note(id, who,
               "used: " + QString::fromUtf8(QJsonDocument(line).toJson(QJsonDocument::Compact)));
}
void Crew::meter(int id, const Review &review) {
    QJsonObject usage;
    if (review.errand)
        for (const auto &frame : review.errand->answers())
            if (frame["type"] == "usage")
                usage = frame;
    meter(id, review.who, "check", review.maker, review.clock, usage);
}
QVariantList Crew::bill(const std::vector<office::Note> &notes) {
    QVariantList lines;
    for (const auto &n : notes) {
        if (!n.event.startsWith("used: "))
            continue;
        const auto one = QJsonDocument::fromJson(n.event.mid(6).toUtf8()).object().toVariantMap();
        const auto tokens = one["tokens"].toLongLong();
        QVariantMap sum{{"what", one["what"]},
                        {"maker", one["maker"]},
                        {"seconds", one["seconds"].toLongLong()},
                        {"tokens", qMax(0LL, tokens)},
                        {"unsure", tokens < 0}};
        qsizetype at = 0;
        while (at < lines.size() &&
               (lines[at].toMap()["what"] != sum["what"] || lines[at].toMap()["maker"] != sum["maker"]))
            ++at;
        if (at == lines.size()) {
            lines.append(sum);
            continue;
        }
        const auto old = lines[at].toMap();
        for (const auto &part : {"seconds", "tokens"})
            sum[part] = old[part].toLongLong() + sum[part].toLongLong();
        sum["unsure"] = old["unsure"].toBool() || tokens < 0;
        lines[at] = sum;
    }
    return lines;
}
QVariantList Crew::roster() const {
    static const QStringList states{"ready", "checking", "missing", "unsafe", "broken"};
    const auto here = allowed(project);
    QVariantList all;
    for (const auto &maker : makers) {
        const auto how = fit(maker.id);
        const bool in = here.contains(maker.id);
        const bool quiet = how.now == Fit::checking && !in;
        all.append(QVariantMap{{"id", maker.id},
                               {"name", maker.name},
                               {"company", maker.company},
                               {"allowed", in},
                               {"fit", quiet ? "ready" : states[int(how.now)]},
                               {"about", quiet ? QString() : how.about}});
    }
    return all;
}
}
