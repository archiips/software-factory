#pragma once
#include "dispatch.hpp"
#include "policy.hpp"
#include "session.hpp"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>

namespace office {
struct Project {
    QString id;
    QString name;
    QString folder;
    bool readOnly;
};
struct Revision {
    int number;
    QString reason;
    QString created;
    std::optional<policy::Draft> overrides;
    QByteArray bindings;
};
struct Task {
    Key key;
    QString project;
    int revision;
    bool operator==(const Task &) const = default;
};
struct Receipt {
    Key key;
    policy::Check check;
    int attempt;
    policy::Result result;
    QString source;
    bool operator==(const Receipt &) const = default;
};
enum class Ending { none, finished, failed, stopped, unknown, accepted, dropped, proposed };
struct Work {
    int id = 0;
    QString project;
    QString title;
    QString goal;
    QString owner;
    QStringList paths;
    Phase phase = Phase::queued;
    Ending ending = Ending::none;
    int revision = 0;
    QString space;
    QString fingerprint;
    QStringList contributors;
    QStringList expects;
    bool bug = false;
    QString maker{};
    QString model{};
    QString effort{};
    bool operator==(const Work &) const = default;
};
struct Note {
    QString who;
    QString event;
    bool operator==(const Note &) const = default;
};
struct Finding {
    int id = 0;
    int work = 0;
    policy::Id rule = policy::Id::comments;
    int part = 0;
    policy::Result result = policy::Result::missing;
    QString who;
    QString note;
    QStringList places;
    QString fingerprint;
    bool operator==(const Finding &) const = default;
};
struct Correction {
    int id = 0;
    int work = 0;
    QString project;
    QString words;
    QString commit{};
    QStringList files{};
    int lesson = 0;
    bool operator==(const Correction &) const = default;
};
struct Lesson {
    int id = 0;
    QString project;
    QString title;
    int work = 0;
    QString caught{};
    bool dropped = false;
    bool operator==(const Lesson &) const = default;
};
class Store final {
    QSqlDatabase db;
    QSqlQuery sql(const QString &, QVariantList args = {}) const;

  public:
    static constexpr int latest = 13;
    explicit Store(const QString &path);
    ~Store();
    Q_DISABLE_COPY_MOVE(Store)
    void transaction(const std::function<void()> &);
    policy::Profile pin(const QString &run, const QString &provider);
    bool claim(const QString &run, const QString &key, bool grant);
    void unguided(const QString &run);
    void delivered(const QString &run);
    void pending(const QString &run, const QString &key);
    void report(const QString &run, const QString &status, std::optional<bool> match = {});
    void confirm(const QString &run);
    QString lastReport() const;
    Rows rows() const;
    std::vector<Event> trace() const;
    Rows replace(const std::vector<Event> &trace);
    QString setting(const QString &name) const;
    void setting(const QString &name, const QString &value);
    int revision(const QString &) const;
    policy::Profile snapshot(const QString &, int) const;
    bool activate(const QString &, int, const policy::Draft &, const QString &reason = {},
                  const QByteArray &bindings = {});
    std::vector<Project> projects() const;
    void enroll(const Project &);
    void readOnly(const QString &project, bool);
    void forget(const QString &project);
    std::vector<Revision> revisions(const QString &project) const;
    void adopt(const std::vector<Task> &, const std::vector<Receipt> &);
    void record(const Receipt &);
    std::vector<Task> tasks() const;
    std::vector<Receipt> receipts() const;
    int add(const Work &);
    void save(const Work &);
    std::vector<Work> works() const;
    void note(int work, const QString &who, const QString &event);
    std::vector<Note> notes(int work) const;
    void judge(std::vector<Finding> &);
    std::vector<Finding> findings() const;
    int correct(const Correction &);
    void file(int correction, int lesson);
    std::vector<Correction> corrections(const QString &project) const;
    int teach(const Lesson &);
    void save(const Lesson &);
    std::vector<Lesson> lessons(const QString &project) const;
};
}
