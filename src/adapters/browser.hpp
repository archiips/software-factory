#pragma once
#include "guide.hpp"
#include <QJsonObject>
#include <QTemporaryDir>
#include <functional>
#include <map>
#include <memory>
#include <set>
namespace live {
using Then = std::function<void(const QJsonObject &)>;
class Chrome final : public QObject {
    Q_OBJECT
    QTemporaryDir profile{roomName("web")};
    std::unique_ptr<QProcess> process = std::make_unique<QProcess>();
    QByteArray heard;
    std::map<int, Then> waiting;
    int last = 0;
    bool dead = false;
    bool spoke = false;
    bool frozen = false;
    void hear(const QJsonObject &message);
    void gone();

  public:
    Chrome();
    ~Chrome() override;
    Q_DISABLE_COPY_MOVE(Chrome)
    bool awake() const {
        return spoke;
    }
    bool alive() const {
        return !dead && !frozen;
    }
    void giveUp() {
        frozen = true;
    }
    qint64 pid() const {
        return process->processId();
    }
    int send(QJsonObject message, Then then);
    void forget(const std::set<int> &asked);
  signals:
    void told(const QJsonObject &message);
    void died();
};
class Browser final : public QObject {
    Q_OBJECT
    std::shared_ptr<Chrome> chrome;
    std::set<int> asked;
    QTimer timeout;
    QString host;
    QString page;
    QString session;
    QString context;
    QString origin;
    QStringList errors;
    int turn = 0;
    int tries;
    int beat;
    bool hurried = false;
    bool small = false;
    bool loading = false;
    bool opening = false;
    bool replaced = false;
    void attach();
    void overdue();
    void send(const QString &method, const QJsonObject &params, Then then);
    void hear(const QJsonObject &message);
    void ask(const QString &script, const QJsonArray &args, const Then &then);
    void call(const Act &, int mine);
    void settle(int mine);
    void rest(int left, int mine);
    void shrink();
    void measure(int left, int mine);
    void look(const Act &, int left, int mine);
    void press(const QString &key, const Then &then);
    void tap(double x, double y, const Then &then);
    void done(bool ok, const QString &note = {});

  public:
    static QString find();
    explicit Browser(int patience = 5000, std::shared_ptr<Chrome> with = {});
    ~Browser() override;
    Q_DISABLE_COPY_MOVE(Browser)
    void start(int port);
    void fresh();
    void act(const Act &);
    void snap();
    void read();
    void hurry();
    void offer();
    bool waking() const {
        return opening;
    }
    QStringList complaints() const {
        return errors;
    }
  signals:
    void opened();
    void acted(bool ok, const QString &note);
    void pictured(const QByteArray &png);
    void told(const QJsonObject &screen);
    void offered(const QJsonObject &choices);
    void died();
};
}
