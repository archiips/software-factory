#pragma once
#include "protocol.hpp"
#include "store.hpp"
#include "transport.hpp"
#include <QTemporaryDir>
#include <functional>
namespace live {
struct Runtime {
    QString binary;
    QStringList args{};
    bool guidance = true;
    int patience = 120000;
};
using Locate = std::function<Runtime(Provider)>;
QString testedClaude(const QString &versions);
Runtime installed(Provider);
class Trial final : public QObject {
    Q_OBJECT
    QString dbPath, run, folder, token, expected;
    bool passed = false;
    std::optional<bool> checked;
    policy::Profile profile{};
    QTemporaryDir project;
    Runtime runtime;
    Locate locate;
    std::unique_ptr<office::Store> store;
    std::unique_ptr<Protocol> protocol;
    Transport transport;
    Provider provider = Provider::Codex;
    bool acknowledging = false, markerTest = false, received = false, grant = false, ack = false,
         stopped = false, complete = false;
    Event terminal = Event::ignore;
    QString answer;
    void acceptFrame(const QJsonObject &);
    void finish(bool clean);
    void launch();
    void publish(QString result);

  public:
    explicit Trial(QString path, Locate find = installed);
    void acknowledge();
    void start(Provider selected, bool markerCheck);
    void decide(QString key, bool allow);
    void cancel();
    bool checkPassed() const {
        return passed;
    }
    QString runKey() const {
        return run;
    }
    QString matchedText() const {
        return expected;
    }
  signals:
    void progress(QString message);
    void unguided();
    void question(QString key, QString command, QString folder);
    void finished(QString result);
};
}
