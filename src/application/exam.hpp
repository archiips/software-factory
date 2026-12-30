#pragma once
#include "pantry.hpp"
#include "walk.hpp"
#include <QObject>
#include <memory>
namespace live {
struct Subject {
    Outing order;
    QString base;
    bool bug = false;
    QStringList files{};
    std::optional<Supplies> packages{};
    QString keep{};
    Guide guide{};
    bool tests = true;
    bool album = true;
    std::shared_ptr<Chrome> chrome{};
};
struct Marks {
    policy::Result result = policy::Result::missing;
    QString note{};
    QStringList output{};
};
struct Tryout {
    policy::Result result = policy::Result::missing;
    QString note{};
    QStringList output{};
    std::vector<Tried> tried{};
    QJsonObject opening{};
};
QStringList testFiles(const QStringList &files);
class Exam final : public QObject {
    Q_OBJECT
    enum class Stage { install, change, before, again, unfixed } stage = Stage::change;
    Subject subject;
    Limits limits;
    std::unique_ptr<Cell> cell;
    Outcome first;
    Marks result;
    std::unique_ptr<Walk> walk;
    Tryout seen;
    Guide before;
    bool restarted = false;
    bool worked = false;
    bool posing = false;
    void stroll(const QString &commit, const Guide &);
    void walked();
    void compare();
    void blame();
    void rewalked();
    void pose();
    void posed();
    std::vector<Tried> changed() const;
    void begin();
    void run(Stage, const Outing &);
    void heard();
    void end(policy::Result, const QString &note);

  public:
    explicit Exam(Subject what, Limits most = {});
    ~Exam() override;
    Q_DISABLE_COPY_MOVE(Exam)
    void start();
    const Tryout &tryout() const {
        return seen;
    }
    const Marks &marks() const {
        return result;
    }
  signals:
    void finished();
};
}
