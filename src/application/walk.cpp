#include "walk.hpp"
namespace live {
using policy::Result;
QStringList shownBy(const Tried &one) {
    const auto text = one.screen["text"].toString().simplified();
    if (one.result != Result::fail || text.isEmpty())
        return {};
    return {(one.screen.contains("ran")
                 ? "The latest run was \"" + one.screen["ran"].toString() + "\". It printed: "
                 : QString("The page showed: ")) +
            text.left(600)};
}
Walk::Walk(Journey where, Limits most) : journey(std::move(where)), limits(most) {
    clock.setSingleShot(true);
    connect(&clock, &QTimer::timeout, this, [this] {
        if (browser && browser->waking())
            return clock.start(journey.warmup);
        fault = true;
        end(Result::error,
            ("The project started but never got ready, so it was stopped. " + waited).trimmed());
    });
}
Walk::~Walk() = default;
void Walk::start() {
    const auto &guide = journey.guide;
    if (!guide.found)
        return end(Result::missing, "The project has no guide yet.");
    fault = !guide.trouble.isEmpty();
    if (fault)
        return end(Result::error, guide.trouble);
    if (guide.features.empty())
        return end(Result::missing, "The guide doesn't list any features.");
    if (!guide.tool && Browser::find().isEmpty())
        return end(Result::unsupported, "Trying it out needs Google Chrome on this Mac.");
    if (!journey.packages)
        return guide.tool ? drill() : serve();
    stage = Stage::shopping;
    host(shopping(journey.order, *journey.packages, journey.keep));
}
void Walk::host(const Outing &order) {
    if (cell) {
        cell->disconnect(this);
        cell.release()->deleteLater();
    }
    cell = std::make_unique<Cell>();
    connect(cell.get(), &Cell::finished, this, &Walk::left);
    cell->start(order, limits);
}
void Walk::serve() {
    const int port = freePort(journey.guide.port);
    if (!port)
        return end(Result::error,
                   "Port " + QString::number(journey.guide.port) + " is already in use on this Mac.");
    boot(port);
    browser = std::make_unique<Browser>(journey.patience, journey.chrome);
    connect(browser.get(), &Browser::acted, this, &Walk::answered);
    connect(browser.get(), &Browser::opened, this, [this] {
        if (stage != Stage::starting)
            return step();
        clock.start(journey.warmup);
        knock();
    });
    connect(browser.get(), &Browser::pictured, this, [this](const QByteArray &png) {
        if (stage != Stage::trying)
            return;
        all[page].picture = png;
        browser->read();
    });
    connect(browser.get(), &Browser::told, this, [this](const QJsonObject &screen) {
        if (looking) {
            looking = false;
            first = screen;
            stage = Stage::trying;
            return next();
        }
        if (stage != Stage::trying)
            return;
        all[page].screen = screen;
        if (all[page].result == Result::fail && doubted.insert(page).second)
            again.push_back(page);
        if (alone)
            return retry();
        ++page;
        next();
    });
    connect(browser.get(), &Browser::died, this, [this] {
        end(Result::error, browser->waking() ? "The browser didn't open, so nothing was tried."
                                             : "The browser stopped before it was done.");
    });
    browser->start(port);
}
void Walk::boot(int port) {
    auto order = journey.order;
    order.command = *journey.guide.start;
    order.port = port;
    if (journey.packages)
        order.installed = journey.keep;
    stage = Stage::starting;
    home = port;
    host(order);
    clock.start(journey.warmup);
}
void Walk::retry() {
    alone = true;
    if (again.empty())
        return wrap();
    page = again.front();
    again.erase(again.begin());
    cell->disconnect(this);
    cell.reset();
    boot(home);
    knock();
}
void Walk::left() {
    if (stage == Stage::over)
        return;
    const auto seen = cell->outcome();
    if (stage == Stage::shopping) {
        if (seen.how == Ran::passed)
            return journey.guide.tool ? drill() : serve();
        said = seen.tail.split('\n', Qt::SkipEmptyParts);
        return end(Result::error, "The project's packages couldn't be installed.");
    }
    if (journey.guide.tool && seen.how != Ran::full && seen.how != Ran::broken)
        return drilled();
    fault = true;
    end(Result::error, seen.how == Ran::full ? "The project used too much disk space, so it was stopped."
                       : seen.how == Ran::late    ? "Trying it out took too long, so it was stopped."
                       : stage == Stage::starting ? "The project stopped before it was ready."
                                                  : "The project stopped while it was being tried.");
}
void Walk::knock() {
    browser->act({Act::open, journey.guide.ready});
}
void Walk::answered(bool ok, const QString &note) {
    if (stage == Stage::starting) {
        if (!ok) {
            waited = note;
            QTimer::singleShot(300, this, [this] {
                if (stage == Stage::starting)
                    knock();
            });
            return;
        }
        clock.stop();
        if (!alone && !journey.apart) {
            looking = true;
            return browser->read();
        }
        stage = Stage::trying;
        if (!alone)
            return next();
        const auto &feature = journey.guide.features[page];
        all[page] = {feature.file, feature.title, Result::missing, 0,
                     static_cast<int>(feature.acts.size())};
        return browser->fresh();
    }
    if (stage != Stage::trying)
        return;
    auto &now = all[page];
    if (!ok) {
        now.result = Result::fail;
        now.note = note;
    } else if (++now.done < now.steps)
        return step();
    else
        now.result = Result::pass;
    now.complaints = browser->complaints();
    browser->snap();
}
void Walk::spread() {
    for (const auto &feature : journey.guide.features) {
        if (feature.trouble.isEmpty())
            again.push_back(all.size());
        all.push_back({feature.file,
                       feature.title,
                       Result::missing,
                       0,
                       static_cast<int>(feature.acts.size()),
                       {},
                       feature.trouble});
    }
    alone = true;
    if (again.empty())
        return wrap();
    page = again.front();
    again.erase(again.begin());
    browser->fresh();
}
void Walk::next() {
    if (journey.apart)
        return spread();
    for (; page < journey.guide.features.size(); ++page) {
        const auto &feature = journey.guide.features[page];
        all.push_back(
            {feature.file, feature.title, Result::missing, 0, static_cast<int>(feature.acts.size())});
        if (feature.trouble.isEmpty())
            return browser->fresh();
        all.back().note = feature.trouble;
    }
    retry();
}
void Walk::wrap() {
    const auto count = [&](Result result) { return std::ranges::count(all, result, &Tried::result); };
    if (count(Result::fail))
        return end(Result::fail, "Something doesn't work the way the guide says.");
    if (count(Result::missing))
        return end(Result::missing, "Some features couldn't be tried.");
    end(Result::pass, "Everything in the guide works.");
}
void Walk::step() {
    auto &now = all[page];
    const auto &act = journey.guide.features[page].acts[static_cast<size_t>(now.done)];
    now.step = act.line;
    browser->act(act);
}
void Walk::end(Result result, const QString &note) {
    if (stage == Stage::over)
        return;
    stage = Stage::over;
    clock.stop();
    verdict = result;
    why = note;
    if (cell && said.isEmpty() && result != Result::pass)
        said = cell->printed().split('\n', Qt::SkipEmptyParts);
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
