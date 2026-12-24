#include "session.hpp"
#include <algorithm>
namespace office {
Registry sampleProviders() {
    return {{"Orbit", {true, true, false}}, {"Relay", {false, false, true}}};
}
std::vector<Event> sample() {
    using enum Kind;
    return {{{"Orbit", 7}, 1, start}, {{"Relay", 7}, 1, start},  {{"Orbit", 8}, 1, start},
            {{"Relay", 9}, 1, start}, {{"Orbit", 10}, 1, start}, {{"Relay", 11}, 1, start},
            {{"Orbit", 7}, 2, ask},   {{"Orbit", 7}, 2, ask},    {{"Orbit", 8}, 2, finish},
            {{"Relay", 9}, 2, fail},  {{"Orbit", 10}, 2, stop},  {{"Relay", 11}, 2, disconnect},
            {{"Orbit", 10}, 1, ask},  {{"Relay", 9}, 3, finish}};
}
bool apply(Rows &rows, const Event &e, const Registry &providers) {
    if (!providers.contains(e.key.provider) || e.key.native <= 0 || e.sequence <= 0)
        return false;
    auto it = std::ranges::find(rows, e.key, &Session::key);
    if (it == rows.end()) {
        if (e.kind != Kind::start || e.sequence != 1)
            return false;
        rows.push_back({e.key, providers.at(e.key.provider), 1});
        return true;
    }
    if (!it->online || e.sequence <= it->sequence || e.kind == Kind::start)
        return false;
    if (e.kind == Kind::disconnect || e.sequence - it->sequence != 1) {
        it->online = false;
        it->sequence = e.sequence;
        return true;
    }
    if (it->state != State::running && it->state != State::waiting)
        return false;
    switch (e.kind) {
    case Kind::ask:
        it->state = State::waiting;
        break;
    case Kind::finish:
        it->state = State::finished;
        break;
    case Kind::stop:
        it->state = State::stopped;
        break;
    case Kind::fail:
        it->state = State::failed;
        break;
    default:
        return false;
    }
    it->sequence = e.sequence;
    return true;
}
std::vector<Moment> history(const std::vector<Event> &trace, const Registry &registry) {
    using enum Outcome;
    Rows rows;
    std::vector<Moment> result;
    for (const auto &e : trace) {
        const auto before = std::ranges::find(rows, e.key, &Session::key);
        auto outcome = unknown;
        if (before != rows.end())
            outcome = e.sequence == before->sequence  ? repeated
                      : e.sequence < before->sequence ? late
                                                      : closed;
        if (apply(rows, e, registry)) {
            const auto &now = *std::ranges::find(rows, e.key, &Session::key);
            outcome = now.online || e.kind == Kind::disconnect ? accepted : gap;
        }
        result.push_back({e, outcome});
    }
    return result;
}
Rows replay(const std::vector<Event> &trace, const Registry &registry) {
    Rows rows;
    for (const auto &e : trace)
        apply(rows, e, registry);
    return rows;
}
}
