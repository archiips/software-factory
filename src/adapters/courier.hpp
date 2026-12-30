#pragma once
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
};
struct Outgoing {
    QString repo;
    QString head;
    int ahead = 0;
    QStringList files;
    QStringList subjects;
};
struct Parcel {
    QString folder;
    QString repo;
    QString head;
    QString branch;
    QString link;
    QString title;
    QString body;
};
std::optional<Outgoing> outgoing(const QString &folder, const Post &post, const QString &head = "HEAD");
bool concealed(const QString &file);
QStringList hidden(const QString &folder);
QStringList leaks(const QByteArray &patch, const QStringList &secrets);
class Courier final : public QObject {
    Q_OBJECT
    Post post;
    Parcel parcel;
    QProcess process;
    QTimer clock;
    QString base;
    QString said;
    QString address;
    bool closed = false;
    bool joined = false;
    bool landed = false;
    bool over = false;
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
    void bring();
    void end(const QString &trouble = {});

  public:
    Courier(Post post, Parcel parcel);
    ~Courier() override;
    Q_DISABLE_COPY_MOVE(Courier)
    void send();
    void look();
    QString trouble() const {
        return said;
    }
    QString link() const {
        return address;
    }
    QString branch() const {
        return parcel.branch;
    }
    bool settled() const {
        return closed;
    }
    bool merged() const {
        return joined;
    }
    bool here() const {
        return landed;
    }
  signals:
    void finished();
};
}
