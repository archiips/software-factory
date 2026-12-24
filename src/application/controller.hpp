#pragma once
#include "journal.hpp"
#include "roster.hpp"
#include <QThread>
#include <QVariantMap>
namespace office {
class Loader final : public QThread {
    QString path;
    bool reset;
    void run() override;

  public:
    Rows result;
    std::vector<Moment> past;
    QVariantMap verdicts;
    QString info;
    bool ok = false;
    Loader(QString database, bool replay) : path(std::move(database)), reset(replay) {}
};
class Controller final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString notice READ notice NOTIFY changed)
    Q_PROPERTY(QVariantMap verdicts READ verdicts NOTIFY assessed)
    Q_PROPERTY(QVariantMap seats READ seats CONSTANT)
    Q_PROPERTY(QAbstractItemModel *sessions READ sessions CONSTANT)
    Q_PROPERTY(QAbstractItemModel *events READ events CONSTANT)
    Roster roster;
    Journal journal;
    QString path;
    std::unique_ptr<Loader> loader;
    QString message;
    QVariantMap outcomes;
    QVariantMap places;
    bool guided = false;
    void refresh(bool reset);

  public:
    explicit Controller(QString database);
    ~Controller() override;
    QAbstractItemModel *sessions() {
        return &roster;
    }
    QAbstractItemModel *events() {
        return &journal;
    }
    bool busy() const {
        return bool(loader);
    }
    QString notice() const {
        return message;
    }
    QVariantMap verdicts() const {
        return outcomes;
    }
    QVariantMap seats() const {
        return places;
    }
    bool toured() const {
        return guided;
    }
    void reassess();
    Q_INVOKABLE void finishTour();
    Q_INVOKABLE void keepSeats(const QVariantMap &seats);
    Q_INVOKABLE void replaySample() {
        refresh(true);
    }
  signals:
    void changed();
    void assessed();
};
}
