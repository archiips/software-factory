#pragma once
#include "session.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <span>
namespace office {
enum class View { list, office, timeline };
struct Member {
    Key key;
    std::string project;
    std::string job;
};
struct Exercise {
    std::vector<Event> trace;
    std::vector<Member> team;
    Key answer;
    std::string project;
    std::vector<Key> choices;
};
struct Round {
    View view;
    std::uint32_t seed;
    int milliseconds;
    int wrong;
    bool named;
    bool scoped;
    bool operator==(const Round &) const = default;
};
struct Score {
    int milliseconds;
    int wrong;
    int understood;
    int rounds;
    bool operator==(const Score &) const = default;
};
Exercise exercise(std::uint32_t seed);
std::array<View, 6> order(int run);
Score score(std::span<const Round>, View);
std::optional<View> suggest(std::span<const Round>);
}
