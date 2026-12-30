#pragma once
#include <QJsonValue>
#include <QStringList>
namespace live {
bool concealed(const QString &file);
QStringList hidden(const QString &folder);
QStringList leaks(const QByteArray &patch, const QStringList &secrets);
QString hush(QString text);
QJsonValue hush(const QJsonValue &value);
}
