#pragma once
#include "browser.hpp"
#include "pantry.hpp"
#include "policy.hpp"
#include <set>
namespace live {
struct Tried {
    QString feature;
    QString title;
    policy::Result result = policy::Result::missing;
    int done = 0;
    int steps = 0;
    QString step{};
    QString note{};
    QStringList complaints{};
    QByteArray picture{};
    QByteArray earlier{};
    QJsonObject screen{};
    QString change{};
};
QStringList shownBy(const Tried &one);
struct Journey {
    Outing order;
    Guide guide;
    std::optional<Supplies> packages{};
    QString keep{};
    int warmup = 60000;
    int patience = 5000;
    bool apart = false;
    std::shared_ptr<Chrome> chrome{};
};
class Walk final : public QObject {
    Q_OBJECT
    enum class Stage { idle, shopping, starting, trying, over } stage = Stage::idle;
    Journey journey;
    Limits limits;
    std::unique_ptr<Cell> cell;
    std::unique_ptr<Browser> browser;
    QTimer clock;
    std::vector<Tried> all;
    policy::Result verdict = policy::Result::missing;
    QString why;
    QString waited;
    QStringList said;
    bool fault = false;
    size_t page = 0;
    int home = 0;
    std::vector<size_t> again;
    std::set<size_t> doubted;
    bool alone = false;
    bool looking = false;
    QJsonObject first;
    QString mark;
    void boot(int port);
    void wrap();
    void retry();
    void spread();
    void host(const Outing &);
    void serve();
    void left();
    void knock();
    void answered(bool ok, const QString &note);
    void next();
    void drill();
    void drilled();
    void step();
    void end(policy::Result, const QString &note);

  public:
    explicit Walk(Journey where, Limits most = {});
    ~Walk() override;
    Q_DISABLE_COPY_MOVE(Walk)
    void start();
    policy::Result result() const {
        return verdict;
    }
    const QString &note() const {
        return why;
    }
    bool theirs() const {
        return fault;
    }
    const QStringList &printed() const {
        return said;
    }
    const QJsonObject &opening() const {
        return first;
    }
    const std::vector<Tried> &tried() const {
        return all;
    }
  signals:
    void finished();
};
}
