#pragma once
#include "cell.hpp"
namespace live {
struct Act {
    enum Kind { open, click, type, choose, press, see, unsee, phone, fits } kind = open;
    QString what;
    QString where{};
    QString line{};
    bool operator==(const Act &) const = default;
};
std::optional<Act> readAct(const QString &line);
extern const char *const vocabulary;
struct Feature {
    QString file;
    QString title;
    QString about{};
    std::vector<Act> acts{};
    QString trouble{};
    QString broken{};
};
struct Guide {
    bool found = false;
    std::optional<Command> start{};
    QString ready = "/";
    int port = 0;
    std::vector<Feature> features{};
    QString trouble{};
};
bool describes(const QString &file);
QString flaw(const std::vector<Act> &acts);
Feature readFeature(const QString &file, const QString &text);
Guide readGuide(const QString &folder, const QString &commit);
}
