#pragma once
#include "store.hpp"
#include "transport.hpp"
#include "trial.hpp"
#include "workspace.hpp"
#include <QVariantMap>
#include <map>
#include <memory>
namespace live {
class Crew final : public QObject {
    Q_OBJECT
    struct Run {
        std::unique_ptr<Transport> pipe;
        QStringList steps;
        bool finished = false;
        bool failed = false;
        bool stopping = false;
    };
    office::Store store;
    Workspaces spaces;
    QString folder;
    Runtime agent;
    std::vector<office::Work> works;
    std::map<int, Run> runs;
    std::map<int, QStringList> logs;
    std::map<int, QStringList> strays;
    QVariantMap merged;
    QStringList clash;
    QString trouble;
    bool flowing = false;
    int limit = 2;
    office::Work *find(int id);
    std::vector<office::Job> board(int resumed = 0) const;
    void pump();
    bool launch(int id);
    void ended(int id, bool clean);
    void judge(office::Work &);
    policy::Decision verdict(const office::Work &) const;
    bool ready(const office::Work &) const;
    void remember();
    void forget();
    void publish();

  public:
    Crew(const QString &database, const QString &root, Runtime program);
    ~Crew() override;
    Q_DISABLE_COPY_MOVE(Crew)
    QVariantMap state() const;
    void addPractice();
    void add(const QString &title, const QString &goal, const QString &owner, const QStringList &paths);
    void start();
    void allow(int together);
    void pause(int id);
    void resume(int id);
    void hand(int id, const QString &owner);
    void widen(int id);
    void drop(int id);
    void combine();
    void accept();
    void halt();
    static const QStringList &people();
  signals:
    void changed(QVariantMap state);
};
}
