#include "scout.hpp"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
namespace office {
namespace {
constexpr qint64 limit = 1 << 20;
QByteArray read(const QDir &root, const QString &name) {
    const QFileInfo info(root.filePath(name));
    if (!info.isFile() || info.size() > limit ||
        info.canonicalFilePath() != root.canonicalPath() + "/" + name)
        return {};
    QFile file(info.filePath());
    return file.open(QIODevice::ReadOnly) ? file.read(limit) : QByteArray();
}
bool plain(const QString &name) {
    static const QRegularExpression safe("\\A[A-Za-z0-9_][A-Za-z0-9._:-]{0,63}\\z");
    return safe.match(name).hasMatch();
}
bool contains(const QByteArray &text, const char *pattern) {
    const QRegularExpression search(pattern, QRegularExpression::MultilineOption);
    return search.match(QString::fromUtf8(text)).hasMatch();
}
}
std::vector<Candidate> scout(const QString &folder) {
    std::vector<Candidate> found;
    const QDir root(folder);
    if (folder.isEmpty() || !root.exists())
        return found;
    const auto presets = QJsonDocument::fromJson(read(root, "CMakePresets.json")).object();
    for (const auto &entry : presets["testPresets"].toArray()) {
        const auto preset = entry.toObject();
        const auto name = preset["name"].toString();
        if (plain(name) && !preset["hidden"].toBool() && found.size() < 6)
            found.push_back({"ctest", name, "ctest --preset " + name});
    }
    const auto scripts =
        QJsonDocument::fromJson(read(root, "package.json")).object()["scripts"].toObject();
    for (auto it = scripts.begin(); it != scripts.end(); ++it)
        if (plain(it.key()) && (it.key() == "test" || it.key().startsWith("test:")) && found.size() < 10)
            found.push_back({"npm", it.key(), "npm run " + it.key()});
    if (!read(root, "Cargo.toml").isEmpty())
        found.push_back({"cargo", "test", "cargo test"});
    if (!read(root, "go.mod").isEmpty())
        found.push_back({"go", "test", "go test ./..."});
    if (!read(root, "Package.swift").isEmpty())
        found.push_back({"swift", "test", "swift test"});
    if (!read(root, "pytest.ini").isEmpty() ||
        contains(read(root, "pyproject.toml"), "^\\[tool\\.pytest"))
        found.push_back({"pytest", "test", "pytest"});
    if (contains(read(root, "Makefile"), "^test\\s*:"))
        found.push_back({"make", "test", "make test"});
    return found;
}
}
