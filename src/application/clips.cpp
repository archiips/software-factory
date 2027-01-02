#include "crew.hpp"
#include "media.hpp"
#include "review.hpp"
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QUuid>
#include <iostream>
namespace live {
namespace {
constexpr int most = 10;
QJsonArray kept(const QString &saved) {
    return QJsonDocument::fromJson(saved.toUtf8()).array();
}
QString packed(const QJsonArray &all) {
    return all.isEmpty() ? QString()
                         : QString::fromUtf8(QJsonDocument(all).toJson(QJsonDocument::Compact));
}
}
int fetch(const QString &file, const QString &folder) {
    const auto taken = take(file, folder);
    const QJsonObject said{{"kind", taken.kind},
                           {"note", taken.note},
                           {"problem", taken.problem},
                           {"files", QJsonArray::fromStringList(taken.files)}};
    std::cout << QJsonDocument(said).toJson(QJsonDocument::Compact).toStdString() << std::endl;
    return taken.files.isEmpty() ? 1 : 0;
}
QJsonArray Crew::clips(const QString &key) const {
    return kept(store.setting(key));
}
void Crew::attach(const QStringList &files, bool brand) {
    const auto key = slot(brand ? "brand" : "clips");
    clipped.clear();
    for (const auto &file : files) {
        const auto waiting =
            std::ranges::count(readings, key, [](const auto &one) { return one.second.key; });
        if (clips(key).size() + waiting >= most) {
            clipped = QString("That's the most, %1 files.").arg(most);
            break;
        }
        const auto id = QUuid::createUuid().toString(QUuid::Id128);
        auto &reading = readings[id];
        reading.key = key;
        reading.name = plain(QFileInfo(file).fileName(), 80);
        reading.process = std::make_unique<QProcess>();
        auto *process = reading.process.get();
        process->setStandardErrorFile(QProcess::nullDevice());
        connect(process, &QProcess::finished, this, [this, id] { read(id); });
        connect(process, &QProcess::errorOccurred, this, [this, id](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart)
                read(id);
        });
        QTimer::singleShot(480000, process, &QProcess::kill);
        process->start(agent.binary, {"--take", file, references + "/" + id});
    }
    publish();
}
void Crew::read(const QString &id) {
    const auto found = readings.find(id);
    if (found == readings.end())
        return;
    const auto said = QJsonDocument::fromJson(found->second.process->readAllStandardOutput()).object();
    const auto files = said["files"].toArray();
    if (files.isEmpty()) {
        const auto why = plain(said["problem"].toString(), 200);
        clipped = "\"" + found->second.name + "\" wasn't added. " +
                  (why.isEmpty() ? "It couldn't be read." : why);
        QDir(references + "/" + id).removeRecursively();
    } else {
        auto all = clips(found->second.key);
        all.append(QJsonObject{{"id", id},
                               {"name", found->second.name},
                               {"kind", said["kind"]},
                               {"note", plain(said["note"].toString(), 120)},
                               {"files", files}});
        store.setting(found->second.key, packed(all));
    }
    found->second.process.release()->deleteLater();
    readings.erase(found);
    publish();
}
void Crew::detach(const QString &id) {
    clipped.clear();
    unread(id);
    for (const auto &name : {"clips", "brand"}) {
        const auto before = clips(slot(name));
        QJsonArray after;
        for (const auto &one : before)
            if (one[u"id"].toString() != id)
                after.append(one);
        if (after.size() != before.size())
            store.setting(slot(name), packed(after));
    }
    sweep();
    publish();
}
void Crew::unread(const QString &id) {
    const auto found = readings.find(id);
    if (found == readings.end())
        return;
    found->second.process->disconnect(this);
    readings.erase(found);
}
void Crew::describe(const QString &words) {
    store.setting(slot("style"), words.trimmed().left(2000));
    publish();
}
void Crew::spot() {
    static const QRegularExpression logo(
        "\\A(logo|brand|wordmark|logotype)[\\w.-]*\\.(svg|png|jpe?g|webp)\\z",
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression color(
        "--([a-z][a-z0-9-]{1,30})\\s*:\\s*(#[0-9a-f]{6}|#[0-9a-f]{3})\\b",
        QRegularExpression::CaseInsensitiveOption);
    QStringList files;
    QVariantList colors;
    QStringList seen;
    QStringList folders{home(project)};
    for (int visited = 0; !folders.isEmpty() && visited < 1500; ++visited) {
        const QDir here(folders.takeFirst());
        for (const auto &name : here.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks))
            if (name != "node_modules" && name != "venv" && name != "build" && name != "dist")
                folders.append(here.filePath(name));
        for (const auto &name : here.entryList(QDir::Files | QDir::NoSymLinks)) {
            if (files.size() < 3 && logo.match(name).hasMatch())
                files.append(here.filePath(name));
            QFile sheet(here.filePath(name));
            if (!name.endsWith(".css") || colors.size() >= 6 || sheet.size() > 400000 ||
                !sheet.open(QIODevice::ReadOnly))
                continue;
            for (const auto &one : color.globalMatch(QString::fromUtf8(sheet.readAll())))
                if (const auto value = one.captured(2).toLower();
                    !seen.contains(value) && colors.size() < 6) {
                    seen.append(value);
                    colors.append(QVariantMap{{"name", one.captured(1)}, {"value", value}});
                }
        }
    }
    found = {{project, QVariantMap{{"files", files}, {"colors", colors}}}};
    publish();
}
void Crew::sweep() {
    QStringList used;
    const auto note = [&](const QString &key) {
        for (const auto &one : clips(key))
            used.append(one[u"id"].toString());
    };
    for (const auto &site : sites) {
        note("clips:" + site.id);
        note("brand:" + site.id);
    }
    for (const auto &w : works)
        note("clip:" + QString::number(w.id));
    for (const auto &[id, reading] : readings)
        used.append(id);
    for (const auto &name : QDir(references).entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        if (!used.contains(name))
            QDir(references + "/" + name).removeRecursively();
}
bool Crew::digesting() const {
    return std::ranges::any_of(readings,
                               [&](const auto &one) { return one.second.key == slot("clips"); });
}
QVariantList Crew::pinned(const QString &key) const {
    QVariantList all;
    for (const auto &value : clips(key)) {
        auto one = value.toObject().toVariantMap();
        const auto files = one.take("files").toStringList();
        const auto face = std::ranges::find_if(files, [](const auto &f) { return f.endsWith(".png"); });
        one["face"] =
            face == files.end()
                ? QString()
                : QUrl::fromLocalFile(references + "/" + one["id"].toString() + "/" + *face).toString();
        all.append(one);
    }
    for (const auto &[id, reading] : readings)
        if (reading.key == key)
            all.append(QVariantMap{{"id", id}, {"name", reading.name}, {"busy", true}});
    return all;
}
void Crew::equip(QJsonObject &task, const QString &where, const QString &key) const {
    const auto placed = [&](const QString &from) {
        QJsonArray all;
        for (const auto &value : clips(from)) {
            auto one = value.toObject();
            one["folder"] = references + "/" + one["id"].toString();
            one.remove("id");
            all.append(one);
        }
        return all;
    };
    if (const auto all = placed(key); !all.isEmpty())
        task["references"] = all;
    const auto brand = placed("brand:" + where);
    const auto style = store.setting("style:" + where);
    if (!brand.isEmpty() || !style.isEmpty())
        task["brand"] = QJsonObject{{"notes", style}, {"files", brand}};
}
}
