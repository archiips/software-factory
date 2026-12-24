#include "exercise.hpp"
#include <algorithm>
namespace office {
namespace {
class Dice {
    std::uint32_t state;

  public:
    explicit Dice(std::uint32_t seed) : state(seed * 2654435769u + 1) {}
    std::size_t below(std::size_t limit) {
        state += 0x9e3779b9u;
        auto mixed = state;
        mixed = (mixed ^ (mixed >> 16)) * 0x85ebca6bu;
        mixed = (mixed ^ (mixed >> 13)) * 0xc2b2ae35u;
        return (mixed ^ (mixed >> 16)) % limit;
    }
    void shuffle(auto &items) {
        for (auto i = items.size(); i > 1; --i)
            std::swap(items[i - 1], items[below(i)]);
    }
};
}
Exercise exercise(std::uint32_t seed) {
    using enum Kind;
    Dice dice(seed);
    std::array<std::string, 6> projects{"Storefront", "Design system", "Payments",
                                        "Mobile app", "Search",        "Help center"};
    std::array<std::string, 12> jobs{"Review signup flow", "Build navigation",    "Check typography",
                                     "Run checkout tests", "Export icons",        "Index project files",
                                     "Fix login redirect", "Update empty states", "Tidy release notes",
                                     "Speed up startup",   "Add keyboard hints",  "Trim image sizes"};
    std::array<int, 9> numbers{1, 2, 3, 4, 5, 6, 7, 8, 9};
    std::array<std::string, 2> providers{"Orbit", "Relay"};
    dice.shuffle(projects);
    dice.shuffle(jobs);
    dice.shuffle(numbers);
    dice.shuffle(providers);

    struct Part {
        std::size_t project;
        std::vector<Kind> after;
    };
    const std::array<Part, 10> cast{{{0, {ask}},
                                     {1, {ask}},
                                     {0, {ask, stop}},
                                     {1, {fail}},
                                     {2, {disconnect}},
                                     {2, {finish}},
                                     {1, {}},
                                     {0, {}},
                                     {2, {}},
                                     {1, {}}}};
    Exercise made;
    std::array<Key, 10> keys;
    for (std::size_t i = 0; i < cast.size(); ++i)
        keys[i] = {providers[i % 2], numbers[i / 2]};
    std::array<std::size_t, 9> entrance{0, 1, 2, 3, 4, 5, 6, 7, 9};
    dice.shuffle(entrance);
    std::vector<std::size_t> arrivals{8};
    arrivals.insert(arrivals.end(), entrance.begin(), entrance.end());
    for (auto i : arrivals) {
        made.trace.push_back({keys[i], 1, start});
        made.team.push_back({keys[i], projects[cast[i].project], jobs[i]});
    }
    std::vector<std::size_t> turns;
    for (std::size_t i = 0; i < cast.size(); ++i)
        turns.insert(turns.end(), cast[i].after.size(), i);
    dice.shuffle(turns);
    std::array<int, 10> taken{};
    for (auto i : turns) {
        const auto step = taken[i]++;
        made.trace.push_back({keys[i], step + 2, cast[i].after[static_cast<std::size_t>(step)]});
    }
    made.answer = keys[0];
    made.project = projects[0];
    made.choices = {keys[0], keys[1], keys[2], keys[3]};
    dice.shuffle(made.choices);
    return made;
}
std::array<View, 6> order(int run) {
    std::array<View, 6> views{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto view = static_cast<View>((static_cast<std::size_t>(run % 3) + i) % 3);
        views[i] = view;
        views[5 - i] = view;
    }
    return views;
}
Score score(std::span<const Round> rounds, View view) {
    Score sum{};
    for (const auto &r : rounds) {
        if (r.view != view)
            continue;
        ++sum.rounds;
        sum.milliseconds += r.milliseconds;
        sum.wrong += r.wrong;
        sum.understood += r.named && r.scoped;
    }
    if (sum.rounds)
        sum.milliseconds /= sum.rounds;
    return sum;
}
std::optional<View> suggest(std::span<const Round> rounds) {
    std::optional<View> best;
    for (auto view : {View::list, View::office, View::timeline}) {
        const auto s = score(rounds, view);
        if (!s.rounds || s.wrong || s.understood != s.rounds)
            continue;
        if (!best || s.milliseconds < score(rounds, *best).milliseconds)
            best = view;
    }
    return best;
}
}
