#pragma once
#include "roster.hpp"
#include <QThread>
namespace office {
class Loader final : public QThread {
    QString path;
    bool reset;
    void run() override;

  public:
    Rows result;
    QString info;
    bool ok = false;
    Loader(QString database, bool replay) : path(std::move(database)), reset(replay) {}
};
class Controller final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString notice READ notice NOTIFY changed)
    Q_PROPERTY(QAbstractItemModel *sessions READ sessions CONSTANT)
    Roster roster;
    QString path;
    std::unique_ptr<Loader> loader;
    QString message;
    void refresh(bool reset);

  public:
    explicit Controller(QString database);
    ~Controller() override;
    QAbstractItemModel *sessions() {
        return &roster;
    }
    bool busy() const {
        return bool(loader);
    }
    QString notice() const {
        return message;
    }
    Q_INVOKABLE void replaySample() {
        refresh(true);
    }
  signals:
    void changed();
};
}
