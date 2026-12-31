#pragma once
#include "cell.hpp"
namespace live {
struct Act {
    enum Kind { open, click, type, choose, press, see, unsee, phone, fits, run, call } kind = open;
    QString what;
    QString where{};
    QString line{};
    QString body{};
    bool operator==(const Act &) const = default;
};
std::optional<Act> readAct(const QString &line);
const char *vocabulary(bool tool);
std::optional<QStringList> spelled(const QString &text);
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
    bool tool = false;
    std::optional<Command> start{};
    QString ready = "/";
    int port = 0;
    std::vector<Feature> features{};
    QString trouble{};
};
bool describes(const QString &file);
QString flaw(const std::vector<Act> &acts, bool tool = false);
Feature readFeature(const QString &file, const QString &text, bool tool = false);
QStringList readCareful(const QString &folder, const QString &commit);
Guide readGuide(const QString &folder, const QString &commit);
}
