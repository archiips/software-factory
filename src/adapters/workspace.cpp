#include "workspace.hpp"
#include "courier.hpp"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTcpServer>
#include <set>
namespace live {
namespace {
constexpr int firstPort = 41000;
constexpr int portStep = 10;
constexpr size_t shown = 400;
const QStringList author{"-c", "user.name=Software Factory", "-c", "user.email=factory@localhost",
                         "-c", "commit.gpgsign=false"};
struct Output {
    bool ok;
    QByteArray text;
};
Output git(const QString &folder, const QStringList &args) {
    QProcess process;
    QProcessEnvironment clean;
    clean.insert("PATH", "/usr/bin:/bin:/usr/sbin:/sbin");
    clean.insert("HOME", QDir::homePath());
    clean.insert("GIT_TERMINAL_PROMPT", "0");
    clean.insert("GIT_OPTIONAL_LOCKS", "0");
    clean.insert("LC_ALL", "C");
    process.setProcessEnvironment(clean);
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start("/usr/bin/git", QStringList{"-c", "core.hooksPath=/dev/null", "-c",
                                              "core.fsmonitor=false", "-C", folder} +
                                      args);
    if (!process.waitForFinished(60000)) {
        process.kill();
        process.waitForFinished(2000);
        return {false, {}};
    }
    return {process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0,
            process.readAllStandardOutput()};
}
QString line(const Output &output) {
    return output.ok ? QString::fromUtf8(output.text).trimmed() : QString();
}
Output unsaved(const QString &folder) {
    return git(folder, {"status", "--porcelain", "-z", "--untracked-files=all", "--", ".",
                        ":(exclude,glob)**/.DS_Store"});
}
bool named(const QString &id) {
    static const QRegularExpression safe("\\A[a-z0-9][a-z0-9-]{0,47}\\z");
    return safe.match(id).hasMatch();
}
bool open(int port) {
    QTcpServer server;
    return server.listen(QHostAddress::LocalHost, static_cast<quint16>(port));
}
QStringList entries(const QByteArray &text) {
    QStringList names;
    for (const auto &name : text.split('\0'))
        if (!name.isEmpty())
            names.append(QString::fromUtf8(name));
    return names;
}
}
Workspaces::Workspaces(const QString &folder) {
    if (QDir().mkpath(folder))
        root = QFileInfo(folder).canonicalFilePath();
}
int Workspaces::ports() const {
    std::set<int> used;
    for (const auto &id : QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        if (const auto space = find(id))
            used.insert(space->port);
    for (int port = firstPort; port < firstPort + 200 * portStep; port += portStep)
        if (!used.contains(port) && open(port))
            return port;
    return 0;
}
Refusal Workspaces::prepare(const QString &source, const QString &id, Space &made) const {
    if (root.isEmpty())
        return Refusal::failed;
    if (!named(id))
        return Refusal::badName;
    const auto origin = QFileInfo(source).canonicalFilePath();
    if (origin.isEmpty() || line(git(origin, {"rev-parse", "--show-toplevel"})) != origin)
        return Refusal::notRepository;
    const auto base = line(git(origin, {"rev-parse", "--verify", "HEAD^{commit}"}));
    if (base.isEmpty())
        return Refusal::notRepository;
    const auto status = unsaved(origin);
    if (!status.ok)
        return Refusal::failed;
    if (!status.text.isEmpty())
        return Refusal::unsaved;
    const auto home = root + "/" + id;
    const auto branch = "factory/" + id;
    if (QFileInfo::exists(home) ||
        git(origin, {"show-ref", "--verify", "--quiet", "refs/heads/" + branch}).ok)
        return Refusal::taken;
    const int port = ports();
    if (!port || !QDir().mkpath(home + "/data"))
        return Refusal::failed;
    const Space space{id, origin, home + "/tree", home + "/data", branch, base, port};
    QSaveFile note(home + "/space.json");
    const QJsonObject text{
        {"id", id}, {"source", origin}, {"branch", branch}, {"base", base}, {"port", port}};
    if (!note.open(QIODevice::WriteOnly) || note.write(QJsonDocument(text).toJson()) < 0 ||
        !note.commit())
        return Refusal::failed;
    if (!git(origin, {"worktree", "add", "--quiet", "-b", branch, space.tree, base}).ok) {
        QFile::remove(home + "/space.json");
        QDir(home).rmdir("data");
        QDir(root).rmdir(id);
        return Refusal::failed;
    }
    made = space;
    return Refusal::none;
}
std::optional<Space> Workspaces::find(const QString &id) const {
    if (root.isEmpty() || !named(id))
        return {};
    const auto home = root + "/" + id;
    QFile note(home + "/space.json");
    if (!note.open(QIODevice::ReadOnly))
        return {};
    const auto text = QJsonDocument::fromJson(note.read(1 << 16)).object();
    if (text["id"].toString() != id || text["branch"].toString() != "factory/" + id)
        return {};
    return Space{id,
                 text["source"].toString(),
                 home + "/tree",
                 home + "/data",
                 text["branch"].toString(),
                 text["base"].toString(),
                 text["port"].toInt()};
}
std::optional<QStringList> Workspaces::changed(const Space &space) const {
    if (find(space.id) != space)
        return {};
    const auto edited =
        git(space.tree, {"diff", "--name-only", "--no-renames", "--no-ext-diff", "-z", space.base});
    const auto added = git(space.tree, {"ls-files", "--others", "--exclude-standard", "-z"});
    if (!edited.ok || !added.ok)
        return {};
    auto names = entries(edited.text) + entries(added.text);
    names.sort();
    names.removeDuplicates();
    return names;
}
std::vector<Added> Workspaces::added(const Space &space, const QStringList &files) const {
    static const QRegularExpression hunk("\\A@@ -(\\d+)\\S* \\+(\\d+)");
    static const QRegularExpression secret("(password|secret)[^/]*\\.txt\\z",
                                           QRegularExpression::CaseInsensitiveOption);
    std::vector<Added> all;
    for (const auto &file : files) {
        const QFileInfo info(space.tree + "/" + file);
        Added entry{file, {}, !info.exists() && !info.isSymLink()};
        const auto diff =
            git(space.tree, {"--literal-pathspecs", "diff", "--unified=0", "--no-color", "--no-renames",
                             "--no-ext-diff", "--no-textconv", space.base, "--", file});
        const bool guarded = concealed(file) || secret.match(file).hasMatch();
        bool inside = false;
        int was = 0;
        int at = 0;
        for (const auto &raw : diff.text.split('\n')) {
            const auto text = QString::fromUtf8(raw);
            if (const auto start = hunk.match(text); start.hasMatch()) {
                inside = true;
                was = start.captured(1).toInt();
                at = start.captured(2).toInt();
            } else if (inside && text.startsWith('+')) {
                entry.lines.emplace_back(at++, text.mid(1));
            } else if (inside && text.startsWith('-')) {
                const int number = was++;
                if (guarded || entry.removed.size() >= shown || !leaks(" " + raw.mid(1), {}).isEmpty())
                    entry.partial = true;
                else
                    entry.removed.emplace_back(number, text.mid(1));
            }
        }
        all.push_back(std::move(entry));
    }
    return all;
}
QString Workspaces::fingerprint(const Space &space) const {
    const auto names = changed(space);
    if (!names)
        return {};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    const auto add = [&](const QByteArray &part) {
        hash.addData(QByteArray::number(part.size()) + ":");
        hash.addData(part);
    };
    add(space.base.toUtf8());
    for (const auto &name : *names) {
        const QFileInfo info(space.tree + "/" + name);
        add(name.toUtf8());
        if (info.isSymLink())
            add("link " + info.symLinkTarget().toUtf8());
        else if (!info.exists())
            add("gone");
        else {
            QFile file(info.filePath());
            QCryptographicHash content(QCryptographicHash::Sha256);
            if (!info.isFile() || !file.open(QIODevice::ReadOnly) || !content.addData(&file))
                return {};
            add((info.isExecutable() ? "program " : "file ") + content.result());
        }
    }
    return QString::fromLatin1(hash.result().toHex());
}
bool Workspaces::ours(const Space &space) const {
    if (find(space.id) != space || QFileInfo(space.tree).canonicalFilePath() != space.tree)
        return false;
    const auto listed = git(space.source, {"worktree", "list", "--porcelain", "-z"});
    return listed.ok && entries(listed.text).contains("worktree " + space.tree) &&
           line(git(space.tree, {"symbolic-ref", "HEAD"})) == "refs/heads/" + space.branch;
}
Refusal Workspaces::release(const Space &space) const {
    if (!ours(space))
        return Refusal::notOurs;
    const auto status =
        git(space.tree, {"status", "--porcelain", "-z", "--untracked-files=all", "--ignored"});
    if (!status.ok)
        return Refusal::failed;
    if (!status.text.isEmpty() ||
        !QDir(space.data).isEmpty(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
        return Refusal::leftovers;
    if (!git(space.source, {"worktree", "remove", space.tree}).ok)
        return Refusal::failed;
    const QDir home(root + "/" + space.id);
    return home.rmdir("data") && QFile::remove(home.filePath("space.json")) && QDir(root).rmdir(space.id)
               ? Refusal::none
               : Refusal::failed;
}
Refusal Workspaces::commit(const Space &space, const QString &message) const {
    if (!ours(space))
        return Refusal::notOurs;
    if (!git(space.tree, {"add", "--all"}).ok)
        return Refusal::failed;
    if (git(space.tree, {"diff", "--cached", "--quiet"}).ok)
        return Refusal::none;
    return git(space.tree, author + QStringList{"commit", "--quiet", "--no-verify", "-m", message}).ok
               ? Refusal::none
               : Refusal::failed;
}
Refusal Workspaces::combine(const QString &source, const QString &id, const std::vector<Space> &parts,
                            Space &made, QStringList &conflicts) const {
    conflicts.clear();
    for (const auto &part : parts) {
        if (!ours(part) || part.source != QFileInfo(source).canonicalFilePath())
            return Refusal::notOurs;
        const auto status = git(part.tree, {"status", "--porcelain", "-z", "--untracked-files=all"});
        if (!status.ok || !status.text.isEmpty())
            return Refusal::unsaved;
    }
    Space space;
    if (const auto refusal = prepare(source, id, space); refusal != Refusal::none)
        return refusal;
    for (const auto &part : parts) {
        if (git(space.tree, author + QStringList{"merge", "--quiet", "--no-ff", "--no-verify", "-m",
                                                 "Combine " + part.id, part.branch})
                .ok)
            continue;
        const auto clash = git(space.tree, {"diff", "--name-only", "--diff-filter=U", "-z"});
        conflicts = entries(clash.text);
        git(space.tree, {"merge", "--abort"});
        git(space.tree, {"reset", "--quiet", "--hard", space.base});
        if (release(space) == Refusal::none)
            git(space.source, {"branch", "--quiet", "-d", space.branch});
        return conflicts.isEmpty() ? Refusal::failed : Refusal::conflict;
    }
    made = space;
    return Refusal::none;
}
Refusal Workspaces::accept(const Space &space) const {
    if (!ours(space))
        return Refusal::notOurs;
    if (line(git(space.source, {"rev-parse", "HEAD"})) != space.base)
        return Refusal::moved;
    for (const auto &folder : {space.source, space.tree}) {
        const auto status = unsaved(folder);
        if (!status.ok || !status.text.isEmpty())
            return Refusal::unsaved;
    }
    return git(space.source, {"merge", "--quiet", "--ff-only", space.branch}).ok ? Refusal::none
                                                                                 : Refusal::failed;
}
QString Workspaces::tip(const Space &space) const {
    if (!ours(space))
        return {};
    const auto status = git(space.tree, {"status", "--porcelain", "-z", "--untracked-files=all"});
    return status.ok && status.text.isEmpty() ? line(git(space.tree, {"rev-parse", "HEAD^{commit}"}))
                                              : QString();
}
bool Workspaces::peek(const QString &source, const QString &target) {
    return git(source, {"clone", "--quiet", "--depth", "1", "--no-tags",
                        "--template=", "file://" + source, target})
        .ok;
}
bool Workspaces::sample(const QString &folder, const QString &file, const QByteArray &text) {
    if (QFileInfo::exists(folder + "/.git"))
        return git(folder, {"rev-parse", "--verify", "HEAD"}).ok;
    if (!QDir().mkpath(folder) || !QDir(folder).isEmpty() ||
        !git(folder, {"init", "--quiet", "--initial-branch", "main"}).ok)
        return false;
    QFile first(folder + "/" + file);
    if (!first.open(QIODevice::WriteOnly) || first.write(text) != text.size() || !first.flush())
        return false;
    return git(folder, {"add", "--all"}).ok &&
           git(folder, author + QStringList{"commit", "--quiet", "--no-verify", "-m", "Start"}).ok;
}
}
