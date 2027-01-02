#pragma once
#include <QJsonObject>
#include <QStringList>
#include <optional>
namespace live {
enum class Role { build, review, plan, update, test, group };
struct Brief {
    Role role = Role::build;
    QByteArray prompt;
    QJsonObject shape;
    QString model;
    QString effort;
    QStringList paths;
    QStringList pictures{};
    QString extras{};
};
std::optional<Brief> brief(const QJsonObject &task);
QStringList secrets(const QStringList &paths);
}
