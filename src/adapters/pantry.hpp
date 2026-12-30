#pragma once
#include "cell.hpp"
namespace live {
struct Supplies {
    Command command;
    QString key;
    QString folder;
    Shopping list;
};
std::optional<Supplies> supplies(const QString &folder, const QString &commit, const QString &kind);
Outing shopping(Outing order, const Supplies &, const QString &keep);
class Pantry final {
    QString root;

  public:
    explicit Pantry(QString place) : root(std::move(place)) {}
    QString shelf(const Supplies &) const;
    bool holds(const Supplies &) const;
    void used(const Supplies &) const;
    void trim(int most = 6) const;
};
}
