#pragma once
#include "hand.hpp"
namespace live {
struct Trialled {
    bool worked = false;
    QStringList holes;
    int tried = 0;
};
Trialled tryFence(const Hand &, const QString &binary);
QString fenceKey(const QString &binary);
}
