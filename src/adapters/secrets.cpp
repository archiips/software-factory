#include "secrets.hpp"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>
#include <algorithm>
namespace live {
namespace {
const QRegularExpression &shape() {
    static const QRegularExpression shape(
        "github_pat_\\w{20,}|gh[pousr]_\\w{30,}|\\bAKIA[0-9A-Z]{16}\\b|\\bsk-[A-Za-z0-9_-]{24,}|"
        "\\bxox[abprs]-[\\w-]{10,}|\\bAIza[\\w-]{35}|-----BEGIN [A-Z ]*PRIVATE KEY-----|"
        "\\b(postgres(ql)?|mysql|mongodb(\\+srv)?|redis|amqp)://[^:/@\\s]+:[^@\\s<>{}$]{4,}@");
    return shape;
}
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
    QStringList found;
    QString file = "a commit message";
    bool header = true;
    const auto note = [&](const QString &name) {
        if (!found.contains(name))
            found.append(name);
    };
    const auto shown = [&](QString name) {
        for (const auto &secret : secrets)
            name.replace(secret, "[hidden]");
        return hush(name);
    };
    for (const auto &raw : patch.split('\n')) {
        if (raw.startsWith("commit ")) {
            file = "a commit message";
            header = true;
        } else if (raw.startsWith("diff --")) {
            file = "a file name";
            header = true;
        } else if (raw.startsWith("@@")) {
            header = false;
        } else if (header && (raw.startsWith("+++ b/") || raw.startsWith("+++ \"b/"))) {
            const bool quoted = raw.at(4) == '"';
            auto name = QString::fromUtf8(raw.mid(quoted ? 7 : 6)).trimmed();
            if (quoted)
                name = name.chopped(1).replace("\\\"", "\"");
            file = shown(name);
            if (concealed(name))
                note(file);
            continue;
        }
        if (raw.startsWith('-'))
            continue;
        const auto text = QString::fromUtf8(raw);
        if (shape().match(text).hasMatch() ||
            std::ranges::any_of(secrets, [&](const QString &secret) { return text.contains(secret); }))
            note(file);
    }
    return found;
}
QString hush(QString text) {
    static const QRegularExpression whole(
        "-----BEGIN [A-Z ]*PRIVATE KEY-----.*?(-----END [A-Z ]*PRIVATE KEY-----|\\z)",
        QRegularExpression::DotMatchesEverythingOption);
    return text.replace(whole, "[hidden]").replace(shape(), "[hidden]");
}
QJsonValue hush(const QJsonValue &value) {
    if (value.isString())
        return hush(value.toString());
    if (value.isArray()) {
        QJsonArray all;
        for (const auto &one : value.toArray())
            all.append(hush(QJsonValue(one)));
        return all;
    }
    if (value.isObject()) {
        auto all = value.toObject();
        for (auto one = all.begin(); one != all.end(); ++one)
            one.value() = hush(QJsonValue(one.value()));
        return all;
    }
    return value;
}
}
