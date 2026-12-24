#pragma once
#include "exercise.hpp"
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
    policy::Profile pin(const QString &run, const QString &provider);
    bool claim(const QString &run, const QString &key, bool grant);
    void unguided(const QString &run);
    void delivered(const QString &run);
    void pending(const QString &run, const QString &key);
    void report(const QString &run, const QString &status, std::optional<bool> match = {});
    void confirm(const QString &run);
    QString lastReport() const;
    Rows rows() const;
    std::vector<Event> trace() const;
    Rows replace(const std::vector<Event> &trace);
    QString setting(const QString &name) const;
    void setting(const QString &name, const QString &value);
    int comparisons() const;
    int compare(const std::vector<Round> &, const QString &favorite);
    std::vector<Round> rounds(int comparison) const;
    QString favorite(int comparison) const;
    int revision(const QString &) const;
    policy::Profile snapshot(const QString &, int) const;
    bool activate(const QString &, int, const policy::Draft &);
};
}
