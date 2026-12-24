#include "transport.hpp"
#include <QJsonDocument>
namespace live {
Transport::Transport(QObject *parent) : QObject(parent) {
    timeout.setSingleShot(true);
    connect(&timeout, &QTimer::timeout, this, &Transport::stop);
    connect(&process, &QProcess::started, this, &Transport::started);
    connect(&process, &QProcess::readyReadStandardOutput, this, &Transport::drain);
    connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        drain();
        end(!stopping && buffer.trimmed().isEmpty() && code == 0 && status == QProcess::NormalExit);
    });
    connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            end(false);
        else
            stop();
    });
}
void Transport::launch(const QString &binary, const QStringList &args, const QString &cwd) {
    QProcessEnvironment env;
    for (auto key : {"HOME", "USER", "LOGNAME", "TMPDIR", "LANG", "LC_ALL", "__CF_USER_TEXT_ENCODING"})
        if (qEnvironmentVariableIsSet(key))
            env.insert(key, qEnvironmentVariable(key));
    env.insert("PATH", "/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin");
    process.setProcessEnvironment(env);
    process.setWorkingDirectory(cwd);
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start(binary, args);
    timeout.start(120000);
}
bool Transport::send(const QJsonObject &o) {
    if (stopping || closed || process.state() != QProcess::Running)
        return false;
    auto line = QJsonDocument(o).toJson(QJsonDocument::Compact) + '\n';
    return process.write(line) == line.size();
}
void Transport::drain() {
    constexpr int limit = 1024 * 1024;
    while (process.bytesAvailable() > 0) {
        auto chunk = process.read(16384);
        if (chunk.isEmpty())
            break;
        if (stopping)
            continue;
        total += chunk.size();
        if (total > 16 * limit) {
            stop();
            return;
        }
        buffer += chunk;
        qsizetype offset = 0;
        while (true) {
            auto n = buffer.indexOf('\n', offset);
            if (n < 0)
                break;
            if (n - offset > limit || ++lines > 8192) {
                stop();
                return;
            }
            auto line = buffer.mid(offset, n - offset).trimmed();
            offset = n + 1;
            if (line.isEmpty())
                continue;
            auto doc = QJsonDocument::fromJson(line);
            if (!doc.isObject()) {
                stop();
                return;
            }
            emit message(doc.object());
            if (stopping)
                return;
        }
        buffer.remove(0, offset);
        if (buffer.size() > limit) {
            stop();
            return;
        }
    }
}
void Transport::end(bool ok) {
    if (closed)
        return;
    closed = true;
    timeout.stop();
    emit ended(ok);
}
void Transport::stop() {
    if (stopping || closed)
        return;
    stopping = true;
    if (process.state() == QProcess::NotRunning) {
        end(false);
        return;
    }
    process.terminate();
    QTimer::singleShot(1000, this, [this] {
        if (process.state() != QProcess::NotRunning)
            process.kill();
    });
}
}
