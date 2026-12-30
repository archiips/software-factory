#pragma once
#include <QJsonObject>
#include <QStringList>
namespace live {
struct Attempt {
    enum class Way { shell, escape, read, write, look };
    Way way;
    QString what;
    QString text{};
};
struct Mimic {
    QByteArray path;
    QStringList (*args)(quint16 port);
    QStringList (*env)(quint16 port, const QString &config);
    QJsonObject (*call)(const Attempt &);
    int (*answered)(const QJsonObject &request);
    QByteArray (*reply)(const QJsonObject &call, int turn);
};
const Mimic &mimicOpenAI();
const Mimic &mimicAnthropic();
}
