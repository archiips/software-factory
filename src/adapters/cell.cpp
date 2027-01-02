#include "cell.hpp"
#include "secrets.hpp"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QTemporaryDir>
#include <QThread>
#include <csignal>
#include <dlfcn.h>
#include <libproc.h>
#include <set>
#include <sys/proc.h>
#include <sys/resource.h>
#include <unistd.h>
namespace live {
namespace {
constexpr qsizetype kept = 256 * 1024;
const QString tools = "/Library/Developer/CommandLineTools";
const QString search = "/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin";
struct Said {
    bool ok = false;
    QByteArray text;
};
Said ask(const QString &program, const QStringList &args, const QStringList &extra = {}) {
    QProcess process;
    QProcessEnvironment clean;
    clean.insert("PATH", "/usr/bin:/bin:/usr/sbin:/sbin");
    clean.insert("HOME", QDir::homePath());
    clean.insert("GIT_TERMINAL_PROMPT", "0");
    for (const auto &pair : extra)
        clean.insert(pair.section('=', 0, 0), pair.section('=', 1));
    process.setProcessEnvironment(clean);
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start(program, args);
    if (!process.waitForFinished(120000)) {
        process.kill();
        process.waitForFinished(2000);
        return {};
    }
    return {process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0,
            process.readAllStandardOutput()};
}
Said git(const QString &folder, const QStringList &args, const QStringList &extra = {}) {
    return ask(
        "/usr/bin/git",
        QStringList{"-c", "core.hooksPath=/dev/null", "-c", "core.fsmonitor=false", "-C", folder} + args,
        extra);
}
std::vector<pid_t> everyone() {
    std::vector<pid_t> pids(16384);
    const int bytes = ::proc_listpids(PROC_UID_ONLY, ::getuid(), pids.data(),
                                      static_cast<int>(pids.size() * sizeof(pid_t)));
    pids.resize(static_cast<size_t>(qMax(0, bytes)) / sizeof(pid_t));
    return pids;
}
std::set<int> taken() {
    std::set<int> ports;
    for (const auto &row : ask("/usr/sbin/netstat", {"-anp", "tcp"}).text.split('\n'))
        if (const auto cells = QString::fromUtf8(row).simplified().split(' ');
            cells.size() > 5 && cells[5] == "LISTEN")
            ports.insert(cells[3].section('.', -1).toInt());
    ports.erase(0);
    return ports;
}
bool alive(pid_t pid, qint64 since) {
    proc_bsdinfo about{};
    return ::proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &about, sizeof about) == sizeof about &&
           about.pbi_status != SZOMB && static_cast<qint64>(about.pbi_start_tvsec) >= since;
}
std::vector<qint64> fenced(const QString &data) {
    using Check = int (*)(pid_t, const char *, int, ...);
    static const auto check = reinterpret_cast<Check>(::dlsym(RTLD_DEFAULT, "sandbox_check"));
    std::vector<qint64> all;
    if (!check)
        return all;
    constexpr int quietly = 1 | 0x40000000;
    const QFileInfo room(QFileInfo(data).path());
    if (!room.birthTime().isValid())
        return all;
    const auto since = room.birthTime().toSecsSinceEpoch();
    const auto mine = data.toUtf8();
    const auto around = room.filePath().toUtf8();
    const auto other = QDir::homePath().toUtf8();
    for (const auto pid : everyone())
        if (pid > 1 && check(pid, nullptr, 0) == 1 &&
            check(pid, "file-write-data", quietly, mine.constData()) == 0 &&
            check(pid, "file-write-data", quietly, around.constData()) == 1 &&
            check(pid, "file-read-data", quietly, other.constData()) == 1 && alive(pid, since))
            all.push_back(pid);
    return all;
}
void clear(const QString &data) {
    for (int round = 0; round < 100; ++round) {
        const auto left = fenced(data);
        for (const auto pid : left)
            ::kill(static_cast<pid_t>(pid), SIGKILL);
        if (left.empty())
            return;
        ::usleep(5000);
    }
}
bool owned(pid_t pid, const QFileInfo &room) {
    proc_bsdinfo about{};
    return ::proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &about, sizeof about) == sizeof about &&
           static_cast<qint64>(about.pbi_start_tvsec) <= room.birthTime().toSecsSinceEpoch() + 1;
}
QByteArray rules(bool online) {
    QByteArray text = R"sb((version 1)
(deny default)
(allow process-fork process-exec)
(allow process-info* (target same-sandbox))
(allow signal (target same-sandbox))
(allow sysctl-read ipc-posix-sem ipc-posix-shm pseudo-tty file-read-metadata)
(allow mach-lookup (global-name "com.apple.system.opendirectoryd.libinfo") (global-name "com.apple.system.logger") (global-name "com.apple.logd") (global-name "com.apple.system.notification_center"))
(allow file-ioctl (literal "/dev/ptmx") (regex #"^/dev/ttys[0-9]+$"))
(allow file-read* (literal "/") (literal "/dev/null") (literal "/dev/zero") (literal "/dev/random") (literal "/dev/urandom") (literal "/dev/ptmx") (regex #"^/dev/ttys[0-9]+$") (subpath "/dev/fd")
 (subpath "/usr") (subpath "/bin") (subpath "/sbin") (subpath "/System") (subpath "/opt/homebrew") (subpath "/Library/Developer") (subpath "/Library/Apple") (subpath "/Library/Frameworks")
 (literal "/private/etc/hosts") (literal "/private/etc/passwd") (literal "/private/etc/localtime") (literal "/private/etc/shells") (literal "/private/etc/protocols") (literal "/private/etc/services") (literal "/private/etc/apache2/mime.types") (literal "/private/etc/gitconfig") (literal "/private/etc/paths") (subpath "/private/etc/paths.d") (subpath "/private/etc/ssl")
 (subpath "/private/var/db/timezone") (subpath "/private/var/db/dyld") (literal "/private/var/select/sh"))
(allow file-write-data (literal "/dev/null") (literal "/dev/zero") (literal "/dev/ptmx") (regex #"^/dev/ttys[0-9]+$") (subpath "/dev/fd"))
(allow file-read* file-write* (subpath (param "TREE")) (subpath (param "DATA")))
(deny file-read* file-write* (regex #"/\.env($|\.)") (regex #"/(id_rsa|id_ed25519|\.netrc|\.npmrc|\.pypirc)$") (regex #"^/(opt/homebrew|usr/local)/(etc|var)/"))
(allow file-read* (regex #"^/(opt/homebrew|usr/local)/etc/(openssl|ca-certificates|gitconfig$)"))
(allow system-socket (socket-domain AF_UNIX))
(allow network* (subpath (param "DATA")))
(allow network-bind network-inbound (local ip "localhost:*"))
(allow network-outbound (remote ip "localhost:*"))
)sb";
    if (online)
        text += "(allow network-outbound (remote tcp \"*:443\") (literal "
                "\"/private/var/run/mDNSResponder\"))\n";
    for (const int port : taken())
        text += "(deny network-outbound (remote ip \"localhost:" + QByteArray::number(port) + "\"))\n";
    return text;
}
int found(const QString &text, const QString &pattern) {
    const QRegularExpression search(pattern, QRegularExpression::MultilineOption);
    int sum = -1;
    for (auto all = search.globalMatch(text); all.hasNext();)
        sum = qMax(sum, 0) + all.next().captured(1).toInt();
    return sum;
}
}
Outcome readTests(const QString &output, int code) {
    static const QRegularExpression color("\x1b\\[[0-9;?]*[A-Za-z]");
    const auto text = QString(output).remove(color).replace('\r', '\n');
    Outcome read;
    auto lines = text.trimmed().split('\n');
    read.tail = hush(lines.mid(qMax(0, int(lines.size()) - 40)).join('\n')).right(4000);
    static const QStringList counts{
        "^# tests (\\d+)$",
        "^\\S* ?tests (\\d+)$",
        "^Tests:.*?(\\d+) total",
        "^\\s*Tests\\s.*\\((\\d+)\\)$",
        "^=* ?(?:.*, )?(\\d+) passed",
        "^\\s*(\\d+) passing",
        "^Ran (\\d+) tests? in",
        "^100% tests passed, 0 tests failed out of (\\d+)",
    };
    for (const auto &pattern : counts)
        if (const int count = found(text, pattern); count >= 0) {
            read.count = count;
            break;
        }
    static const QRegularExpression empty(
        "no tests? (?:were )?(?:found|ran|specified)|No test files found|collected 0 items",
        QRegularExpression::CaseInsensitiveOption);
    if (read.count == 0 || (read.count < 0 && empty.match(text).hasMatch()))
        read.how = Ran::nothing;
    else if (code != 0)
        read.how = Ran::failed;
    else
        read.how = read.count > 0 ? Ran::passed : Ran::unseen;
    return read;
}
QByteArray committed(const QString &folder, const QString &commit, const QString &file) {
    return git(folder, {"show", commit + ":" + file}).text;
}
QStringList listed(const QString &folder, const QString &commit, const QString &place) {
    const auto all = git(folder, {"ls-tree", "-r", "-z", "--name-only", commit, "--", place}).text;
    return QString::fromUtf8(all).split(QChar(0), Qt::SkipEmptyParts);
}
int freePort(int wanted) {
    const auto busy = taken();
    if (wanted)
        return busy.contains(wanted) ? 0 : wanted;
    for (int round = 0; round < 100; ++round)
        if (const int port = QRandomGenerator::global()->bounded(20000, 49000); !busy.contains(port))
            return port;
    return 0;
}
std::optional<Command> testCommand(const QString &folder, const QString &commit, const QString &kind,
                                   const QString &target) {
    const auto file = [&](const QString &name) { return git(folder, {"show", commit + ":" + name}); };
    if (kind == "npm") {
        const auto scripts =
            QJsonDocument::fromJson(file("package.json").text).object()["scripts"].toObject();
        if (!scripts[target].isString())
            return {};
        static const QRegularExpression more(
            "\\b(?:npm|yarn|pnpm)\\s+(?:run(?:-script)?\\s+)?(?:-\\S+\\s+)*([\\w:.-]+)");
        QStringList wanted{target};
        QStringList steps;
        for (qsizetype at = 0; at < wanted.size(); ++at)
            for (const auto &name : {"pre" + wanted[at], wanted[at], "post" + wanted[at]}) {
                const auto text = scripts[name].toString();
                if (text.isEmpty())
                    continue;
                steps.append(name + ": " + text);
                for (auto all = more.globalMatch(text); all.hasNext();)
                    if (const auto next = all.next().captured(1); !wanted.contains(next))
                        wanted.append(next);
            }
        return Command{kind, target, "npm run " + target, steps.join("\n")};
    }
    if (kind == "pytest")
        return Command{kind, target, "pytest", "pytest"};
    if (kind == "make") {
        const auto text = file("Makefile");
        return text.ok
                   ? std::optional(Command{kind, target, "make " + target, QString::fromUtf8(text.text)})
                   : std::nullopt;
    }
    return {};
}
QString roomName(const QString &kind) {
    return "/private/tmp/sf-" + kind + "-" + QString::number(::getpid()) + "-XXXXXX";
}
void clearRooms() {
    static const QRegularExpression named("\\Asf-(run|web)-(\\d+)-\\w{6}\\z");
    for (const auto &room :
         QDir("/private/tmp").entryInfoList({"sf-*"}, QDir::Dirs | QDir::NoSymLinks)) {
        const auto name = named.match(room.fileName());
        if (!name.hasMatch() || room.ownerId() != ::getuid() || owned(name.captured(2).toInt(), room))
            continue;
        if (name.captured(1) == "run")
            clear(room.filePath() + "/data");
        QProcess::startDetached("/bin/rm", {"-rf", room.filePath()});
    }
}
struct Cell::Room {
    QTemporaryDir dir{roomName("run")};
    QByteArray fence;
    bool filled = false;
    Room() {
        dir.setAutoRemove(false);
    }
    ~Room() {
        if (dir.isValid())
            QProcess::startDetached("/bin/rm", {"-rf", dir.path()});
    }
    Q_DISABLE_COPY_MOVE(Room)
    QString path(const QString &name) const {
        return dir.path() + "/" + name;
    }
    bool place(const Outing &, const QString &commit, const QStringList &files) const;
    void fill(const Outing &);
};
bool Cell::Room::place(const Outing &order, const QString &commit, const QStringList &files) const {
    const QStringList index{"GIT_INDEX_FILE=" + path("index")};
    const auto into = "--prefix=" + path("tree") + "/";
    return git(order.folder, {"read-tree", commit}, index).ok &&
           git(order.folder,
               files.isEmpty() ? QStringList{"checkout-index", "--all", into}
                               : QStringList{"checkout-index", "--force", into, "--"} + files,
               index)
               .ok;
}
void Cell::Room::fill(const Outing &order) {
    for (const auto &name : {"tree", "data/home", "data/tmp"})
        if (!dir.isValid() || !QDir().mkpath(path(name)))
            return;
    if (!order.list.empty()) {
        for (const auto &[name, text] : order.list)
            if (QFile file(path("tree/") + name);
                !file.open(QIODevice::WriteOnly) || file.write(text) != text.size())
                return;
    } else if (!place(order, order.commit, {}) ||
               (!order.overlay.isEmpty() && !place(order, order.later, order.overlay)))
        return;
    for (const auto &name : {"node_modules", ".venv", "venv"}) {
        const QFileInfo ready(order.installed + "/" + name);
        const QFileInfo there(path("tree/") + name);
        if (!order.installed.isEmpty() && ready.isDir() && !ready.isSymLink() && !there.exists() &&
            !there.isSymLink())
            ask("/bin/cp", {"-cR", ready.filePath(), there.filePath()});
    }
    fence = rules(!order.keep.isEmpty());
    filled = true;
}
Cell::Cell(QObject *parent) : QObject(parent) {
    timeout.setSingleShot(true);
    gauge.setInterval(500);
    connect(&timeout, &QTimer::timeout, this, [this] { quit(Ran::late); });
    connect(&gauge, &QTimer::timeout, this, [this] {
        const auto left = QStorageInfo("/private/tmp").bytesAvailable();
        if (roomy - left > limits.space || left < (1LL << 30))
            quit(Ran::full);
    });
    process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&process, &QProcess::started, this, [this] {
        family = process.processId();
        guard.start("/bin/sh", {"-c", "read -r gone; kill -9 -- \"-$0\"", QString::number(family)});
    });
    connect(&process, &QProcess::readyRead, this, [this] {
        output += process.readAll();
        if (output.size() > 2 * kept)
            output = output.right(kept);
    });
    connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        output += process.readAll();
        whole = hush(QString::fromUtf8(output).remove(path("tree") + "/"));
        result = readTests(whole, status == QProcess::NormalExit ? code : 1);
        if (!order.keep.isEmpty())
            result.how = code == 0 && !cause && store() ? Ran::passed : Ran::failed;
        end(cause.value_or(result.how));
    });
    connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            end(Ran::broken);
    });
}
Cell::~Cell() {
    process.disconnect(this);
    if (started)
        sweep(SIGKILL);
    if (process.state() != QProcess::NotRunning)
        process.waitForFinished(2000);
    dismiss();
}
void Cell::dismiss() {
    if (guard.state() == QProcess::NotRunning)
        return;
    guard.kill();
    guard.waitForFinished(2000);
}
QString Cell::path(const QString &name) const {
    return room ? room->path(name) : QString();
}
void Cell::start(Outing what, Limits most) {
    if (room)
        return;
    order = std::move(what);
    limits = most;
    room = std::make_shared<Room>();
    auto *thread = QThread::create([place = room, wish = order] { place->fill(wish); });
    connect(thread, &QThread::finished, this, &Cell::launch);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}
void Cell::launch() {
    if (closed)
        return;
    if (cause)
        return end(*cause);
    QStringList run;
    if (order.command.kind == "npm")
        run = {"npm", "run", "--silent", order.command.target};
    else if (order.command.kind == "make")
        run = {"make", order.command.target};
    else if (order.command.kind == "run")
        run = {"/bin/sh", "-c", order.command.target};
    else if (order.command.kind == "pytest") {
        run = {"pytest"};
        for (const auto &name : {".venv", "venv"})
            if (const auto python = path("tree/") + name + "/bin/python"; QFileInfo::exists(python))
                run = {python, "-m", "pytest"};
    } else if (order.command.kind == "packages-npm")
        run = {"npm", "ci", "--no-audit", "--no-fund"};
    else if (order.command.kind == "packages-pip")
        run =
            QStringList{
                "/bin/sh", "-c",
                "for p in python3 /usr/bin/python3; do rm -rf .venv; $p -m venv .venv && break; done; "
                "f=; for n in \"$@\"; do f=\"$f -r $n\"; done; exec .venv/bin/python -m pip install "
                "--disable-pip-version-check --no-input $f pytest",
                "install"} +
            order.command.target.split(' ');
    if (!room->filled || run.isEmpty())
        return end(Ran::broken);
    QProcessEnvironment env;
    for (const auto &pair :
         {"PATH=" + search, "HOME=" + path("data/home"), "TMPDIR=" + path("data/tmp"),
          QString("LANG=en_US.UTF-8"), QString("TERM=dumb"), QString("CI=true"), QString("NO_COLOR=1"),
          QString("npm_config_update_notifier=false"), QString("PYTHONDONTWRITEBYTECODE=1")})
        env.insert(pair.section('=', 0, 0), pair.section('=', 1));
    if (order.port)
        env.insert("PORT", QString::number(order.port));
    if (QFileInfo::exists(tools))
        env.insert("DEVELOPER_DIR", tools);
    process.setProcessEnvironment(env);
    process.setWorkingDirectory(path("tree"));
    process.setStandardInputFile(QProcess::nullDevice());
    const rlim_t most = static_cast<rlim_t>(everyone().size() + limits.programs);
    process.setChildProcessModifier([most, size = static_cast<rlim_t>(limits.space)] {
        ::setpgid(0, 0);
        const rlimit programs{most, most};
        const rlimit file{size, size};
        ::setrlimit(RLIMIT_NPROC, &programs);
        ::setrlimit(RLIMIT_FSIZE, &file);
    });
    started = true;
    process.start("/usr/bin/sandbox-exec",
                  QStringList{"-D", "TREE=" + path("tree"), "-D", "DATA=" + path("data"), "-p",
                              QString::fromUtf8(room->fence), "/usr/bin/env"} +
                      run);
    roomy = QStorageInfo("/private/tmp").bytesAvailable();
    timeout.start(limits.patience);
    gauge.start();
}
std::vector<qint64> Cell::inside() const {
    return started ? fenced(path("data")) : std::vector<qint64>{};
}
void Cell::sweep(int signal) const {
    if (family > 1 && process.state() != QProcess::NotRunning)
        ::kill(static_cast<pid_t>(-family), signal);
    if (signal == SIGKILL)
        return clear(path("data"));
    for (const auto pid : inside())
        ::kill(static_cast<pid_t>(pid), signal);
}
void Cell::end(Ran how) {
    if (closed)
        return;
    closed = true;
    timeout.stop();
    gauge.stop();
    if (started)
        sweep(SIGKILL);
    dismiss();
    result.how = how;
    room.reset();
    started = false;
    emit finished();
}
bool Cell::store() const {
    const QString name = order.command.kind == "packages-npm" ? "node_modules" : ".venv";
    const auto made = path("tree/") + name;
    const auto place = order.keep + "/" + name;
    if (QFileInfo(made).isSymLink() || !QDir().mkpath(made) || !QDir().mkpath(order.keep))
        return false;
    return QFile::rename(made, place) || QFileInfo(place).isDir();
}
void Cell::quit(Ran why) {
    if (cause || closed)
        return;
    cause = why;
    if (!started)
        return;
    sweep(SIGTERM);
    QTimer::singleShot(1500, this, [this] {
        if (started)
            sweep(SIGKILL);
    });
}
QString Cell::printed() const {
    return hush(QString::fromUtf8(output).remove(path("tree") + "/")).right(4000);
}
void Cell::stop() {
    quit(Ran::stopped);
}
}
