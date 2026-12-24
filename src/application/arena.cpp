#include "arena.hpp"
#include "store.hpp"
#include <algorithm>
namespace office {
namespace {
const QStringList names{"list", "office", "timeline"};
QString label(const Key &key) {
    return QString::fromStdString(key.provider) + " #" + QString::number(key.native);
}
}
Arena::Arena(QString database, std::uint32_t first, std::function<qint64()> clock)
    : path(std::move(database)), now(std::move(clock)), seed(first) {
    if (!now) {
        QElapsedTimer timer;
        timer.start();
        now = [timer] { return timer.elapsed(); };
    }
    try {
        const Store db(path);
        const auto saved = db.setting("home");
        if (names.contains(saved))
            preferred = saved;
        run = db.comparisons();
        rounds = db.rounds(run);
        favorite = db.favorite(run);
    } catch (const std::exception &) {
        trouble = "Saved results could not be read.";
    }
}
void Arena::begin() {
    if (stage != "intro" && stage != "results")
        return;
    rounds.clear();
    favorite.clear();
    trouble.clear();
    prepare();
}
void Arena::prepare() {
    current = exercise(seed++);
    const auto view = order(run)[rounds.size()];
    open = Round{view, seed - 1, 0, 0, false, false};
    wrong = 0;
    roster.replace(replay(current.trace));
    journal.replace(history(current.trace));
    stage = "ready";
    emit changed();
}
void Arena::go() {
    if (stage != "ready")
        return;
    stage = "search";
    begun = now();
    emit changed();
}
void Arena::choose(QString agent) {
    if (stage != "search" || agent.isEmpty())
        return;
    if (agent == label(current.answer)) {
        open->milliseconds = static_cast<int>(std::min<qint64>(now() - begun, INT_MAX));
        open->wrong = wrong;
        stage = "question";
    } else
        ++wrong;
    emit changed();
}
void Arena::answer(QString agent, bool approvable) {
    close(std::move(agent), approvable);
}
void Arena::unsure(QString agent) {
    close(std::move(agent), {});
}
void Arena::review() {
    if (stage != "intro" || rounds.size() != order(run).size())
        return;
    stage = "results";
    emit changed();
}
void Arena::close(QString agent, std::optional<bool> approvable) {
    if (stage != "question")
        return;
    open->named = agent == label(current.answer);
    open->scoped = approvable == sampleProviders().at(current.answer.provider).decisions;
    rounds.push_back(*open);
    open.reset();
    if (rounds.size() < order(run).size()) {
        prepare();
        return;
    }
    stage = "favorite";
    emit changed();
}
void Arena::favor(QString view) {
    if (stage != "favorite" || !names.contains(view))
        return;
    favorite = view;
    try {
        Store db(path);
        run = db.compare(rounds, favorite);
    } catch (const std::exception &) {
        trouble = "These results could not be saved.";
    }
    stage = "results";
    emit changed();
}
void Arena::adopt(QString view) {
    if (!names.contains(view))
        return;
    try {
        Store db(path);
        db.setting("home", view);
        preferred = view;
        trouble.clear();
    } catch (const std::exception &) {
        trouble = "Your choice could not be saved.";
    }
    emit homeChanged();
    emit changed();
}
void Arena::leave() {
    if (stage != "results" && stage != "intro") {
        rounds.clear();
        favorite.clear();
        try {
            const Store db(path);
            rounds = db.rounds(run);
            favorite = db.favorite(run);
        } catch (const std::exception &) {
            trouble = "Saved results could not be read.";
        }
    }
    open.reset();
    stage = "intro";
    emit changed();
}
QVariantMap Arena::state() const {
    QVariantMap out{{"stage", stage},
                    {"round", static_cast<int>(rounds.size()) + (open ? 1 : 0)},
                    {"total", 6},
                    {"trouble", trouble}};
    if (open) {
        QVariantMap projects;
        QVariantMap jobs;
        for (const auto &m : current.team) {
            projects[label(m.key)] = QString::fromStdString(m.project);
            jobs[label(m.key)] = QString::fromStdString(m.job);
        }
        QStringList choices;
        for (const auto &key : current.choices)
            choices.append(label(key));
        out["view"] = names[static_cast<int>(open->view)];
        out["project"] = QString::fromStdString(current.project);
        out["wrong"] = wrong;
        out["projects"] = projects;
        out["jobs"] = jobs;
        out["choices"] = choices;
    }
    if (rounds.size() == 6) {
        QVariantList table;
        for (int i = 0; i < names.size(); ++i) {
            const auto s = score(rounds, static_cast<View>(i));
            table.append(QVariantMap{{"view", names[i]},
                                     {"seconds", s.milliseconds / 1000.0},
                                     {"wrong", s.wrong},
                                     {"understood", s.understood},
                                     {"rounds", s.rounds}});
        }
        const auto best = suggest(rounds);
        out["scores"] = table;
        out["favorite"] = favorite;
        out["suggestion"] = best ? names[static_cast<int>(*best)] : QString();
    }
    return out;
}
}
