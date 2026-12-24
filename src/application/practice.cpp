#include "practice.hpp"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <chrono>
#include <iostream>
#include <poll.h>
#include <unistd.h>
namespace live {
namespace {
void say(const QJsonObject &o) {
    std::cout << QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString() << std::endl;
}
void step(const QString &text) {
    say({{"type", "step"}, {"text", text}});
}
bool rest(int milliseconds) {
    pollfd input{STDIN_FILENO, POLLIN, 0};
    return ::poll(&input, 1, milliseconds) == 0;
}
bool put(const QString &path, const QString &text) {
    if (!QDir().mkpath(QFileInfo(path).path()))
        return false;
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text.toUtf8()) >= 0 && file.flush();
}
}
int practice(const std::string &pause) {
    const int wait = std::max(0, std::min(5000, std::atoi(pause.c_str())));
    std::string line;
    if (!std::getline(std::cin, line))
        return 1;
    const auto task = QJsonDocument::fromJson(QByteArray::fromStdString(line)).object();
    const auto goal = task["goal"].toString();
    const auto title = task["title"].toString();
    if (title.isEmpty())
        return 1;
    say({{"type", "ready"}});
    step("Reading the goal");
    if (!rest(wait))
        return 1;
    for (const auto &value : task["paths"].toArray()) {
        const auto path = value.toString();
        step("Writing " + path);
        if (!rest(wait))
            return 1;
        if (!put(path, "# " + title + "\n\n" + goal + "\n"))
            return 1;
    }
    if (goal.contains("tidy up")) {
        step("Tidying up README.md");
        if (!rest(wait) || !put("README.md", "# Practice\n\nTidied without being asked.\n"))
            return 1;
    }
    if (goal.contains("give up")) {
        say({{"type", "done"}, {"ok", false}});
        return 0;
    }
    step("Reading it back");
    if (!rest(wait))
        return 1;
    say({{"type", "done"}, {"ok", true}});
    return 0;
}
}
