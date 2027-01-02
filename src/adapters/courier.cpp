#include "courier.hpp"
#include "secrets.hpp"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>
#include <algorithm>
#include <utility>
namespace live {
namespace {
constexpr qsizetype largest = 64 * 1024 * 1024;
constexpr int patience = 120000;
QProcessEnvironment surroundings() {
    QProcessEnvironment clean;
    clean.insert("PATH", "/usr/bin:/bin:/usr/sbin:/sbin");
    clean.insert("HOME", QDir::homePath());
    clean.insert("GIT_TERMINAL_PROMPT", "0");
    clean.insert("GH_PROMPT_DISABLED", "1");
    clean.insert("GH_NO_UPDATE_NOTIFIER", "1");
    clean.insert("NO_COLOR", "1");
    clean.insert("LC_ALL", "C");
    return clean;
}
QStringList quiet(const QString &folder) {
    return {"-c", "core.hooksPath=/dev/null", "-c", "core.fsmonitor=false",
            "-c", "core.quotePath=false",     "-C", folder};
}
QString read(const QString &folder, const QStringList &args) {
    QProcess process;
    process.setProcessEnvironment(surroundings());
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start("/usr/bin/git", quiet(folder) + args);
    if (!process.waitForFinished(20000)) {
        process.kill();
        process.waitForFinished(2000);
        return {};
    }
    return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0
               ? QString::fromUtf8(process.readAllStandardOutput()).trimmed()
               : QString();
}
QStringList lines(const QString &text) {
    return text.split('\n', Qt::SkipEmptyParts);
}
QString repository(QString address, const QString &host) {
    if (address.startsWith("git@github.com:"))
        address = "https://github.com/" + address.mid(15);
    else if (address.startsWith("ssh://git@github.com/"))
        address = "https://github.com/" + address.mid(21);
    if (const QUrl url(address); url.scheme() == "https" && !url.userInfo().isEmpty())
        address = url.toString(QUrl::RemoveUserInfo);
    if (!address.startsWith(host))
        return {};
    auto name = address.mid(host.size());
    if (name.endsWith(".git"))
        name.chop(4);
    static const QRegularExpression safe("\\A[A-Za-z0-9][A-Za-z0-9-]*/[A-Za-z0-9._-]+\\z");
    return safe.match(name).hasMatch() ? name : QString();
}
}
std::optional<Outgoing> outgoing(const QString &folder, const Post &post, const QString &head) {
    if (post.helper.isEmpty() || folder.isEmpty())
        return {};
    Outgoing all;
    all.repo = repository(read(folder, {"remote", "get-url", "origin"}), post.host);
    if (all.repo.isEmpty())
        return {};
    all.head = read(folder, {"rev-parse", "--verify", head + "^{commit}"});
    auto base = read(folder, {"symbolic-ref", "--quiet", "refs/remotes/origin/HEAD"});
    for (const auto &name : {"refs/remotes/origin/main", "refs/remotes/origin/master"})
        if (base.isEmpty() && !read(folder, {"rev-parse", "--verify", "--quiet", name}).isEmpty())
            base = name;
    if (all.head.isEmpty() || base.isEmpty())
        return all;
    all.base = base;
    const auto range = base + ".." + all.head;
    all.ahead = read(folder, {"rev-list", "--count", range}).toInt();
    if (all.ahead) {
        all.files = lines(read(folder, {"diff", "--name-only", base + "..." + all.head}));
        all.subjects = lines(read(folder, {"log", "--reverse", "--format=%s", range}));
    }
    return all;
}
QString difference(const QString &folder, const Outgoing &load) {
    return load.base.isEmpty()
               ? QString()
               : read(folder, {"diff", "-U0", "--no-color", "--no-ext-diff", "--no-textconv",
                               "--no-renames", load.base + "..." + load.head});
}
Courier::Courier(Post where, Parcel what) : post(std::move(where)), parcel(std::move(what)) {
    process.setProcessEnvironment(surroundings());
    clock.setSingleShot(true);
    clock.setInterval(patience);
    connect(&clock, &QTimer::timeout, &process, &QProcess::kill);
    const auto done = [this](bool ok) {
        clock.stop();
        if (!next || over)
            return;
        const auto then = std::exchange(next, nullptr);
        const auto text = process.readAllStandardOutput();
        QTimer::singleShot(0, this, [this, then, ok, text] {
            if (!over)
                then(ok, text);
        });
    };
    connect(&process, &QProcess::finished, this, [done](int code, QProcess::ExitStatus how) {
        done(how == QProcess::NormalExit && code == 0);
    });
    connect(&process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done(false);
    });
}
Courier::~Courier() {
    over = true;
    process.disconnect(this);
    if (process.state() != QProcess::NotRunning) {
        process.kill();
        process.waitForFinished(2000);
    }
}
void Courier::run(const QString &program, const QStringList &args,
                  std::function<void(bool, const QByteArray &)> then, const QByteArray &input) {
    next = std::move(then);
    process.setStandardErrorFile(QProcess::nullDevice());
    clock.start();
    process.start(program, args);
    if (!input.isEmpty())
        process.write(input);
    process.closeWriteChannel();
}
void Courier::git(const QStringList &args, std::function<void(bool, const QByteArray &)> then) {
    auto helper = post.helper;
    helper.replace("'", "'\\''");
    run("/usr/bin/git",
        quiet(parcel.folder) +
            QStringList{"-c", "credential.helper=", "-c",
                        "credential.helper=!'" + helper + "' auth git-credential"} +
            args,
        std::move(then));
}
void Courier::gh(const QStringList &args, std::function<void(bool, const QByteArray &)> then,
                 const QByteArray &input) {
    run(post.helper, args, std::move(then), input);
}
void Courier::end(const QString &trouble) {
    if (over)
        return;
    over = true;
    said = trouble;
    emit finished();
}
void Courier::ask(std::function<void()> then) {
    gh({"repo", "view", parcel.repo, "--json", "defaultBranchRef,viewerPermission"},
       [this, then](bool ok, const QByteArray &text) {
           const auto about = QJsonDocument::fromJson(text).object();
           base = about["defaultBranchRef"].toObject()["name"].toString();
           if (!ok || base.isEmpty())
               return end(
                   "GitHub didn't answer. Check your internet, or run gh auth login in Terminal.");
           if (!QStringList{"ADMIN", "MAINTAIN", "WRITE"}.contains(about["viewerPermission"].toString()))
               return end("Your GitHub account can't add work to " + parcel.repo + ".");
           then();
       });
}
void Courier::fetch(std::function<void()> then) {
    git({"fetch", "--quiet", "--no-tags", post.host + parcel.repo + ".git",
         "+refs/heads/" + base + ":refs/remotes/origin/" + base},
        [this, then](bool ok, const QByteArray &) {
            if (!ok)
                return end("GitHub's copy couldn't be read. Try again.");
            then();
        });
}
void Courier::send() {
    ask([this] { fetch([this] { inspect(); }); });
}
void Courier::inspect() {
    git({"log", "-p", "-m", "-U0", "--no-color", "--no-ext-diff", "--no-textconv", "--text",
         "refs/remotes/origin/" + base + ".." + parcel.head},
        [this](bool ok, const QByteArray &patch) {
            if (!ok)
                return end("The work couldn't be read, so nothing was sent.");
            if (patch.isEmpty())
                return end("GitHub already has all of this.");
            if (patch.size() > largest)
                return end("This is too big to check for passwords, so nothing was sent.");
            const auto secrets = hidden(parcel.folder);
            auto words = " " + parcel.title + "\n" + parcel.body;
            if (!leaks(words.replace("\n", "\n ").toUtf8(), secrets).isEmpty())
                return end("Nothing was sent. There may be a password or key in what a job says.");
            if (const auto found = leaks(patch, secrets); !found.isEmpty())
                return end("Nothing was sent. There may be a password or key in " +
                           found.mid(0, 3).join(", ") + ".");
            if (parcel.link.isEmpty())
                return push();
            gh({"pr", "view", parcel.link, "--json", "state,headRefName"},
               [this](bool known, const QByteArray &text) {
                   const auto pull = QJsonDocument::fromJson(text).object();
                   if (known && pull["state"].toString() == "OPEN")
                       parcel.branch = pull["headRefName"].toString();
                   else
                       parcel.link.clear();
                   push();
               });
        });
}
void Courier::push() {
    if (parcel.branch.isEmpty() || parcel.branch == base)
        return end("The work couldn't be sent.");
    git({"push", "--quiet", "--no-verify", post.host + parcel.repo + ".git",
         parcel.head + ":refs/heads/" + parcel.branch},
        [this](bool ok, const QByteArray &) {
            if (!ok)
                return end("GitHub didn't accept the work. Try again.");
            present();
        });
}
void Courier::recall() {
    gh({"pr", "list", "--repo", parcel.repo, "--head", parcel.branch, "--state", "all", "--json",
        "url,isCrossRepository"},
       [this](bool ok, const QByteArray &text) {
           const auto all = QJsonDocument::fromJson(text);
           heard = ok && all.isArray();
           if (!heard)
               return end("GitHub didn't say whether it already has this work. The app will ask again "
                          "soon.");
           for (const auto &one : all.array())
               if (const auto url = one[u"url"].toString();
                   one[u"isCrossRepository"] == QJsonValue(false) &&
                   url.startsWith(post.host + parcel.repo + "/pull/"))
                   address = url;
           end();
       });
}
void Courier::present() {
    const bool fresh = parcel.link.isEmpty();
    doubtful = fresh;
    const QStringList words{"--title", parcel.title, "--body-file", "-"};
    gh(
        fresh ? QStringList{"pr", "create", "--repo", parcel.repo, "--base", base, "--head",
                            parcel.branch} +
                    words
              : QStringList{"pr", "edit", parcel.link} + words,
        [this, fresh](bool ok, const QByteArray &text) {
            const auto told = QString::fromUtf8(text).trimmed().section('\n', -1);
            address = fresh ? told : parcel.link;
            if (!ok || !address.startsWith(post.host + parcel.repo + "/pull/")) {
                address.clear();
                return end("The work is on GitHub, but the pull request didn't open. Try again.");
            }
            doubtful = false;
            end();
        },
        parcel.body.toUtf8());
}
void Courier::look() {
    const QString wanted = "state,baseRefName,headRefOid,number,mergeCommit";
    gh({"pr", "view", parcel.link, "--json", plain ? wanted : wanted + ",statusCheckRollup"},
       [this](bool ok, const QByteArray &text) {
           if (!ok && !std::exchange(plain, true))
               return look();
           const auto pull = QJsonDocument::fromJson(text).object();
           const auto state = pull["state"].toString();
           static const QRegularExpression commit("\\A[0-9a-f]{40,64}\\z");
           tip = pull["headRefOid"].toString();
           if (ok && pull.contains("statusCheckRollup"))
               check(pull["statusCheckRollup"].toArray());
           newer = ok && !parcel.head.isEmpty() && tip != parcel.head && commit.match(tip).hasMatch();
           if (newer && !worry.isEmpty())
               worry = "Not merged. Someone changed it on GitHub after the app tested it.";
           if (!ok || (state != "MERGED" && state != "CLOSED"))
               return end(ok || worry.isEmpty()
                              ? worry
                              : "GitHub stopped answering. The app will look again soon.");
           joined = state == "MERGED";
           made = pull["mergeCommit"].toObject()["oid"].toString();
           if (!commit.match(made).hasMatch())
               made.clear();
           base = pull["baseRefName"].toString();
           number = pull["number"].toInt();
           fetch([this] {
               closed = true;
               edits.unclear = newer;
               if (joined && newer && number > 0)
                   compare();
               else
                   settle();
           });
       });
}
void Courier::merge() {
    gh({"repo", "view", parcel.repo, "--json",
        "defaultBranchRef,mergeCommitAllowed,squashMergeAllowed,rebaseMergeAllowed"},
       [this](bool ok, const QByteArray &text) {
           const auto about = QJsonDocument::fromJson(text).object();
           base = about["defaultBranchRef"].toObject()["name"].toString();
           way = about["mergeCommitAllowed"].toBool()   ? "--merge"
                 : about["squashMergeAllowed"].toBool() ? "--squash"
                 : about["rebaseMergeAllowed"].toBool() ? "--rebase"
                                                        : "";
           if (!ok || base.isEmpty() || way.isEmpty())
               return end("GitHub didn't answer, so nothing was merged.");
           fetch([this] { join(); });
       });
}
void Courier::join() {
    git({"merge-base", "--is-ancestor", "refs/remotes/origin/" + base, parcel.head},
        [this](bool current, const QByteArray &) {
            if (!current) {
                late = true;
                catching = true;
                worry = "Not merged. Your main branch changed after this was tested.";
                return bring();
            }
            ready();
        });
}
void Courier::check(const QJsonArray &all) {
    red.clear();
    running = false;
    heard = true;
    for (const auto &value : all) {
        const auto one = value.toObject();
        const auto name = one[one.contains("name") ? "name" : "context"].toString().simplified();
        const auto how = one[one.contains("state") ? "state" : "conclusion"].toString();
        if (how.isEmpty() || how == "PENDING" || how == "EXPECTED")
            running = true;
        else if (how != "SUCCESS" && how != "NEUTRAL" && how != "SKIPPED" && red.isEmpty())
            red = name.isEmpty() ? "one with no name" : name.left(80);
    }
}
void Courier::ready() {
    gh({"pr", "view", parcel.link, "--json", "statusCheckRollup"},
       [this](bool ok, const QByteArray &text) {
           const auto pull = QJsonDocument::fromJson(text).object();
           if (!ok || !pull.contains("statusCheckRollup"))
               return end("GitHub didn't answer, so nothing was merged.");
           check(pull["statusCheckRollup"].toArray());
           if (!red.isEmpty())
               return end("Not merged. A check on GitHub failed: " + red + ".");
           if (running)
               return end("Not merged yet. GitHub is still running its checks.");
           bound = true;
           gh({"pr", "merge", parcel.link, way, "--match-head-commit", parcel.head},
              [this](bool, const QByteArray &) {
                  worry = "GitHub hasn't merged it. Open it there to see why.";
                  look();
              });
       });
}
void Courier::settle() {
    if (joined)
        bring();
    else
        end();
}
void Courier::compare() {
    git({"fetch", "--quiet", "--no-tags", post.host + parcel.repo + ".git",
         "refs/pull/" + QString::number(number) + "/head"},
        [this](bool ok, const QByteArray &) { ok ? trace() : settle(); });
}
void Courier::trace() {
    git({"merge-base", "--is-ancestor", parcel.head, tip},
        [this](bool on, const QByteArray &) { on ? list() : settle(); });
}
void Courier::list() {
    git({"log", "--reverse", "--first-parent", "--no-merges", "--name-only", "--format=%x01%s",
         parcel.head + ".." + tip},
        [this](bool known, const QByteArray &text) {
            edits.unclear = !known;
            for (const auto &one : lines(QString::fromUtf8(known ? text : QByteArray())))
                if (one.startsWith(QChar(1)))
                    edits.subjects.append(one.mid(1));
                else if (!edits.files.contains(one))
                    edits.files.append(one);
            settle();
        });
}
void Courier::arrive() {
    std::exchange(catching, false) ? look() : end();
}
void Courier::bring() {
    git({"symbolic-ref", "--quiet", "--short", "HEAD"}, [this](bool ok, const QByteArray &branch) {
        if (!ok || QString::fromUtf8(branch).trimmed() != base)
            return arrive();
        git({"status", "--porcelain", "--untracked-files=all", "--", ".", ":(exclude,glob)**/.DS_Store"},
            [this](bool known, const QByteArray &dirt) {
                if (!known || !dirt.isEmpty())
                    return arrive();
                git({"merge", "--quiet", "--ff-only", "refs/remotes/origin/" + base},
                    [this](bool moved, const QByteArray &) {
                        landed = moved;
                        arrive();
                    });
            });
    });
}
}
