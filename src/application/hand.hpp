#pragma once
#include "brief.hpp"
#include <QHash>
namespace live {
enum class Trouble { none, limit, signIn, offline, model, busy, unclear, other };
struct Room {
    QString work;
    QString spare;
    QString form;
};
struct Order {
    QStringList args;
    QStringList env{};
    QByteArray ending{};
};
struct Heard {
    QStringList steps;
    QJsonObject answer;
    Trouble trouble = Trouble::none;
    QString resets;
    bool finished = false;
    int read = -1;
    int wrote = -1;
    QString last;
    QHash<QString, QString> changing;
};
struct Mimic;
struct Hand {
    QString name;
    QString signIn;
    Order (*order)(const Brief &, const Room &);
    void (*listen)(const QJsonObject &frame, const Room &, Heard &);
    QList<QJsonObject> (*models)(const QString &binary);
    const Mimic *mimic;
    QStringList (*places)();
};
QString explain(const Hand &, Trouble, const QString &resets = {});
QStringList newestFirst(const QString &versions, const QString &inside, const QStringList &others);
int serve(const Hand &, const QString &binary);
}
