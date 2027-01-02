#pragma once
#include <QString>
#include <QStringList>
namespace live {
struct Taken {
    QString kind;
    QString name;
    QString note;
    QString problem;
    QStringList files;
};
QStringList pasted(const QString &folder);
Taken take(const QString &file, const QString &folder);
}
