#pragma once
#include <QJsonObject>
#include <QProcess>
#include <QTimer>
namespace live {
class Transport final : public QObject {
    Q_OBJECT
    QProcess process;
    QByteArray buffer;
    QTimer timeout;
    bool stopping = false, closed = false, late = false;
    int lines = 0;
    qint64 total = 0;
    qint64 family = 0;
    void signalFamily(int signal);
    void drain();
    void end(bool);

  public:
    explicit Transport(QObject *parent = nullptr);
    ~Transport() override;
    Q_DISABLE_COPY_MOVE(Transport)
    void launch(const QString &, const QStringList &, const QString &, const QStringList &extra = {},
                int patience = 120000);
    bool send(const QJsonObject &);
    void stop();
    bool expired() const {
        return late;
    }
  signals:
    void message(QJsonObject frame);
    void ended(bool clean);
    void started();
};
}
