#pragma once
#include "errand.hpp"
#include "walk.hpp"
#include <QJsonArray>
#include <memory>
namespace live {
struct Try {
    QString about;
    Feature page;
};
struct Probed {
    Tried seen;
    QString about;
    QStringList steps;
    policy::Result result = policy::Result::missing;
    QString note{};
};
std::vector<Try> readTries(const QJsonObject &answer, const QStringList &promises, int round,
                           bool tool = false);
struct Mission {
    Journey journey;
    QString base;
    QString title;
    QString goal;
    QStringList promises{};
    QStringList files{};
    QJsonObject opening{};
    std::vector<Tried> screens{};
    std::vector<Try> known{};
    QJsonArray jobs{};
};
class Tester final : public QObject {
    Q_OBJECT
    enum class Stage { idle, asking, trying, comparing, over } stage = Stage::idle;
    Mission mission;
    Runtime agent;
    Limits limits;
    std::unique_ptr<Errand> errand;
    std::unique_ptr<Walk> walk;
    std::vector<Try> round;
    std::vector<Probed> all;
    std::vector<QJsonObject> bills;
    int rounds = 0;
    policy::Result verdict = policy::Result::missing;
    QString why;
    QString failure;
    void ask();
    void answered(bool ok);
    void judge(const QJsonObject &answer);
    void go();
    void walked();
    void settle();
    void compared();
    void stroll(Journey, void (Tester::*then)());
    void end(policy::Result, const QString &note);
    QJsonObject task() const;

  public:
    Tester(Mission what, Runtime with, Limits most = {});
    ~Tester() override;
    Q_DISABLE_COPY_MOVE(Tester)
    void start();
    policy::Result result() const {
        return verdict;
    }
    const QString &note() const {
        return why;
    }
    const QString &trouble() const {
        return failure;
    }
    const QString &kind() const {
        return stuck;
    }
    const std::vector<Probed> &probed() const {
        return all;
    }
    QJsonObject usage() const;
  signals:
    void finished();

  private:
    QString stuck;
};
}
