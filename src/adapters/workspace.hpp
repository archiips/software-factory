#pragma once
#include <QString>
#include <QStringList>
#include <functional>
#include <optional>
#include <utility>
#include <vector>
namespace live {
struct Space {
    QString id;
    QString source;
    QString tree;
    QString data;
    QString branch;
    QString base;
    int port = 0;
    bool operator==(const Space &) const = default;
};
struct Added {
    QString file;
    std::vector<std::pair<int, QString>> lines;
    bool deleted = false;
    std::vector<std::pair<int, QString>> removed{};
    bool partial = false;
    QStringList touched{};
};
struct Use {
    QString name;
    QString file;
    int line = 0;
    QString text;
    bool operator==(const Use &) const = default;
};
struct Line {
    char kind = ' ';
    int was = 0;
    int now = 0;
    QString text;
    bool operator==(const Line &) const = default;
};
struct Page {
    QString file;
    bool made = false;
    bool gone = false;
    bool guarded = false;
    bool unreadable = false;
    bool cut = false;
    int added = 0;
    int removed = 0;
    std::vector<Line> lines{};
};
QString defines(const QString &line);
struct Copy {
    QString id;
    QString tip;
    QString tree;
    QString seal;
    bool folder = false;
    bool stuck = false;
    bool kept = false;
    qint64 bytes = 0;
    QStringList files{};
    QStringList unsaved{};
    QStringList extras{};
    bool safe() const {
        return kept && !stuck && unsaved.isEmpty() && extras.isEmpty();
    }
};
enum class Refusal {
    none,
    badName,
    notRepository,
    unsaved,
    taken,
    notOurs,
    leftovers,
    failed,
    conflict,
    moved
};
class Workspaces {
    QString root;
    int ports() const;
    bool ours(const Space &) const;

  public:
    explicit Workspaces(const QString &folder);
    Refusal prepare(const QString &source, const QString &id, Space &made) const;
    std::optional<Space> find(const QString &id) const;
    std::optional<QStringList> changed(const Space &) const;
    std::vector<Added> added(const Space &, const QStringList &files) const;
    std::vector<Use> uses(const Space &, const std::vector<Added> &change) const;
    std::vector<std::pair<QString, QString>> around(const Space &, const std::vector<Added> &change,
                                                    const std::vector<Use> &) const;
    QString fingerprint(const Space &) const;
    Refusal release(const Space &) const;
    Refusal commit(const Space &, const QString &message) const;
    Refusal combine(const QString &source, const QString &id, const std::vector<Space> &, Space &made,
                    QStringList &conflicts) const;
    Refusal renew(const QString &source, const QString &id, const QString &work, const QString &base,
                  Space &made, QStringList &conflicts) const;
    Refusal accept(const Space &) const;
    QString tip(const Space &) const;
    bool pin(const QString &source, const QString &commit, const QString &name) const;
    bool unpin(const QString &source, const QString &name) const;
    QString pinned(const QString &source, const QString &name) const;
    QStringList touched(const QString &source, const QString &commit) const;
    QStringList brought(const QString &source, const QString &commit, const QString &sent) const;
    Refusal reversible(const QString &source, const QString &commit) const;
    QString parent(const Space &space) const;
    bool gone(const QString &source, const QStringList &files) const;
    bool same(const QString &source, const QString &one, const QString &other) const;
    bool restored(const QString &source, const QString &commit, const QString &now) const;
    Refusal reverse(const Space &, const QString &commit) const;
    QStringList top(const QString &source) const;
    std::optional<std::vector<Copy>> copies(const QString &source,
                                            const std::function<bool(QString)> &wanted) const;
    Refusal purge(const QString &source, const Copy &) const;
    std::optional<std::vector<Page>> pages(const QString &folder, const QString &range) const;
    static bool peek(const QString &source, const QString &target);
    static bool sample(const QString &folder, const QString &file, const QByteArray &text);
};
}
