#include "workspace.hpp"
#include "guide.hpp"
#include "secrets.hpp"
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStringDecoder>
#include <QTcpServer>
#include <map>
#include <set>
namespace live {
namespace {
constexpr int firstPort = 41000;
constexpr int portStep = 10;
constexpr size_t shown = 400;
constexpr size_t longest = 1500;
constexpr qsizetype widest = 400;
constexpr qsizetype mostPages = 100;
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
QString defines(const QString &line) {
    static const QRegularExpression named(
        "\\b(?:function\\*?|def|class|func|fn|interface|type|enum|struct|trait|module)\\s+(?:self\\.)?"
        "([A-Za-z_$][\\w$]*)");
    static const QRegularExpression held(
        "\\A\\s*(?:export\\s+)?(?:const|let|var|static)\\s+([A-Za-z_$][\\w$]*)\\s*[:=]");
    static const QRegularExpression given(
        "\\A(?:module\\.)?(?:exports\\.)?([A-Za-z_$][\\w$]*)\\s*=[^=]");
    static const QRegularExpression method(
        "\\A\\s*(?:[\\w:<>*&,~]+\\s+)*?([A-Za-z_$][\\w$]*)\\s*\\([^;]*\\)"
        "[^;=]*\\{");
    static const QStringList common{"if",     "for",         "while",   "switch",   "catch",
                                    "return", "function",    "main",    "init",     "test",
                                    "index",  "constructor", "exports", "module",   "with",
                                    "else",   "elif",        "it",      "describe", "new"};
    for (const auto *pattern : {&named, &held, &given, &method})
        if (const auto match = pattern->match(line); match.hasMatch()) {
            const auto name = match.captured(1);
            return name.size() < 3 || common.contains(name) ? QString() : name;
        }
    return {};
}
std::vector<Added> Workspaces::added(const Space &space, const QStringList &files) const {
    static const QRegularExpression hunk("\\A@@ -(\\d+)\\S* \\+(\\d+)\\S* @@ ?(.*)");
    static const QRegularExpression secret("(password|secret)[^/]*\\.txt\\z",
                                           QRegularExpression::CaseInsensitiveOption);
    std::vector<Added> all;
    for (const auto &file : files) {
        const QFileInfo info(space.tree + "/" + file);
        Added entry{file, {}, !info.exists() && !info.isSymLink()};
        const auto diff =
            git(space.tree, {"--literal-pathspecs", "diff", "--unified=0", "--no-color", "--no-renames",
                             "--no-ext-diff", "--no-textconv", space.base, "--", file});
        const auto touch = [&](const QString &text) {
            const auto name = defines(text);
            if (!name.isEmpty() && !entry.touched.contains(name))
                entry.touched.append(name);
        };
        const bool guarded = concealed(file) || secret.match(file).hasMatch();
        bool inside = false;
        QString around;
        int was = 0;
        int at = 0;
        for (const auto &raw : diff.text.split('\n')) {
            const auto text = QString::fromUtf8(raw);
            if (const auto start = hunk.match(text); start.hasMatch()) {
                inside = true;
                was = start.captured(1).toInt();
                at = start.captured(2).toInt();
                around = start.captured(3);
            } else if (inside && text.startsWith('+')) {
                entry.lines.emplace_back(at++, text.mid(1));
            } else if (inside && text.startsWith('-')) {
                const int number = was++;
                touch(std::exchange(around, {}));
                touch(text.mid(1));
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
std::optional<std::vector<Page>> Workspaces::pages(const QString &folder, const QString &range) const {
    static const QRegularExpression hunk("\\A@@ -(\\d+)\\S* \\+(\\d+)\\S* @@");
    const QStringList plainly{"--no-color", "--no-renames", "--no-ext-diff", "--no-textconv"};
    if (range.isEmpty() || range.startsWith('-'))
        return {};
    const auto edited =
        git(folder, QStringList{"diff", "--name-only", "-z"} + plainly + QStringList{range, "--"});
    if (!edited.ok)
        return {};
    auto names = entries(edited.text);
    QStringList fresh;
    if (!range.contains("..")) {
        const auto others = git(folder, {"ls-files", "--others", "--exclude-standard", "-z"});
        if (!others.ok)
            return {};
        fresh = entries(others.text);
        names += fresh;
    }
    names.sort();
    names.removeDuplicates();
    std::vector<Page> all;
    for (const auto &name : names.first(qMin(names.size(), mostPages))) {
        Page page{name};
        page.guarded = concealed(name);
        const auto put = [&](char kind, int was, int now, const QByteArray &raw) {
            page.added += kind == '+';
            page.removed += kind == '-';
            if (page.guarded)
                return;
            if (page.lines.size() >= longest) {
                page.cut = true;
                return;
            }
            const auto text = QString::fromUtf8(raw);
            page.lines.push_back({kind, was, now,
                                  !leaks(" " + raw, {}).isEmpty()
                                      ? QString("Hidden, it looks like a key.")
                                      : text.left(widest)});
        };
        if (fresh.contains(name)) {
            page.made = true;
            const QFileInfo info(folder + "/" + name);
            QFile file(info.filePath());
            const bool readable = info.isFile() && !info.isSymLink() && file.open(QIODevice::ReadOnly);
            const auto text = readable ? file.read(1 << 20) : QByteArray();
            page.cut = readable && !file.atEnd();
            page.unreadable = !readable || text.contains('\0');
            if (!page.unreadable && !text.isEmpty()) {
                auto rows = text.split('\n');
                if (rows.last().isEmpty())
                    rows.removeLast();
                for (int at = 0; const auto &row : rows)
                    put('+', 0, ++at, row);
            }
            all.push_back(std::move(page));
            continue;
        }
        const auto diff = git(folder, QStringList{"--literal-pathspecs", "diff", "--unified=3"} +
                                          plainly + QStringList{range, "--", name});
        if (!diff.ok)
            return {};
        bool inside = false;
        int was = 0;
        int now = 0;
        for (const auto &raw : diff.text.split('\n')) {
            if (const auto start = hunk.match(QString::fromUtf8(raw)); start.hasMatch()) {
                if (inside)
                    put('~', 0, 0, {});
                inside = true;
                was = start.captured(1).toInt();
                now = start.captured(2).toInt();
            } else if (!inside) {
                page.made |= raw.startsWith("new file");
                page.gone |= raw.startsWith("deleted file");
                page.unreadable |= raw.startsWith("Binary files");
            } else if (raw.startsWith('+'))
                put('+', 0, now++, raw.mid(1));
            else if (raw.startsWith('-'))
                put('-', was++, 0, raw.mid(1));
            else if (raw.startsWith(' '))
                put(' ', was++, now++, raw.mid(1));
        }
        all.push_back(std::move(page));
    }
    return all;
}
std::vector<Use> Workspaces::uses(const Space &space, const std::vector<Added> &change) const {
    QStringList names;
    for (const auto &file : change)
        if (!concealed(file.file))
            names += file.touched;
    names.removeDuplicates();
    std::vector<Use> all;
    for (const auto &name : names.mid(0, 20)) {
        const auto found =
            git(space.tree, {"--literal-pathspecs", "grep", "-nIwFz", "--no-color", "-e", name});
        size_t mine = 0;
        for (const auto &raw : found.text.split('\n')) {
            const auto parts = raw.split('\0');
            if (parts.size() != 3 || mine == 6 || all.size() == 40)
                continue;
            const Use use{name, QString::fromUtf8(parts[0]), parts[1].toInt(),
                          QString::fromUtf8(parts[2]).trimmed()};
            const auto changed = std::ranges::find(change, use.file, &Added::file);
            const bool seen =
                changed != change.end() && std::ranges::any_of(changed->lines, [&](const auto &line) {
                    return line.first == use.line;
                });
            const bool told = std::ranges::any_of(
                all, [&](const Use &one) { return one.file == use.file && one.line == use.line; });
            if (seen || told || use.text.size() > 300 || defines(use.text) == name ||
                concealed(use.file) || !leaks(" " + parts[2], {}).isEmpty())
                continue;
            all.push_back(use);
            ++mine;
        }
    }
    return all;
}
std::vector<std::pair<QString, QString>> Workspaces::around(const Space &space,
                                                            const std::vector<Added> &change,
                                                            const std::vector<Use> &uses) const {
    constexpr qsizetype largest = 40000;
    qsizetype left = 120000;
    std::vector<std::pair<QString, QString>> all;
    const auto add = [&](const QString &name) {
        const QFileInfo info(space.tree + "/" + name);
        if (concealed(name) || !info.isFile() || info.isSymLink() || info.size() > qMin(largest, left) ||
            std::ranges::find(all, name, &std::pair<QString, QString>::first) != all.end())
            return;
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly))
            return;
        const auto bytes = file.readAll();
        QStringDecoder decoder(QStringDecoder::Utf8);
        const QString text = decoder(bytes);
        if (bytes.isEmpty() || bytes.contains('\0') || decoder.hasError() ||
            !leaks(" " + QByteArray(bytes).replace("\n", "\n "), {}).isEmpty())
            return;
        left -= bytes.size();
        all.emplace_back(name, text);
    };
    for (const auto &one : change)
        if (!one.deleted && !one.partial)
            add(one.file);
    QString said;
    for (const auto &[name, text] : all)
        said += text;
    for (const auto &use : uses)
        add(use.file);
    for (const auto &raw : git(space.tree, {"ls-files", "-z"}).text.split('\0')) {
        const auto name = QString::fromUtf8(raw);
        if (const auto last = name.section('/', -1); last.contains('.') && said.contains(last))
            add(name);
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
Refusal Workspaces::renew(const QString &source, const QString &id, const QString &work,
                          const QString &base, Space &made, QStringList &conflicts) const {
    conflicts.clear();
    const auto latest = line(git(source, {"rev-parse", "--verify", "--quiet", base + "^{commit}"}));
    if (latest.isEmpty() || line(git(source, {"rev-parse", "HEAD"})) != latest)
        return Refusal::moved;
    Space space;
    if (const auto refusal = prepare(source, id, space); refusal != Refusal::none)
        return refusal;
    if (git(space.tree, author + QStringList{"merge", "--quiet", "--no-ff", "--no-verify", "-m",
                                             "Bring up to date", work})
            .ok) {
        made = space;
        return Refusal::none;
    }
    conflicts = entries(git(space.tree, {"diff", "--name-only", "--diff-filter=U", "-z"}).text);
    git(space.tree, {"merge", "--abort"});
    git(space.tree, {"reset", "--quiet", "--hard", space.base});
    if (release(space) == Refusal::none)
        git(space.source, {"branch", "--quiet", "-d", space.branch});
    return conflicts.isEmpty() ? Refusal::failed : Refusal::conflict;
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
bool Workspaces::pin(const QString &source, const QString &commit, const QString &name) const {
    return git(source, {"update-ref", "refs/factory/" + name, commit}).ok;
}
bool Workspaces::unpin(const QString &source, const QString &name) const {
    return git(source, {"update-ref", "-d", "refs/factory/" + name}).ok;
}
QString Workspaces::pinned(const QString &source, const QString &name) const {
    return line(git(source, {"rev-parse", "--verify", "--quiet", "refs/factory/" + name + "^{commit}"}));
}
QStringList Workspaces::brought(const QString &source, const QString &commit,
                                const QString &sent) const {
    const auto between = [&](const QString &from, const QString &to) {
        const auto listed =
            git(source, {"diff", "--name-only", "--no-renames", "--no-ext-diff", "-z", from, to});
        return listed.ok ? entries(listed.text) : QStringList{};
    };
    const auto before = line(git(source, {"rev-parse", "--verify", "--quiet", commit + "^1"}));
    const auto shared = before.isEmpty() ? QString() : line(git(source, {"merge-base", before, sent}));
    if (shared.isEmpty())
        return {};
    const auto files = between(before, commit);
    const auto wanted = between(shared, sent);
    return std::ranges::all_of(wanted, [&](const QString &file) { return files.contains(file); })
               ? files
               : QStringList{};
}
Refusal Workspaces::reversible(const QString &source, const QString &commit) const {
    const auto status = unsaved(source);
    if (!status.ok)
        return Refusal::failed;
    if (!status.text.isEmpty())
        return Refusal::unsaved;
    if (!git(source, {"merge-base", "--is-ancestor", commit, "HEAD"}).ok)
        return Refusal::moved;
    return git(source, {"merge-tree", "--write-tree", "--no-messages", "--merge-base=" + commit, "HEAD",
                        commit + "^1"})
                   .ok
               ? Refusal::none
               : Refusal::conflict;
}
bool Workspaces::gone(const QString &source, const QStringList &files) const {
    return !files.isEmpty() && std::ranges::none_of(files, [&](const QString &file) {
        return QFileInfo::exists(source + "/" + file) ||
               line(git(source, {"rev-list", "-1", "HEAD", "--", ":(literal)" + file})).isEmpty();
    });
}
QString Workspaces::parent(const Space &space) const {
    return line(git(space.source, {"rev-parse", "--verify", "--quiet", space.base + "^1^{commit}"}));
}
bool Workspaces::same(const QString &source, const QString &one, const QString &other) const {
    const auto tree = line(git(source, {"rev-parse", "--verify", "--quiet", one + "^{tree}"}));
    return !tree.isEmpty() &&
           tree == line(git(source, {"rev-parse", "--verify", "--quiet", other + "^{tree}"}));
}
bool Workspaces::restored(const QString &source, const QString &commit, const QString &now) const {
    const auto differ = [&](const QStringList &only) {
        return git(source, QStringList{"diff", "--name-only", "--no-renames", "--no-ext-diff", "-z"} +
                               only + QStringList{commit + "^1", now});
    };
    const auto all = differ({});
    const auto fresh = differ({"--diff-filter=A"});
    return all.ok && fresh.ok && all.text == fresh.text &&
           std::ranges::all_of(entries(all.text), describes);
}
Refusal Workspaces::reverse(const Space &space, const QString &commit) const {
    if (!ours(space))
        return Refusal::notOurs;
    const bool joined = git(space.tree, {"rev-parse", "--verify", "--quiet", commit + "^2"}).ok;
    if (git(space.tree, author + QStringList{"revert", "--no-edit"} +
                            (joined ? QStringList{"-m", "1"} : QStringList{}) + QStringList{commit})
            .ok)
        return Refusal::none;
    git(space.tree, {"revert", "--abort"});
    return Refusal::conflict;
}
QStringList Workspaces::touched(const QString &source, const QString &commit) const {
    const auto shared = line(git(source, {"merge-base", "HEAD", commit}));
    if (shared.isEmpty())
        return {};
    const auto listed = git(source, {"diff", "--name-only", "--no-renames", "--no-ext-diff", "-z",
                                     shared, shared == commit ? "HEAD" : commit});
    return listed.ok ? entries(listed.text) : QStringList{};
}
QStringList Workspaces::top(const QString &source) const {
    const auto listed = git(source, {"ls-tree", "--name-only", "-z", "HEAD"});
    return listed.ok ? entries(listed.text) : QStringList{};
}
QString Workspaces::tip(const Space &space) const {
    if (!ours(space))
        return {};
    const auto status = git(space.tree, {"status", "--porcelain", "-z", "--untracked-files=all"});
    return status.ok && status.text.isEmpty() ? line(git(space.tree, {"rev-parse", "HEAD^{commit}"}))
                                              : QString();
}
std::optional<std::vector<Copy>> Workspaces::copies(const QString &source,
                                                    const std::function<bool(QString)> &wanted) const {
    const auto origin = QFileInfo(source).canonicalFilePath();
    if (root.isEmpty() || origin.isEmpty() ||
        line(git(origin, {"rev-parse", "--verify", "HEAD^{commit}"})).isEmpty())
        return {};
    const auto refs = [&](const QStringList &more) {
        return git(origin, QStringList{"for-each-ref", "--format=%(objectname) %(refname:lstrip=3)"} +
                               more + QStringList{"refs/heads/factory/"});
    };
    const auto current = line(git(origin, {"symbolic-ref", "--quiet", "HEAD"}));
    const bool steady = !current.isEmpty() && !current.startsWith("refs/heads/factory/");
    const auto known = refs({});
    if (!known.ok)
        return {};
    std::set<QString> reached;
    if (steady)
        for (const auto &row : refs({"--merged=HEAD"}).text.split('\n'))
            reached.insert(QString::fromUtf8(row).section(' ', 1));
    std::map<QString, QString> tips;
    QStringList others{"^HEAD"};
    for (const auto &row : known.text.split('\n')) {
        const auto name = QString::fromUtf8(row).section(' ', 1);
        if (!named(name))
            continue;
        tips[name] = QString::fromUtf8(row).section(' ', 0, 0);
        if (!name.startsWith("together-"))
            others.append("^" + tips[name]);
    }
    std::set<QString> names;
    for (const auto &[name, tip] : tips)
        names.insert(name);
    for (const auto &name : QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        if (const auto space = find(name); space && space->source == origin)
            names.insert(name);
    std::vector<Copy> all;
    for (const auto &name : names) {
        if (!wanted(name))
            continue;
        Copy copy{name, tips.contains(name) ? tips.at(name) : QString(), {}, {}};
        copy.kept = copy.tip.isEmpty() || reached.contains(name);
        if (!copy.kept && steady && name.startsWith("together-")) {
            const auto own =
                git(origin, QStringList{"rev-list", "--count", "--no-merges", copy.tip} + others);
            copy.kept = line(own) == "0";
        }
        if (!copy.kept)
            copy.files = entries(git(origin, {"diff", "--name-only", "--no-renames", "--no-ext-diff",
                                              "-z", "HEAD..." + copy.tip})
                                     .text);
        QByteArray state = copy.tip.toUtf8();
        if (const auto space = find(name); space && space->source == origin) {
            copy.folder = true;
            copy.tree = space->tree;
            const auto status = git(space->tree, {"status", "--porcelain", "-z", "--no-renames",
                                                  "--untracked-files=all", "--ignored=matching"});
            copy.stuck = copy.tip.isEmpty() || !ours(*space) || !status.ok ||
                         QFileInfo(space->data).canonicalFilePath() != space->data;
            for (const auto &entry : entries(status.text)) {
                const auto file = entry.mid(3);
                if (file != ".DS_Store" && !file.endsWith("/.DS_Store"))
                    (entry.startsWith("!!") ? copy.extras : copy.unsaved).append(file);
            }
            if (!copy.stuck)
                copy.extras += QDir(space->data)
                                   .entryList(QDir::AllEntries | QDir::Hidden | QDir::System |
                                              QDir::NoDotAndDotDot);
            state += '\0' + status.text + copy.extras.join('/').toUtf8();
            QDirIterator walk(root + "/" + name,
                              QDir::Files | QDir::Hidden | QDir::System | QDir::NoSymLinks,
                              QDirIterator::Subdirectories);
            while (walk.hasNext())
                copy.bytes += walk.nextFileInfo().size();
        }
        copy.seal = QString::fromLatin1(
            QCryptographicHash::hash(state, QCryptographicHash::Sha256).toHex().left(32));
        all.push_back(std::move(copy));
    }
    return all;
}
Refusal Workspaces::purge(const QString &source, const Copy &copy) const {
    const auto found = copies(source, [&](const QString &id) { return id == copy.id; });
    if (!found)
        return Refusal::failed;
    const auto &now = *found;
    if (now.size() != 1 || now[0].seal != copy.seal || now[0].kept != copy.kept)
        return Refusal::moved;
    if (now[0].stuck)
        return Refusal::notOurs;
    if (now[0].folder) {
        const auto space = find(copy.id);
        if (!space || !git(space->source, {"worktree", "remove", "--force", space->tree}).ok)
            return Refusal::failed;
        const QDir home(root + "/" + space->id);
        if (!QDir(space->data).removeRecursively() || !QFile::remove(home.filePath("space.json")))
            return Refusal::failed;
        QFile::remove(home.filePath(".DS_Store"));
        if (!QDir(root).rmdir(space->id))
            return Refusal::failed;
    }
    const auto origin = QFileInfo(source).canonicalFilePath();
    return copy.tip.isEmpty() || git(origin, {"branch", "--quiet", "-D", "factory/" + copy.id}).ok
               ? Refusal::none
               : Refusal::failed;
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
