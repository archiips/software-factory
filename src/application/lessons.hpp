#pragma once
#include "chief.hpp"
#include "store.hpp"
#include <QJsonObject>
#include <optional>
namespace live {
struct Repeat {
    int lesson = 0;
    QString title;
    QList<int> from;
    bool operator==(const Repeat &) const = default;
};
QString sign(int lesson);
QString spoken(const QStringList &subjects);
bool bears(const QString &printed, int lesson);
QJsonObject repeatsTask(const std::vector<office::Correction> &loose,
                        const std::vector<office::Lesson> &lessons);
std::vector<Repeat> readRepeats(const std::vector<QJsonObject> &heard,
                                const std::vector<office::Correction> &loose,
                                const std::vector<office::Lesson> &lessons);
Draft exercise(const office::Lesson &, const QStringList &said, const QString &owner,
               const QStringList &paths);
}
