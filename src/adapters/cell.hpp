#pragma once
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <memory>
#include <optional>
#include <vector>
namespace live {
enum class Ran { passed, failed, nothing, unseen, late, full, stopped, broken };
struct Outcome {
    Ran how = Ran::broken;
    int count = -1;
    QString tail;
};
Outcome readTests(const QString &output, int code);
struct Command {
    QString kind;
    QString target;
    QString label;
    QString text;
    QString use = "tests";
    bool operator==(const Command &) const = default;
};
std::optional<Command> testCommand(const QString &folder, const QString &commit, const QString &kind,
                                   const QString &target);
using Shopping = std::vector<std::pair<QString, QByteArray>>;
struct Outing {
    Command command;
    QString folder;
    QString commit;
    QString installed{};
    QString later{};
    QStringList overlay{};
    QString keep{};
    Shopping list{};
    int port = 0;
};
struct Limits {
    int patience = 300000;
    qint64 space = 5LL << 30;
    int programs = 400;
};
QByteArray committed(const QString &folder, const QString &commit, const QString &file);
QStringList listed(const QString &folder, const QString &commit, const QString &place);
int freePort(int wanted = 0);
QString roomName(const QString &kind);
void clearRooms();
class Cell final : public QObject {
    Q_OBJECT
    struct Room;
    std::shared_ptr<Room> room;
    QProcess process;
    QProcess guard;
    QTimer timeout;
    QTimer gauge;
    Outing order;
    Limits limits;
    QByteArray output;
    Outcome result;
    QString whole;
    std::optional<Ran> cause;
    bool started = false;
    bool closed = false;
    qint64 roomy = 0;
    qint64 family = 0;
    QString path(const QString &name) const;
    void launch();
    bool store() const;
    void quit(Ran why);
    void sweep(int signal) const;
    void dismiss();
    void end(Ran how);

  public:
    explicit Cell(QObject *parent = nullptr);
    ~Cell() override;
    Q_DISABLE_COPY_MOVE(Cell)
    void start(Outing what, Limits most = {});
    void stop();
    QString printed() const;
    const QString &everything() const {
        return whole;
    }
    std::vector<qint64> inside() const;
    const Outcome &outcome() const {
        return result;
    }
  signals:
    void finished();
};
}
