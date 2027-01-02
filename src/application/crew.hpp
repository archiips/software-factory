#pragma once
#include "chief.hpp"
#include "courier.hpp"
#include "errand.hpp"
#include "exam.hpp"
#include "review.hpp"
#include "store.hpp"
#include "tester.hpp"
#include "transport.hpp"
#include "trial.hpp"
#include "vigil.hpp"
#include "workspace.hpp"
#include <QElapsedTimer>
#include <QProcess>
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
bool safe(const QString &advice);
enum class Reach { ask, checks, hands, full };
class Crew final : public QObject {
    Q_OBJECT
    struct Run {
        std::unique_ptr<Transport> pipe;
        QStringList steps;
        QString trouble;
        QString kind;
        QElapsedTimer clock;
        QJsonObject usage;
        QString from;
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
        bool again = false;
    };
    struct Step {
        QString action;
        QString expected;
    };
    struct Rulebook {
        policy::Profile profile;
        std::vector<Step> steps;
        QString kind{};
        QString target{};
        QString label{};
        bool lost = false;
    };
    struct Test {
        std::unique_ptr<Exam> exam;
        int turn = 0;
        bool began = false;
        bool checks = false;
        bool walks = false;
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
    struct Nap {
        std::set<QString> flows;
        std::set<int> runs;
        std::set<int> reviews;
        std::set<int> exams;
        std::set<int> probes;
    };
    std::optional<Nap> nap;
    Workspaces spaces;
    QString folder;
    Runtime agent;
    std::vector<Maker> makers;
    std::map<QString, std::vector<Model>> models;
    std::unique_ptr<Errand> scout;
    std::set<QString> surveyed;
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
    std::vector<Decision> decisions(const QString &where) const;
    void keep(const QString &where, const std::vector<Decision> &);
    QStringList decided(const QString &where) const;
    QVariantList settled() const;
    void meter(int id, const QString &who, const QString &what, const QString &maker,
               const QElapsedTimer &, const QJsonObject &usage);
    void meter(int id, const Review &);
    std::vector<office::Work> works;
    std::map<int, Run> runs;
    std::map<int, Review> reviews;
    struct Probe {
        std::unique_ptr<Tester> tester;
        int turn = 0;
        QString who;
        QString maker;
        QElapsedTimer clock;
        int payer = 0;
        Marks marks{};
    };
    std::map<int, Test> exams;
    std::map<int, Probe> probes;
    std::shared_ptr<Chrome> chrome;
    QTimer closing;
    std::shared_ptr<Chrome> window();
    bool probe(office::Work &);
    void probed(int id, int turn);
    void unprobe(int id);
    bool weigh(office::Work &);
    void unfinished(const office::Work &, const QString &why);
    void save(const Space &, const QVariantList &jobs) const;
    std::map<int, std::vector<Command>> asks;
    Pantry pantry;
    QString proofs;
    QString references;
    struct Reading {
        QString key;
        QString name;
        std::unique_ptr<QProcess> process;
    };
    std::map<QString, Reading> readings;
    QString clipped;
    QVariantMap found;
    QJsonArray clips(const QString &key) const;
    void read(const QString &id);
    void sweep();
    void unread(const QString &id);
    bool digesting() const;
    QVariantList pinned(const QString &key) const;
    void equip(QJsonObject &task, const QString &where, const QString &key) const;
    std::map<int, std::vector<office::Finding>> findings;
    mutable std::map<std::pair<QString, int>, Rulebook> books;
    std::map<int, QStringList> logs;
    bool copied = false;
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
    QJsonObject inquiry(const office::Work &, const Space &, const std::vector<Question> &,
                        const std::vector<Added> &change, const QJsonArray &tries) const;
    void reviewed(int id, int turn, bool ok);
    QString reviewer(const office::Work &) const;
    bool open(const office::Work &) const;
    bool awaiting(const office::Work &) const;
    bool unchanged(office::Work &);
    policy::Decision verdict(const office::Work &) const;
    bool ready(const office::Work &) const;
    QString standing(const office::Work &) const;
    QVariantList proof(const office::Work &) const;
    QString overruled(const office::Work &, policy::Id rule, int part) const;
    int doubts(const office::Work &, policy::Id rule) const;
    void answered(office::Work &);

    static bool testable(const Rulebook &);
    static std::vector<policy::Id> tested(const Rulebook &, policy::Scope);
    bool permitted(const QString &where, const Command &) const;
    bool examining(int id) const;
    bool concerns(int id) const;
    bool settleable(const office::Work &, policy::Id) const;
    void mark(const office::Work &, const Marks &);
    void test(office::Work &);
    struct Prepared {
        Subject subject;
        std::vector<Command> asks;
        void leaveOut();
    };
    Prepared prepare(const QString &where, const Space &, const QString &tip, const Rulebook &,
                     bool checks) const;
    mutable std::map<int, QJsonObject> trips;
    bool guided = false;
    QString album(int id) const;
    QJsonObject keep(int id, const Tryout &, const QString &fingerprint) const;
    static QJsonObject entry(const Tried &, const QString &picture);
    QJsonObject tryout(int id) const;
    void tried(int id, const QJsonObject &record);
    std::optional<QJsonObject> current(const office::Work &) const;
    bool tripped(const office::Work &) const;
    bool excused(const Tryout &) const;
    static QVariantMap shownTryout(const QJsonObject &);
    void carry(int id, QJsonObject &record, const std::vector<Act> &broke = {}) const;
    static QString permission(const QString &where, const Command &);
    void enter(int id, Subject);
    void invigilate();
    void examined(int id, int turn);
    void proven(const Marks &);
    void prove();
    void retest();
    bool rally(office::Work &);
    struct Musing {
        std::unique_ptr<Errand> errand;
        int turn = 0;
        QString maker;
        QString where;
        QString again;
        std::vector<office::Correction> loose;
    };
    Musing musing;
    std::optional<office::Lesson> taught(const office::Work &) const;
    bool enforced(const office::Lesson &) const;
    bool teaching(const office::Lesson &) const;
    bool provable() const;
    bool explainable(const office::Work &, const std::vector<office::Note> &) const;
    QStringList reminders(const office::Work &) const;
    void regret(const office::Work &, const QString &words, const QStringList &files = {});
    void noticed(const QList<int> &jobs, const QString &sent, const Edits &);
    void ponder(const QString &where);
    void fade();
    QList<int> faded;
    void mused(int turn, bool ok);
    std::vector<Past> pasts(const office::Lesson &, const Space &, const QStringList &files) const;
    void recognize(const office::Work &, const QStringList &printed);
    QVariantMap lessons() const;
    QStringList wishes(const office::Work &) const;
    QString aside;
    bool mingle(const QJsonObject &record, const Marks &marks);
    void mingled(int turn);
    void overlook();
    bool nudge(office::Work &, const QString &event);
    bool insist(office::Work &);
    bool vouched() const;
    QVariantMap request() const;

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
        QString advice{};
        bool willing = false;
        qint64 since = 0;
    };
    struct Signal {
        QString failing;
        bool pending = false;
    };
    struct Landing {
        QString link;
        QString commit;
        QList<int> jobs;
        QStringList files;
        int by = 0;
        bool asked = false;
        qint64 when = 0;
        bool alone = false;
    };
    std::vector<Landing> landings(const QString &where) const;
    void land(const QString &where, std::vector<Landing> all);
    void arrived(const QString &where, const Pull &pull, const QString &commit);
    bool undoing(const Landing &) const;
    bool restores(const QList<int> &jobs, const QString &head) const;
    QVariantList undoable() const;
    bool earned() const;
    bool held() const;
    bool trusted() const;
    Reach reach(const QString &where) const;
    void broaden(office::Work &);
    void embark();
    void doubt(const QString &where);
    void ailing(const QString &where);
    bool alone(const QString &link);
    bool wished(const QString &where, const QList<int> &jobs) const;
    void revert(int id, bool asked);
    static QString overtaken();
    QString reopened(int id) const;
    void reopen(int id, const QString &words);
    void readvise(const QString &where, const QString &link, const QString &words);
    bool outbound();
    void recheck(const QString &where, const Pull &pull, const QString &commit);
    void aftermath();
    void tell(const QString &where, const QList<int> &jobs);
    QString told() const;
    QVariantMap tally() const;
    void proved(const Marks &marks, const Tryout &seen, bool checks, bool walks);
    struct Trip {
        QString where;
        QString head;
        QList<int> jobs;
        QString space;
        bool watching = false;
        QString advice{};
        QString link{};
        bool merging = false;
        bool alone = false;
        bool recalling = false;
        bool pressed = false;
        QString worry{};
    };
    Post post;
    std::unique_ptr<Courier> courier;
    Trip trip;
    QJsonObject offering(const QString &where) const;
    bool away(int job);
    bool recall(bool pressed);
    void recalled(const Courier &);
    std::map<QString, Signal> signs;
    struct After {
        QString where;
        Space space;
    };
    After after;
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
    std::pair<QString, QString> origin(const office::Work &) const;
    QVariantMap opened;
    std::vector<std::pair<QString, Pull>> watched() const;
    void follow();
    QString link(int job) const;
    QVariantMap github() const;
    QString counsel(const Pull &) const;
    QString because(const office::Work &, const QString &standing) const;
    int stage(const office::Work &) const;
    QVariantMap inbox() const;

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
    void redo(int id, const QString &words = {});
    void unfold(int id);
    void complain(int id, const QString &words);
    void mind(int correction);
    void split(int correction);
    void unlearn(int lesson);
    void rename(int lesson, const QString &words);
    void train(int lesson);
    void permit(const QStringList &texts);
    void forbid();
    void excuse(int id);
    void later();
    void introduce();
    void combine();
    bool accept();
    void deliver(bool on);
    void offer();
    void merge(const QString &link);
    void undo(int id);
    void renew(const QString &link);
    void trust(bool on);
    void extend(int chosen);
    void hold(bool on);
    void greet();
    void send();
    void propose(const QString &goal, const QStringList &limits);
    void sketch(const QString &goal, const QStringList &limits);
    void attach(const QStringList &files, bool brand = false);
    void detach(const QString &id);
    void describe(const QString &words);
    void spot();
    static QVariantList bill(const std::vector<office::Note> &);
    void correct(const QString &meant);
    void decide(const QString &ask, const QString &answer);
    void recast();
    void redecide(int id, const QString &answer);
    void browse();
    bool leave(const QString &where);
    QString account(const QString &where) const;
    void clear();
    void discard(const QString &id, const QString &seal);
    bool amend(const QVariantList &jobs, const QStringList &limits);
    void approve(const QVariantList &jobs, const QStringList &limits, bool go = false);
    void dismiss();
    void ask();
    void halt();
    void doze();
    void wake();
    static const QStringList &people();
  signals:
    void changed(QVariantMap state);
};
int fetch(const QString &file, const QString &folder);
policy::Result inspect(const Space &, const QStringList &files);
policy::Result whole(const Space &, const QStringList &files);
}
