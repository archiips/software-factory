#pragma once
#include "policy.hpp"
#include "session.hpp"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>

namespace office {
class Store final {
    QSqlDatabase db;
    QSqlQuery sql(const QString &, QVariantList args = {}) const;
    void transaction(const std::function<void()> &);

  public:
    explicit Store(const QString &path);
    ~Store();
    Q_DISABLE_COPY_MOVE(Store)
    Rows rows() const;
    Rows replace(const std::vector<Event> &trace);
    int revision(const QString &) const;
    policy::Profile snapshot(const QString &, int) const;
    bool activate(const QString &, int, const policy::Draft &);
};
}
