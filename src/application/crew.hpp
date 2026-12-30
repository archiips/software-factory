#pragma once
#include "chief.hpp"
#include "courier.hpp"
#include "errand.hpp"
#include "review.hpp"
#include "store.hpp"
#include "transport.hpp"
#include "trial.hpp"
#include "vigil.hpp"
#include "workspace.hpp"
#include <QElapsedTimer>
#include <QTimer>
#include <QVariantMap>
#include <map>
#include <memory>
#include <set>
namespace live {
struct Maker {
    QString id;
    QString name;
    QString company;
    Runtime runtime;
    std::function<QStringList()> places{};
};
class Crew final : public QObject {
    Q_OBJECT
    struct Run {
        std::unique_ptr<Transport> pipe;
        QStringList steps;
        QString trouble;
        QString kind;
        QElapsedTimer clock;
        QJsonObject usage;
        bool finished = false;
        bool failed = false;
        bool stopping = false;
    };
    struct Review {
        std::unique_ptr<Errand> errand;
        int turn = 0;
        QString who;
        QString maker;
        QElapsedTimer clock;
        std::vector<Question> questions;
        std::vector<Added> change;
    };
    struct Step {
        QString action;
        QString expected;
    };
    struct Rulebook {
        policy::Profile profile;
        std::vector<Step> steps;
    };
    struct Talk {
        std::unique_ptr<Errand> errand;
        int turn = 0;
        bool planning = false;
        bool waiting = false;
        QString maker;
        QString fix;
        std::vector<Fact> facts;
    };
    office::Store store;
    std::unique_ptr<office::Store> office;
    QString project;
    std::vector<office::Project> sites;
    std::set<QString> flows;
    Workspaces spaces;
    QString folder;
    Runtime agent;
    std::vector<Maker> makers;
    std::map<QString, std::vector<Model>> models;
    std::unique_ptr<Errand> scout;
    std::set<QString> tried;
    std::map<QString, QString> spent;
    struct Fit {
        enum Now { ready, checking, missing, unsafe, broken } now;
        QString about;
    };
    const Maker *known(const QString &maker) const;
    QString called(const QString &maker) const;
    QStringList allowed(const QString &where) const;
    QString placed(const QString &maker) const;
    Runtime runtime(const QString &maker) const;
    Fit fit(const QString &maker) const;
    bool settling(const QString &maker) const;
    bool usable(const QString &maker) const;
    QString lead(const QString &where) const;
    QString hired() const;
    QStringList others(const office::Work &) const;
    QString obstacle(const QString &maker) const;
    bool ranOut(const QString &maker, const QString &kind, const QString &why);
    void assign(office::Work &);
    std::vector<Model> menu(const QString &where) const;
    void learn();
    void test(const Maker &, const QString &place, const QString &key);
    void survey(const Maker &);
    void scouted();
    void dismissed(const QString &maker);
    QStringList workers(const office::Work &) const;
    QString critic(const office::Work &) const;
    QString judgedBy(const office::Work &) const;
    QJsonObject handover(const office::Work &, const Space &) const;
    QVariantList roster() const;
    std::vector<Copy> attic;
    bool browsing = false;
    bool past(const office::Work &) const;
    void rummage();
    bool toss(const Copy &);
    QVariantMap shelves() const;
    QStringList corrections() const;
    void meter(int id, const QString &who, const QString &what, const QString &maker,
               const QElapsedTimer &, const QJsonObject &usage);
    void meter(int id, const Review &);
    std::vector<office::Work> works;
    std::map<int, Run> runs;
    std::map<int, Review> reviews;
    std::map<int, std::vector<office::Finding>> findings;
    mutable std::map<std::pair<QString, int>, Rulebook> books;
    std::map<int, QStringList> logs;
    std::map<int, QStringList> strays;
    QVariantMap merged;
    QStringList clash;
    QString trouble;
    Talk chief;
    std::optional<Plan> plan;
    std::optional<Update> update;
    QString hitch;
    int turns = 0;
    int plans = 0;
    int limit = 3;
    Vigil vigil;
    bool busy() const;
    void rest(const QString &why);
    static QString holdup(const std::vector<office::Note> &);
    QString holdup(const office::Work &) const;
    office::Work *find(int id);
    std::vector<office::Job> board(int resumed = 0, bool strict = false) const;
    bool practising(const QString &where) const;
    const office::Store &shelf(const QString &where) const;
    QString home(const QString &where) const;
    QString slot(const QString &name) const;
    int elsewhere() const;
    void survey();
    void settleIn();
    void pump();
    bool launch(int id);
    void ended(int id, bool clean);
    QJsonArray repairs(const office::Work &) const;
    bool enlist(const std::vector<Draft> &, bool planned);
    void notice(const office::Work &, const QStringList &files);

    const Rulebook &book(const QString &where, int revision) const;
    const Rulebook &book(const office::Work &) const;
    static policy::Scope scope(const office::Work &);
    QStringList parts(const office::Work &, policy::Id) const;
    const office::Finding *latest(const office::Work &, policy::Id, int part) const;
    policy::Result outcome(const office::Work &, policy::Id, int part) const;
    policy::Result outcome(const office::Work &, policy::Id) const;
    void judge(std::vector<office::Finding>);
    void examine(office::Work &);
    void reviewed(int id, int turn, bool ok);
    QString reviewer(const office::Work &) const;
    bool open(const office::Work &) const;
    bool unchanged(office::Work &);
    policy::Decision verdict(const office::Work &) const;
    bool ready(const office::Work &) const;
    QString standing(const office::Work &) const;
    QVariantList proof(const office::Work &) const;
    void answered(office::Work &);

    std::optional<QStringList> begin(const QString &wish, const QStringList &limits);
    bool thinking() const;
    void talk(bool planning);
    void heard(int turn, bool ok);
    void recall();
    void keepPlan();
    std::vector<Fact> facts() const;
    QVariantMap proposal() const;
    QVariantMap report() const;

    struct Pull {
        QString link;
        QString head;
        QList<int> jobs;
        bool local = false;
    };
    struct Trip {
        QString where;
        QString head;
        QList<int> jobs;
        QString space;
        bool watching = false;
    };
    Post post;
    std::unique_ptr<Courier> courier;
    Trip trip;
    std::optional<Outgoing> parcel;
    std::vector<Pull> pulls;
    size_t round = 0;
    QString lately;
    QElapsedTimer asked;
    QTimer beat;
    std::vector<Pull> recorded(const QString &where) const;
    void record(const QString &where, const std::vector<Pull> &);
    bool delivering() const;
    std::optional<Space> sound();
    void weigh();
    void gather();
    Parcel wrap(const Outgoing &, const QString &link) const;
    void carry(const Outgoing &, const QString &link, const QString &space);
    void carried();
    void sent(const Courier &);
    void seen(const Courier &);
    void follow();
    QString link(int job) const;
    QVariantMap github() const;

    void remember();
    void forget();
    void publish();

  public:
    Crew(const QString &database, const QString &root, Runtime program, const QString &rules = {},
         std::vector<Maker> hands = {}, Post post = {});
    ~Crew() override;
    Q_DISABLE_COPY_MOVE(Crew)
    QVariantMap state() const;
    void look();
    void choose(const QString &where);
    void hire(const QStringList &chosen);
    void shift(int id, const QString &maker);
    void addPractice();
    void add(const QVariantMap &job);
    void start();
    void allow(int together);
    void pause(int id);
    void resume(int id);
    void hand(int id, const QString &owner);
    void widen(int id);
    void drop(int id);
    void check(int id);
    void settle(int id, int rule, int part, bool met);
    void tick(int id, int step, bool worked);
    void redo(int id);
    void combine();
    bool accept();
    void deliver(bool on);
    void offer();
    void send();
    void propose(const QString &goal, const QStringList &limits);
    void sketch(const QString &goal, const QStringList &limits);
    static QVariantList bill(const std::vector<office::Note> &);
    void correct(const QString &meant);
    void browse();
    void clear();
    void discard(const QString &id, const QString &seal);
    bool amend(const QVariantList &jobs, const QStringList &limits);
    void approve(const QVariantList &jobs, const QStringList &limits, bool go = false);
    void dismiss();
    void ask();
    void halt();
    void doze();
    static const QStringList &people();
  signals:
    void changed(QVariantMap state);
};
policy::Result inspect(const Space &, const QStringList &files);
policy::Result whole(const Space &, const QStringList &files);
}
