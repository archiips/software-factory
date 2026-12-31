#pragma once
#include <QString>
#include <QStringList>
#include <vector>
namespace live {
struct Change {
    QString file;
    QStringList added;
    QStringList removed;
    bool gone = false;
    bool fresh = false;
};
enum class Care { access, money, secrets, data, packages, build, guide, tests, outside, yours, size };
struct Reason {
    Care care = Care::access;
    QStringList files;
    bool operator==(const Reason &) const = default;
};
std::vector<Change> readChanges(const QString &patch);
std::vector<Reason> risks(const std::vector<Change> &changes, const QStringList &planned,
                          const QStringList &watched = {});
QString warning(const std::vector<Reason> &reasons);
}
