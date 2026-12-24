#pragma once
#include <QString>
#include <QStringList>
#include <optional>
namespace live {
struct Space {
    QString id;
    QString source;
    QString tree;
    QString data;
    QString branch;
    QString base;
    int port = 0;
    bool operator==(const Space &) const = default;
};
enum class Refusal { none, badName, notRepository, unsaved, taken, notOurs, leftovers, failed };
class Workspaces {
    QString root;
    int ports() const;

  public:
    explicit Workspaces(const QString &folder);
    Refusal prepare(const QString &source, const QString &id, Space &made) const;
    std::optional<Space> find(const QString &id) const;
    std::optional<QStringList> changed(const Space &) const;
    QString fingerprint(const Space &) const;
    Refusal release(const Space &) const;
};
}
