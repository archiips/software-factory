#pragma once
#include "pantry.hpp"
#include "rush.hpp"
#include <QObject>
#include <memory>
namespace live {
struct Past {
    QString commit;
    QStringList overlay;
};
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
    int rush = 0;
    std::vector<Act> replay{};
    std::shared_ptr<Chrome> chrome{};
    int lesson = 0;
    std::vector<Past> pasts{};
};
struct Marks {
    policy::Result result = policy::Result::missing;
    QString note{};
    QStringList output{};
    bool old = false;
};
struct Tryout {
    policy::Result result = policy::Result::missing;
    QString note{};
    QStringList output{};
    std::vector<Tried> tried{};
    QJsonObject opening{};
    std::vector<Act> broke{};
};
QStringList testFiles(const QStringList &files);
class Exam final : public QObject {
    Q_OBJECT
    enum class Stage { install, change, before, again, unfixed, past } stage = Stage::change;
    Subject subject;
    Limits limits;
    std::unique_ptr<Cell> cell;
    Outcome first;
    Marks result;
    std::unique_ptr<Walk> walk;
    std::unique_ptr<Rush> rush;
    Tryout seen;
    Guide before;
    Broke rushed;
    bool repeating = false;
    bool restarted = false;
    bool worked = false;
    bool posing = false;
    void stroll(const QString &commit, const Guide &);
    void walked();
    void compare();
    void blame();
    void rewalked();
    void poke();
    void hurry(const QString &commit, std::vector<Act> replay);
    void poked();
    void repoked(const Broke &broke);
    void pose();
    void posed();
    std::vector<Tried> changed() const;
    void begin();
    size_t back = 0;
    size_t caught = 0;
    void relive();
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
