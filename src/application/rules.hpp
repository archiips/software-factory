#pragma once
#include "policy.hpp"
#include "scout.hpp"
#include <QJsonObject>
#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <map>
namespace office {
struct Project;
class Rules final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    struct Edit {
        int base = 0;
        policy::Draft overrides;
        QJsonObject bindings;
        bool operator==(const Edit &) const = default;
    };
    QString path;
    QString practice;
    QString current;
    QString trouble;
    bool conflict = false;
    std::map<QString, Edit> edits;
    std::map<QString, Edit> guesses;
    std::vector<Candidate> candidates;
    QVariantMap view;
    Edit saved(const QString &project) const;
    const QString &home(const QString &project) const;
    std::vector<Project> projects() const;
    void open();
    void publish();
    void attempt(const std::function<void()> &);
    static policy::Checks available(const QJsonObject &bindings);

  public:
    explicit Rules(QString database, QString jobs = {});
    QVariantMap state() const {
        return view;
    }
    Q_INVOKABLE void select(QString project);
    Q_INVOKABLE void add(QUrl folder);
    void forget(const QString &project);
    Q_INVOKABLE void set(int rule, int mode);
    Q_INVOKABLE void check(int rule, int check);
    Q_INVOKABLE void inherit(int rule);
    Q_INVOKABLE void inheritAll();
    Q_INVOKABLE void bind(int candidate);
    Q_INVOKABLE void steps(QVariantList steps);
    Q_INVOKABLE void discard();
    Q_INVOKABLE void restore(int revision);
    Q_INVOKABLE void save(QString reason);
    Q_INVOKABLE void catchUp();
    Q_INVOKABLE void keepReadOnly();
  signals:
    void changed();
    void activated();
};
}
