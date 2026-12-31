#include "vault.hpp"
#include "store.hpp"
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QUuid>
#include <algorithm>
namespace office {
namespace {
constexpr auto mine = QFile::ReadOwner | QFile::WriteOwner;
std::optional<QVariant> ask(const QString &file, const QString &text, const QVariantList &args = {}) {
    const auto name = QUuid::createUuid().toString();
    std::optional<QVariant> answer;
    {
        auto db = QSqlDatabase::addDatabase("QSQLITE", name);
        db.setDatabaseName(file);
        db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");
        if (db.open()) {
            QSqlQuery q(db);
            bool fine = q.prepare(text);
            for (const auto &one : args)
                q.addBindValue(one);
            fine = fine && q.exec();
            if (fine)
                answer = q.next() ? q.value(0) : QVariant();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return answer;
}
void sweep(const QString &shelf) {
    static const QRegularExpression draft("\\A[0-9a-f]{32}\\.part\\z");
    const auto old = QDateTime::currentDateTime().addSecs(-3600);
    for (const auto &one :
         QDir(shelf).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks))
        if (draft.match(one.fileName()).hasMatch() && one.lastModified() < old)
            QDir(one.filePath()).removeRecursively();
}
QString keep(const QString &folder, const QStringList &files) {
    const QDir shelf(folder + "/copies");
    const auto name = QDateTime::currentDateTime().toString("yyyy-MM-dd HH.mm.ss.zzz");
    const auto draft = shelf.filePath(QUuid::createUuid().toString(QUuid::Id128) + ".part");
    if (!QDir().mkpath(draft) || !QFile::setPermissions(shelf.path(), mine | QFile::ExeOwner) ||
        !QFile::setPermissions(draft, mine | QFile::ExeOwner))
        return {};
    const bool kept = std::ranges::all_of(files, [&](const QString &file) {
        const auto copy = draft + "/" + QFileInfo(file).fileName();
        return ask(file, "VACUUM INTO ?", {copy}) && QFile::setPermissions(copy, mine) &&
               ask(copy, "PRAGMA quick_check") == QVariant("ok") &&
               ask(copy, "PRAGMA user_version") == ask(file, "PRAGMA user_version");
    });
    if (kept && QDir().rename(draft, shelf.filePath(name)))
        return shelf.filePath(name);
    QDir(draft).removeRecursively();
    return {};
}
}
Opening prepare(const QString &folder, const QStringList &names) {
    sweep(folder + "/copies");
    QStringList files;
    bool old = false;
    bool ahead = false;
    for (const auto &name : names) {
        const auto file = folder + "/" + name;
        if (QFileInfo(file).size() == 0)
            continue;
        const auto version = ask(file, "PRAGMA user_version");
        if (!version || ask(file, "PRAGMA quick_check") != QVariant("ok"))
            return {Shelf::broken, {}};
        files.append(file);
        old |= version->toInt() < Store::latest;
        ahead |= version->toInt() > Store::latest;
    }
    if (ahead)
        return {Shelf::newer, {}};
    if (!old)
        return {};
    const auto copy = keep(folder, files);
    if (copy.isEmpty())
        return {Shelf::uncopied, {}};
    try {
        for (const auto &file : files)
            Store{file};
    } catch (const std::exception &) {
        return {Shelf::unfinished, copy};
    }
    return {Shelf::ready, copy};
}
}
