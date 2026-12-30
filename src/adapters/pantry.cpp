#include "pantry.hpp"
#include <QCryptographicHash>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrl>
#include <sys/time.h>
namespace live {
namespace {
QString digest(const QByteArrayList &parts) {
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (const auto &part : parts) {
        hash.addData(QByteArray::number(part.size()) + ":");
        hash.addData(part);
    }
    return QString::fromLatin1(hash.result().toHex());
}
void sources(const QJsonObject &from, QStringList &hosts) {
    for (auto it = from.begin(); it != from.end(); ++it)
        if (it->isObject())
            sources(it->toObject(), hosts);
        else if (it.key() == "resolved" && it->isString())
            if (const auto host = QUrl(it->toString()).host();
                host != "registry.npmjs.org" && !hosts.contains(host))
                hosts.append(host);
}
bool homemade(const QJsonObject &from) {
    static const QRegularExpression local("\\A(?:file:|link:|workspace:|portal:|[./~])");
    for (auto it = from.begin(); it != from.end(); ++it)
        if (it->isObject()
                ? homemade(it->toObject())
                : (it.key() == "link" && it->toBool()) || (it->isString() && it.key() == "resolved" &&
                                                           local.match(it->toString()).hasMatch()))
            return true;
    return false;
}
std::optional<Supplies> fromNpm(const QString &folder, const QString &commit) {
    const auto lock = committed(folder, commit, "package-lock.json");
    const auto package = QJsonDocument::fromJson(committed(folder, commit, "package.json")).object();
    const auto locked = QJsonDocument::fromJson(lock).object();
    if (locked.isEmpty() || package.contains("workspaces") || homemade(locked))
        return {};
    QJsonObject wanted{{"name", "packages"}, {"version", "1.0.0"}};
    for (const auto &part : {"dependencies", "devDependencies", "optionalDependencies",
                             "peerDependencies", "peerDependenciesMeta", "overrides"})
        if (package.contains(QLatin1StringView(part)))
            wanted[QLatin1StringView(part)] = package[QLatin1StringView(part)];
    QStringList lines;
    for (const auto &group : {"dependencies", "devDependencies", "optionalDependencies"}) {
        const auto all = package[QLatin1StringView(group)].toObject();
        for (auto it = all.begin(); it != all.end(); ++it)
            lines.append(it.key() + " " + it.value().toString());
    }
    if (lines.isEmpty())
        return {};
    static const QRegularExpression lenient("^\\s*legacy-peer-deps\\s*=\\s*true\\s*$",
                                            QRegularExpression::MultilineOption);
    Shopping list{{"package.json", QJsonDocument(wanted).toJson(QJsonDocument::Compact)},
                  {"package-lock.json", lock}};
    if (lenient.match(QString::fromUtf8(committed(folder, commit, ".npmrc"))).hasMatch())
        list.emplace_back(".npmrc", "legacy-peer-deps=true\n");
    QByteArrayList parts{"npm"};
    for (const auto &[name, text] : list)
        parts << name.toUtf8() << text;
    const auto key = digest(parts);
    QStringList hosts;
    sources(locked, hosts);
    hosts.sort();
    lines.sort();
    lines.prepend("npm ci");
    for (const auto &host : hosts)
        lines.append("Not from npm: " + (host.isEmpty() ? QString("unknown place") : host));
    lines.append("Exact versions: package-lock.json " + digest({lock}).left(12));
    return Supplies{
        {"packages-npm", key, "npm ci", lines.join('\n'), "packages"}, key, "node_modules", list};
}
std::optional<Supplies> fromPip(const QString &folder, const QString &commit) {
    Shopping list;
    QByteArrayList parts{"pip"};
    QStringList names;
    QStringList lines;
    for (const auto &name : {"requirements.txt", "requirements-dev.txt", "requirements-test.txt"})
        if (const auto text = committed(folder, commit, name); !text.trimmed().isEmpty()) {
            list.emplace_back(name, text);
            parts << name << text;
            names.append(name);
            lines.append(QString::fromUtf8(text).trimmed());
        }
    if (names.isEmpty())
        return {};
    static const QRegularExpression local("^\\s*(?:-e|--editable|[./~]|file:)|@\\s*file:",
                                          QRegularExpression::MultilineOption);
    static const QRegularExpression other("^\\s*(?:-r|-c|--requirement|--constraint)[\\s=]*(\\S+)",
                                          QRegularExpression::MultilineOption);
    const auto text = lines.join('\n');
    if (local.match(text).hasMatch())
        return {};
    for (auto all = other.globalMatch(text); all.hasNext();)
        if (!names.contains(all.next().captured(1)))
            return {};
    const auto label = "pip install -r " + names.join(" -r ") + " pytest";
    return Supplies{{"packages-pip", names.join(' '), label, label + "\n" + text, "packages"},
                    digest(parts),
                    ".venv",
                    list};
}
}
std::optional<Supplies> supplies(const QString &folder, const QString &commit, const QString &kind) {
    if (kind == "npm")
        return fromNpm(folder, commit);
    if (kind == "pytest")
        return fromPip(folder, commit);
    const auto npm = fromNpm(folder, commit);
    return npm ? npm : fromPip(folder, commit);
}
Outing shopping(Outing order, const Supplies &what, const QString &keep) {
    order.command = what.command;
    order.list = what.list;
    order.keep = keep;
    order.overlay.clear();
    order.installed.clear();
    return order;
}
QString Pantry::shelf(const Supplies &what) const {
    return root + "/" + what.key;
}
bool Pantry::holds(const Supplies &what) const {
    return QFileInfo(shelf(what) + "/" + what.folder).isDir();
}
void Pantry::used(const Supplies &what) const {
    ::utimes(QFile::encodeName(shelf(what)).constData(), nullptr);
}
void Pantry::trim(int most) const {
    static const QRegularExpression ours("\\A[0-9a-f]{64}\\z");
    const auto all = QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time);
    int kept = 0;
    for (const auto &entry : all)
        if (!entry.isSymLink() && ours.match(entry.fileName()).hasMatch() && ++kept > most)
            QProcess::startDetached("/bin/rm", {"-rf", entry.filePath()});
}
}
