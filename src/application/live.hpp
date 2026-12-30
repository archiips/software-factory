#pragma once
#include <QThread>
#include <QVariantMap>
#include <memory>
namespace live {
class Job final : public QThread {
    Q_OBJECT
    QString path;
    int mode;
    QString evidenceKey;
    void run() override;

  public:
    QVariantMap result;
    Job(QString db, int task, QString evidence = {})
        : path(std::move(db)), mode(task), evidenceKey(std::move(evidence)) {}
  signals:
    void update(QVariantMap fields);
    void choice(QString key, bool allow);
    void stop();
    void acknowledge();
};
class Panel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QStringList hands READ hands CONSTANT)
    QString path;
    QVariantMap view;
    std::unique_ptr<Job> job;
    bool stopping = false;
    void launch(int mode, QString key = {});

  public:
    explicit Panel(QString db);
    ~Panel() override;
    QVariantMap state() const {
        return view;
    }
    bool busy() const {
        return job != nullptr;
    }
    static QStringList hands() {
        return {"Codex", "Claude Code"};
    }
    Q_INVOKABLE void start(int mode);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void decide(QString key, bool grant);
    Q_INVOKABLE void acknowledge();
    Q_INVOKABLE void confirm(QString key);
  signals:
    void changed();
};
}
