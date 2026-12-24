#pragma once
#include <compare>
#include <map>
#include <string>
#include <vector>

namespace office {
enum class State { waiting, running, finished, failed, stopped };
enum class Kind { start, ask, finish, fail, stop, disconnect };
struct Capabilities {
    bool decisions{}, resume{}, cost{};
    bool operator==(const Capabilities &) const = default;
};
using Registry = std::map<std::string, Capabilities>;
struct Key {
    std::string provider;
    int native;
    auto operator<=>(const Key &) const = default;
};
struct Event {
    Key key;
    int sequence;
    Kind kind;
};
struct Session {
    Key key;
    Capabilities caps;
    int sequence;
    State state = State::running;
    bool online = true;
    bool actionable() const {
        return online && caps.decisions && state == State::waiting;
    }
    bool operator==(const Session &) const = default;
};
using Rows = std::vector<Session>;
Registry sampleProviders();
std::vector<Event> sample();
bool apply(Rows &, const Event &, const Registry &);
Rows replay(const std::vector<Event> &, const Registry & = sampleProviders());
}
