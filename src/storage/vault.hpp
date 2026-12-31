#pragma once
#include <QStringList>

namespace office {
enum class Shelf { ready, newer, broken, uncopied, unfinished };
struct Opening {
    Shelf shelf = Shelf::ready;
    QString copy;
};
Opening prepare(const QString &folder, const QStringList &names);
}
