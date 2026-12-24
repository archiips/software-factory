#pragma once
#include "exercise.hpp"
#include "journal.hpp"
#include "roster.hpp"
#include <QElapsedTimer>
#include <QVariantMap>
#include <functional>
namespace office {
class Arena final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    Q_PROPERTY(QAbstractItemModel *sessions READ sessions CONSTANT)
    Q_PROPERTY(QAbstractItemModel *events READ events CONSTANT)
    Q_PROPERTY(QString home READ home NOTIFY homeChanged)
    Roster roster;
    Journal journal;
    QString path;
    std::function<qint64()> now;
    std::uint32_t seed;
    QString stage = "intro";
    QString preferred;
    QString favorite;
    QString trouble;
    int run = 0;
    int wrong = 0;
    qint64 begun = 0;
    std::vector<Round> rounds;
    Exercise current;
    std::optional<Round> open;
    void prepare();
    void close(QString agent, std::optional<bool> approvable);

  public:
    explicit Arena(QString database, std::uint32_t seed, std::function<qint64()> clock = {});
    QVariantMap state() const;
    QAbstractItemModel *sessions() {
        return &roster;
    }
    QAbstractItemModel *events() {
        return &journal;
    }
    QString home() const {
        return preferred;
    }
    Q_INVOKABLE void begin();
    Q_INVOKABLE void go();
    Q_INVOKABLE void choose(QString agent);
    Q_INVOKABLE void answer(QString agent, bool approvable);
    Q_INVOKABLE void unsure(QString agent);
    Q_INVOKABLE void review();
    Q_INVOKABLE void favor(QString view);
    Q_INVOKABLE void adopt(QString view);
    Q_INVOKABLE void leave();
  signals:
    void changed();
    void homeChanged();
};
}
