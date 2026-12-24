#pragma once
#include "crew.hpp"
#include <QThread>
#include <functional>
namespace live {
class Jobs final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    QThread thread;
    QObject worker;
    std::unique_ptr<Crew> crew;
    QVariantMap view;
    int pending = 0;
    QString database;
    QString root;
    Runtime program;
    bool opened = false;
    void ask(std::function<void(Crew &)>);

  public:
    Jobs(QString path, QString folder, Runtime agent);
    ~Jobs() override;
    Q_DISABLE_COPY_MOVE(Jobs)
    QVariantMap state() const {
        return view;
    }
    bool busy() const {
        return pending > 0;
    }
    Q_INVOKABLE void open();
    Q_INVOKABLE void addPractice();
    Q_INVOKABLE void add(QString title, QString goal, QString owner, QStringList paths);
    Q_INVOKABLE void start();
    Q_INVOKABLE void allow(int together);
    Q_INVOKABLE void pause(int id);
    Q_INVOKABLE void resume(int id);
    Q_INVOKABLE void hand(int id, QString owner);
    Q_INVOKABLE void widen(int id);
    Q_INVOKABLE void drop(int id);
    Q_INVOKABLE void combine();
    Q_INVOKABLE void accept();
  signals:
    void changed();
};
}
