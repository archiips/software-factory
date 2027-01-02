#pragma once
#include <QJsonArray>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <functional>
#include <optional>
namespace live {
struct Post {
    QString helper;
    QString host = "https://github.com/";
    int calm = 60000;
};
struct Outgoing {
    QString repo;
    QString head;
    QString base;
    int ahead = 0;
    QStringList files;
    QStringList subjects;
};
struct Edits {
    QStringList subjects;
    QStringList files;
    bool unclear = false;
};
struct Parcel {
    QString folder;
    QString repo;
    QString head;
    QString branch;
    QString link;
    QString title;
    QString body;
    QString advice{};
};
std::optional<Outgoing> outgoing(const QString &folder, const Post &post, const QString &head = "HEAD");
QString difference(const QString &folder, const Outgoing &load);
class Courier final : public QObject {
    Q_OBJECT
    Post post;
    Parcel parcel;
    QProcess process;
    QTimer clock;
    QString base;
    QString said;
    QString worry;
    QString way;
    QString made;
    QString address;
    Edits edits;
    QString tip;
    int number = 0;
    bool closed = false;
    bool joined = false;
    bool landed = false;
    bool newer = false;
    bool late = false;
    bool catching = false;
    bool bound = false;
    bool over = false;
    QString red;
    bool running = false;
    bool heard = false;
    bool doubtful = false;
    bool plain = false;
    std::function<void(bool, const QByteArray &)> next;
    void run(const QString &program, const QStringList &args,
             std::function<void(bool, const QByteArray &)> then, const QByteArray &input = {});
    void git(const QStringList &args, std::function<void(bool, const QByteArray &)> then);
    void gh(const QStringList &args, std::function<void(bool, const QByteArray &)> then,
            const QByteArray &input = {});
    void ask(std::function<void()> then);
    void fetch(std::function<void()> then);
    void inspect();
    void push();
    void present();
    void compare();
    void trace();
    void list();
    void settle();
    void join();
    void ready();
    void check(const QJsonArray &all);
    void bring();
    void arrive();
    void end(const QString &trouble = {});

  public:
    Courier(Post post, Parcel parcel);
    ~Courier() override;
    Q_DISABLE_COPY_MOVE(Courier)
    void send();
    void recall();
    void look();
    void merge();
    QString trouble() const {
        return said;
    }
    QString link() const {
        return address;
    }
    QString branch() const {
        return parcel.branch;
    }
    bool uncertain() const {
        return doubtful;
    }
    bool settled() const {
        return closed;
    }
    bool merged() const {
        return joined;
    }
    QString commit() const {
        return made;
    }
    bool asked() const {
        return bound;
    }
    bool answered() const {
        return heard;
    }
    QString failing() const {
        return red;
    }
    bool pending() const {
        return running;
    }
    bool behind() const {
        return late;
    }
    bool moved() const {
        return newer;
    }
    const Edits &edited() const {
        return edits;
    }
    bool here() const {
        return landed;
    }
  signals:
    void finished();
};
}
