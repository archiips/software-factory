#pragma once
#include "crew.hpp"
#include <QTemporaryDir>
#include <QThread>
#include <QUrl>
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
    QString rules;
    std::vector<Maker> makers;
    Post post;
    bool opened = false;
    QTemporaryDir tray;
    void ask(std::function<void(Crew &)>);

  public:
    Jobs(QString path, QString folder, Runtime agent, QString rulebook = {},
         std::vector<Maker> hands = {}, Post courier = {});
    ~Jobs() override;
    Q_DISABLE_COPY_MOVE(Jobs)
    QVariantMap state() const {
        return view;
    }
    bool busy() const {
        return pending > 0;
    }
    Q_INVOKABLE void open();
    Q_INVOKABLE void look();
    Q_INVOKABLE void choose(QString project);
    Q_INVOKABLE void hire(QStringList makers);
    Q_INVOKABLE void shift(int id, QString maker);
    Q_INVOKABLE void addPractice();
    Q_INVOKABLE void excuse(int id);
    Q_INVOKABLE void later();
    Q_INVOKABLE void introduce();
    Q_INVOKABLE void add(QVariantMap job);
    Q_INVOKABLE void start();
    Q_INVOKABLE void pause(int id);
    Q_INVOKABLE void resume(int id);
    Q_INVOKABLE void hand(int id, QString owner);
    Q_INVOKABLE void widen(int id);
    Q_INVOKABLE void drop(int id);
    Q_INVOKABLE void check(int id);
    Q_INVOKABLE void settle(int id, int rule, int part, bool met);
    Q_INVOKABLE void tick(int id, int step, bool worked);
    Q_INVOKABLE void explain(int id, const QString &words);
    Q_INVOKABLE void mind(int correction);
    Q_INVOKABLE void split(int correction);
    Q_INVOKABLE void unlearn(int lesson);
    Q_INVOKABLE void rename(int lesson, const QString &words);
    Q_INVOKABLE void train(int lesson);
    Q_INVOKABLE void redo(int id, const QString &words = {});
    Q_INVOKABLE void unfold(int id);
    Q_INVOKABLE void permit(QStringList commands);
    Q_INVOKABLE void forbid();
    Q_INVOKABLE void combine();
    Q_INVOKABLE void accept();
    Q_INVOKABLE void offer();
    Q_INVOKABLE void merge(const QString &link);
    Q_INVOKABLE void undo(int id);
    Q_INVOKABLE void renew(const QString &link);
    Q_INVOKABLE void trust(bool on);
    Q_INVOKABLE void extend(int chosen);
    Q_INVOKABLE void hold(bool on);
    Q_INVOKABLE void greet();
    Q_INVOKABLE void send();
    Q_INVOKABLE void propose(QString goal, QStringList limits);
    Q_INVOKABLE void sketch(QString goal, QStringList limits);
    Q_INVOKABLE void attach(QList<QUrl> files, bool brand = false);
    Q_INVOKABLE bool paste();
    Q_INVOKABLE void spot();
    Q_INVOKABLE void detach(QString id);
    Q_INVOKABLE void describe(QString words);
    Q_INVOKABLE void correct(QString meant);
    Q_INVOKABLE void decide(QString question, QString answer);
    Q_INVOKABLE void recast();
    Q_INVOKABLE void redecide(int id, QString answer);
    Q_INVOKABLE void amend(QVariantList jobs, QStringList limits);
    Q_INVOKABLE void approve(QVariantList jobs, QStringList limits, bool go = false);
    Q_INVOKABLE void dismiss();
    Q_INVOKABLE void report();
    Q_INVOKABLE void browse();
    Q_INVOKABLE void leave(QString project);
    Q_INVOKABLE void tell(QString project, QString folder = {});
    Q_INVOKABLE void clear();
    Q_INVOKABLE void discard(QString copy, QString seal);
  signals:
    void left(const QString &project);
    void told(const QUrl &file);
    void changed();
};
}
