#pragma once
#include "walk.hpp"
#include <QElapsedTimer>
#include <QRandomGenerator>
namespace live {
struct Broke {
    std::vector<Act> steps;
    QString note;
};
class Rush final : public QObject {
    Q_OBJECT
    enum class Stage { starting, roaming, proving, over } stage = Stage::starting;
    Journey journey;
    Limits limits;
    QRandomGenerator dice;
    int budget;
    std::vector<Act> wanted;
    bool replaying;
    std::unique_ptr<Cell> cell;
    std::unique_ptr<Browser> browser;
    QTimer clock;
    QElapsedTimer spent;
    QElapsedTimer proof;
    std::set<QString> usual;
    std::set<QString> doubtful;
    std::vector<Act> path;
    std::vector<Act> trial;
    std::vector<size_t> sizes;
    std::optional<Broke> best;
    QString seen;
    QString suspect;
    size_t step = 0;
    size_t dropped = 0;
    int home = 0;
    int count = 0;
    int round = 0;
    bool knocking = false;
    bool first = true;
    bool ready = false;
    bool pale = false;
    bool worked = false;
    void boot();
    void knock();
    void check();
    void left();
    void answered(bool ok);
    void offered(const QJsonObject &choices);
    void move(const QJsonArray &choices);
    void prove();
    void shrug();
    void grow();
    void attempt(std::vector<Act> steps);
    void judge(bool broke);
    void trim();
    void end();
    QString trouble() const;

  public:
    Rush(Journey where, quint32 seed, int budget, std::vector<Act> replay = {}, Limits most = {});
    ~Rush() override;
    Q_DISABLE_COPY_MOVE(Rush)
    void start();
    bool ran() const {
        return worked;
    }
    int presses() const {
        return count;
    }
    const std::optional<Broke> &broke() const {
        return best;
    }
  signals:
    void finished();
};
}
