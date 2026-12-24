#pragma once
#include <QJsonObject>
#include <QStringList>
#include <optional>
namespace live {
struct Order {
    QStringList args;
    QByteArray prompt;
    QJsonObject shape;
};
std::optional<Order> codexOrder(const QJsonObject &task);
QList<QJsonObject> codexModels(const QByteArray &catalog);
QString codexTrouble(const QString &message);
int codex(const QString &binary);
}
