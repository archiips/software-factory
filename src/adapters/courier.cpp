#include "courier.hpp"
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
    const auto range = base + ".." + all.head;
    all.ahead = read(folder, {"rev-list", "--count", range}).toInt();
    if (all.ahead) {
        all.files = lines(read(folder, {"diff", "--name-only", base + "..." + all.head}));
        all.subjects = lines(read(folder, {"log", "--reverse", "--format=%s", range}));
    }
    return all;
}
bool concealed(const QString &file) {
    static const QRegularExpression example("\\.(example|sample|template)\\z");
    static const QRegularExpression name(
        "(\\A|/)(\\.env(\\.[^/]*)?|[^/]*\\.env|[^/]*\\.(pem|key|p12|pfx)|"
        "id_(rsa|dsa|ecdsa|ed25519)|token[^/]*\\.txt)\\z",
        QRegularExpression::CaseInsensitiveOption);
    return name.match(file).hasMatch() && !example.match(file).hasMatch();
}
QStringList hidden(const QString &folder) {
    static const QRegularExpression entry(
        "\\A\\s*(?:export\\s+)?([A-Za-z_][A-Za-z0-9_]*)\\s*=\\s*(.*)\\z");
    static const QRegularExpression guarded("SECRET|PASS|TOKEN|KEY|CREDENTIAL",
                                            QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression login("\\A\\w[\\w+.-]*://[^:/@\\s]*:([^@\\s]+)@");
    QStringList values;
    QStringList folders{folder};
    for (int visited = 0; !folders.isEmpty() && visited < 4000; ++visited) {
        const QDir here(folders.takeFirst());
        for (const auto &name :
             here.entryList(QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot | QDir::NoSymLinks))
            if (name != ".git" && name != "node_modules" && name != ".venv" && name != "venv")
                folders.append(here.filePath(name));
        for (const auto &name :
             here.entryList({".env*", "*.env"}, QDir::Files | QDir::Hidden | QDir::NoSymLinks)) {
            QFile file(here.filePath(name));
            if (!concealed(name) || file.size() > 1024 * 1024 || !file.open(QIODevice::ReadOnly))
                continue;
            for (const auto &raw : QString::fromUtf8(file.readAll()).split('\n')) {
                const auto found = entry.match(raw.trimmed());
                auto value = found.captured(2).trimmed();
                if (value.size() > 1 && (value.front() == '"' || value.front() == '\'') &&
                    value.back() == value.front())
                    value = value.mid(1, value.size() - 2);
                if (const auto part = login.match(value); part.hasMatch()) {
                    values << part.captured(1) << QUrl::fromPercentEncoding(part.captured(1).toUtf8());
                } else if (value.size() >= 8 && guarded.match(found.captured(1)).hasMatch())
                    values << value;
            }
        }
    }
    values.removeIf([](const QString &value) { return value.size() < 6; });
    values.removeDuplicates();
    return values;
}
QStringList leaks(const QByteArray &patch, const QStringList &secrets) {
    static const QRegularExpression shape(
        "github_pat_\\w{20,}|gh[pousr]_\\w{30,}|\\bAKIA[0-9A-Z]{16}\\b|\\bsk-[A-Za-z0-9_-]{24,}|"
        "\\bxox[abprs]-[\\w-]{10,}|\\bAIza[\\w-]{35}|-----BEGIN [A-Z ]*PRIVATE KEY-----|"
        "\\b(postgres(ql)?|mysql|mongodb(\\+srv)?|redis|amqp)://[^:/@\\s]+:[^@\\s<>{}$]{4,}@");
    QStringList found;
    QString file = "a commit message";
    bool header = true;
    const auto note = [&](const QString &name) {
        if (!found.contains(name))
            found.append(name);
    };
    for (const auto &raw : patch.split('\n')) {
        if (raw.startsWith("commit ")) {
            file = "a commit message";
            header = true;
        } else if (raw.startsWith("diff --")) {
            header = true;
        } else if (raw.startsWith("@@")) {
            header = false;
        } else if (header && raw.startsWith("+++ b/")) {
            file = QString::fromUtf8(raw.mid(6)).trimmed();
            if (concealed(file))
                note(file);
            continue;
        }
        if (raw.startsWith('-'))
            continue;
        const auto text = QString::fromUtf8(raw);
        if (shape.match(text).hasMatch() ||
            std::ranges::any_of(secrets, [&](const QString &secret) { return text.contains(secret); }))
            note(file);
    }
    return found;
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
            if (const auto found = leaks(patch, hidden(parcel.folder)); !found.isEmpty())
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
void Courier::present() {
    const bool fresh = parcel.link.isEmpty();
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
            end();
        },
        parcel.body.toUtf8());
}
void Courier::look() {
    gh({"pr", "view", parcel.link, "--json", "state,baseRefName"},
       [this](bool ok, const QByteArray &text) {
           const auto pull = QJsonDocument::fromJson(text).object();
           const auto state = pull["state"].toString();
           if (!ok || (state != "MERGED" && state != "CLOSED"))
               return end();
           joined = state == "MERGED";
           base = pull["baseRefName"].toString();
           fetch([this] {
               closed = true;
               if (joined)
                   bring();
               else
                   end();
           });
       });
}
void Courier::bring() {
    git({"symbolic-ref", "--quiet", "--short", "HEAD"}, [this](bool ok, const QByteArray &branch) {
        if (!ok || QString::fromUtf8(branch).trimmed() != base)
            return end();
        git({"status", "--porcelain", "--untracked-files=all", "--", ".", ":(exclude,glob)**/.DS_Store"},
            [this](bool known, const QByteArray &dirt) {
                if (!known || !dirt.isEmpty())
                    return end();
                git({"merge", "--quiet", "--ff-only", "refs/remotes/origin/" + base},
                    [this](bool moved, const QByteArray &) {
                        landed = moved;
                        end();
                    });
            });
    });
}
}
