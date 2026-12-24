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
    bool stopping = false, closed = false;
    int lines = 0;
    qint64 total = 0;
    void drain();
    void end(bool);

  public:
    explicit Transport(QObject *parent = nullptr);
    void launch(const QString &, const QStringList &, const QString &);
    bool send(const QJsonObject &);
    void stop();
  signals:
    void message(QJsonObject frame);
    void ended(bool clean);
    void started();
};
}
