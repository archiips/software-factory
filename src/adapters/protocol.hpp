#pragma once
#include <QJsonObject>
#include <QList>
namespace live {
enum class Provider { Codex, Claude };
enum class Event { ignore, ready, progress, question, ack, success, failure, interrupted, invalid };
struct Step {
    Event event;
    QList<QJsonObject> outbound{};
    QString text{};
};
inline const QString marker = "/usr/bin/touch phase-two-ok";
class Protocol {
    Provider provider;
    QString cwd, brief, thread, turn, answer;
    QJsonValue request = QJsonValue::Undefined;
    int stage = 0;
    bool allowMarker, answered = false;
    Step codex(const QJsonObject &);
    Step claude(const QJsonObject &);

  public:
    Protocol(Provider p, QString dir, QString prompt, bool allow = false)
        : provider(p), cwd(dir), brief(prompt), allowMarker(allow) {}
    QJsonObject initialize() const;
    Step consume(const QJsonObject &);
    QJsonObject decide(bool grant);
};
}
