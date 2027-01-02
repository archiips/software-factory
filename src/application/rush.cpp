#include "rush.hpp"
#include <QJsonArray>
#include <utility>
namespace live {
namespace {
constexpr size_t longest = 40;
constexpr qint64 proving = 60000;
constexpr int late = 400;
Act typed(const QString &what, const QString &where) {
    return {Act::type, what, where,
            what.size() > 200
                ? "type " + QString::number(what.size()) + " letters into \"" + where + "\""
                : "type \"" + what + "\" into \"" + where + "\""};
}
}
Rush::Rush(Journey where, quint32 seed, int most, std::vector<Act> replay, Limits cap)
    : journey(std::move(where)), limits(cap), dice(seed), budget(most), wanted(std::move(replay)),
      replaying(!wanted.empty()) {
    clock.setSingleShot(true);
    connect(&clock, &QTimer::timeout, this, [this] {
        if (browser && browser->waking())
            return clock.start(journey.warmup);
        end();
    });
}
Rush::~Rush() = default;
void Rush::start() {
    const auto &guide = journey.guide;
    home = guide.found && !guide.tool && guide.start && !Browser::find().isEmpty() ? freePort(guide.port)
                                                                                   : 0;
    if (!home)
        return end();
    browser = std::make_unique<Browser>(journey.patience, journey.chrome);
    browser->hurry();
    connect(browser.get(), &Browser::acted, this, [this](bool ok, const QString &) { answered(ok); });
    connect(browser.get(), &Browser::offered, this, &Rush::offered);
    connect(browser.get(), &Browser::died, this, &Rush::end);
    connect(browser.get(), &Browser::opened, this, [this] {
        if (stage == Stage::over)
            return;
        pale = false;
        step = 0;
        path.clear();
        browser->act({Act::open, journey.guide.ready});
    });
    boot();
    browser->start(home);
}
void Rush::boot() {
    auto order = journey.order;
    order.command = *journey.guide.start;
    order.port = home;
    ready = false;
    ++round;
    if (cell)
        cell->disconnect(this);
    cell.reset();
    cell = std::make_unique<Cell>();
    connect(cell.get(), &Cell::finished, this, &Rush::left);
    cell->start(order, limits);
    clock.start(journey.warmup);
}
void Rush::knock() {
    if (knocking)
        return;
    knocking = true;
    QTimer::singleShot(150, this, [this] {
        knocking = false;
        if (stage != Stage::over && !ready)
            browser->act({Act::open, journey.guide.ready});
    });
}
void Rush::check() {
    QTimer::singleShot(late, this, [this, now = round] {
        if (stage != Stage::over && ready && now == round)
            browser->offer();
    });
}
void Rush::left() {
    if (stage == Stage::over)
        return;
    if (!ready)
        return stage == Stage::proving ? judge(false) : end();
    seen = "The project stopped.";
    if (stage == Stage::proving)
        return judge(true);
    prove();
}
QString Rush::trouble() const {
    for (const auto &one : browser->complaints())
        if (!usual.contains(one) && !doubtful.contains(one))
            return one;
    return {};
}
void Rush::answered(bool ok) {
    if (stage == Stage::over || knocking)
        return;
    if (!ready) {
        if (!ok)
            return knock();
        ready = true;
        clock.stop();
        return first ? check() : browser->fresh();
    }
    if (stage != Stage::proving)
        return browser->offer();
    if (ok && step < trial.size())
        return browser->act(trial[step++]);
    if (!ok)
        trial.resize(step ? step - 1 : 0);
    check();
}
void Rush::offered(const QJsonObject &screen) {
    if (stage == Stage::over || !ready)
        return;
    const auto choices = screen["choices"].toArray();
    if (first) {
        first = false;
        for (const auto &one : browser->complaints())
            usual.insert(one);
        if (choices.isEmpty())
            return end();
        worked = true;
        spent.start();
        proof.start();
        trial = wanted;
        stage = replaying ? Stage::proving : Stage::roaming;
        return browser->fresh();
    }
    if (const auto now = trouble(); !now.isEmpty()) {
        seen = now;
        return stage == Stage::proving ? judge(true) : prove();
    }
    if (screen["blank"].toBool()) {
        if (!pale) {
            pale = true;
            return check();
        }
        seen = "The page went blank.";
        if (stage == Stage::proving)
            return judge(true);
        if (!doubtful.contains(seen))
            return prove();
    }
    pale = false;
    if (stage == Stage::proving)
        return judge(false);
    if (spent.elapsed() > budget)
        return end();
    if (choices.isEmpty() || path.size() >= longest)
        return browser->fresh();
    move(choices);
}
void Rush::move(const QJsonArray &choices) {
    static const QStringList texts{"Emma",  "0",
                                   "-1",    "99999999999",
                                   " ",     QString::fromUtf8("na\u00efve \U0001F642 \u65e5\u672c"),
                                   "<b>'&", QString(5000, 'a')};
    const auto any = [this](qsizetype size) { return dice.bounded(static_cast<int>(size)); };
    auto at = any(choices.size());
    if (!path.empty() && path.back().kind == Act::type && any(2)) {
        bool past = false;
        for (int i = 0; i < choices.size(); ++i) {
            const auto one = choices[i].toObject();
            if (past && one["kind"].toString() == "click") {
                at = i;
                break;
            }
            past |= one["kind"].toString() == "type" && one["name"].toString() == path.back().where;
        }
    }
    Act act;
    if (!path.empty() && path.back().kind == Act::click && !any(5)) {
        act = path.back();
    } else {
        const auto one = choices[at].toObject();
        const auto name = one["name"].toString();
        const auto from = one["from"].toArray();
        if (one["kind"].toString() == "type")
            act = typed(texts[any(texts.size())], name);
        else if (one["kind"].toString() == "choose" && !from.isEmpty()) {
            const auto pick = from[any(from.size())].toString();
            act = {Act::choose, pick, name, "choose \"" + pick + "\" in \"" + name + "\""};
        } else
            act = {Act::click, name, {}, "click \"" + name + "\""};
    }
    ++count;
    path.push_back(act);
    browser->act(act);
}
void Rush::prove() {
    suspect = seen;
    if (path.empty())
        return shrug();
    stage = Stage::proving;
    proof.start();
    wanted = path;
    sizes.clear();
    for (size_t size = 1, next = 2; size < path.size(); size = std::exchange(next, size + next))
        sizes.push_back(size);
    sizes.push_back(path.size());
    std::ranges::reverse(sizes);
    grow();
}
void Rush::shrug() {
    doubtful.insert(suspect);
    trial.clear();
    stage = Stage::roaming;
    boot();
    knock();
}
void Rush::grow() {
    if (sizes.empty() || proof.elapsed() > proving)
        return shrug();
    const auto size = static_cast<std::ptrdiff_t>(sizes.back());
    sizes.pop_back();
    attempt({wanted.end() - size, wanted.end()});
}
void Rush::attempt(std::vector<Act> steps) {
    trial = std::move(steps);
    boot();
    knock();
}
void Rush::judge(bool broke) {
    const bool found = broke && !trial.empty();
    if (found)
        best = Broke{trial, seen};
    if (replaying)
        return end();
    if (!best)
        return grow();
    if (!found)
        ++dropped;
    trim();
}
void Rush::trim() {
    if (dropped >= best->steps.size() || best->steps.size() < 2 || best->steps.size() > 12 ||
        proof.elapsed() > proving)
        return end();
    auto fewer = best->steps;
    fewer.erase(fewer.begin() + static_cast<std::ptrdiff_t>(dropped));
    attempt(std::move(fewer));
}
void Rush::end() {
    if (stage == Stage::over)
        return;
    stage = Stage::over;
    clock.stop();
    if (browser) {
        browser->disconnect(this);
        browser.release()->deleteLater();
    }
    if (cell) {
        cell->disconnect(this);
        cell.release()->deleteLater();
    }
    emit finished();
}
}
