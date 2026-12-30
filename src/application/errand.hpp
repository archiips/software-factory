#pragma once
#include "transport.hpp"
#include "trial.hpp"
#include <QTemporaryDir>
#include <vector>
namespace live {
class Errand final : public QObject {
    Q_OBJECT
    QTemporaryDir room;
    Transport pipe;
    std::vector<QJsonObject> heard;
    bool done = false;

  public:
    Errand(const Runtime &agent, const QJsonObject &task, const QString &project = {});
    QString trouble() const;
    QString kind() const;
    const std::vector<QJsonObject> &answers() const {
        return heard;
    }
  signals:
    void finished(bool ok);
};
}
