#include "risk.hpp"
#include "chief.hpp"
#include "exam.hpp"
#include "guide.hpp"
#include <QRegularExpression>
#include <QSet>
#include <algorithm>
#include <map>
namespace live {
namespace {
constexpr qsizetype manyLines = 400;
constexpr qsizetype manyFiles = 20;
const QSet<QString> &named(Care care) {
    static const std::map<Care, QSet<QString>> all{
        {Care::access, {"auth",        "authentication", "authorization", "login",
                        "logout",      "signin",         "signup",        "session",
                        "sessions",    "password",       "passwords",     "permission",
                        "permissions", "role",           "roles",         "oauth",
                        "jwt",         "token",          "tokens",        "acl",
                        "cors",        "csrf",           "security",      "admin"}},
        {Care::money,
         {"payment", "payments", "billing", "checkout", "invoice", "invoices", "refund", "refunds",
          "subscription", "subscriptions", "stripe", "paypal"}},
        {Care::secrets, {"secret", "secrets", "credential", "credentials", "keychain", "keystore"}},
        {Care::data, {"migration", "migrations", "migrate", "schema", "schemas", "prisma", "sql"}}};
    return all.at(care);
}
const QSet<QString> &written(Care care) {
    static const std::map<Care, QSet<QString>> all{
        {Care::access,
         {"password",      "passwd",     "authenticate", "authenticated", "authorize", "authorized",
          "authorization", "permission", "permissions",  "admin",         "jwt",       "oauth",
          "bcrypt",        "csrf",       "cors",         "login",         "logout",    "signin",
          "signup",        "session",    "cookie",       "cookies"}},
        {Care::money,
         {"payment", "payments", "checkout", "billing", "invoice", "refund", "stripe", "paypal"}},
        {Care::secrets, {"secret", "secrets", "credential", "credentials"}},
        {Care::data, {}}};
    return all.at(care);
}
QSet<QString> words(QString text) {
    static const QRegularExpression joint("([a-z0-9])([A-Z])");
    static const QRegularExpression other("[^a-z0-9]+");
    const auto split = text.replace(joint, "\\1 \\2").toLower().split(other, Qt::SkipEmptyParts);
    QSet<QString> all(split.begin(), split.end());
    for (qsizetype at = 0; at + 1 < split.size(); ++at)
        if (split[at] == "sign" || split[at] == "log")
            all.insert(split[at] + split[at + 1]);
    return all;
}
bool matches(const QString &text, const char *pattern) {
    return QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption).match(text).hasMatch();
}
bool prose(const QString &file) {
    return matches(file, "\\.(md|markdown|txt|rst)$") && !matches(file, "(^|/)requirements[^/]*\\.txt$");
}
bool guiding(const QString &file) {
    return file.startsWith(".factory/") || matches(file, "(^|/)(AGENTS|CLAUDE|GEMINI)\\.md$");
}
bool easier(const Change &change) {
    if (!describes(change.file) || change.gone)
        return true;
    const auto among = [](const QStringList &lines, const char *pattern) {
        return std::ranges::any_of(lines, [&](const QString &line) { return matches(line, pattern); });
    };
    if (change.fresh)
        return among(change.added, "^\\s*##.*broken");
    QStringList kept;
    for (const auto &line : change.added)
        kept.append(line.trimmed());
    return among(change.added + change.removed, "^\\s*##") ||
           std::ranges::any_of(change.removed, [&](const QString &line) {
               return matches(line, "^\\s*([-*]|\\d+[.)])\\s") && !kept.removeOne(line.trimmed());
           });
}
bool packaged(const QString &file) {
    return matches(file, "(^|/)(package\\.json|package-lock\\.json|npm-shrinkwrap\\.json|yarn\\.lock|"
                         "pnpm-lock\\.yaml|bun\\.lockb?|requirements[^/]*\\.txt|pyproject\\.toml|"
                         "poetry\\.lock|uv\\.lock|pipfile(\\.lock)?|setup\\.(py|cfg)|go\\.(mod|sum)|"
                         "cargo\\.(toml|lock)|gemfile(\\.lock)?|composer\\.(json|lock)|pom\\.xml|"
                         "build\\.gradle(\\.kts)?|package\\.(swift|resolved)|podfile(\\.lock)?)$");
}
bool building(const QString &file) {
    return matches(file, "(^|/)\\.[^/]+") ||
           matches(
               file,
               "(^|/)(dockerfile|makefile|cmakelists\\.txt|procfile|jenkinsfile|vercel\\.json|"
               "netlify\\.toml|fly\\.toml|render\\.yaml|tsconfig[^/]*\\.json)$|"
               "(^|/)(docker-compose|compose)[^/]*\\.ya?ml$|\\.(tf|tfvars|entitlements|plist|cmake)$|"
               "(^|/)[^/]+\\.config\\.[cm]?[jt]s$|(^|/)(deploy|deployment|release|infra|ci)[^/]*(/"
               "|\\.)");
}
bool listed(const QString &file, const QStringList &watched) {
    return std::ranges::any_of(watched, [&](QString path) {
        path.remove(QRegularExpression("\\A(\\./|/)+"));
        if (!path.contains(QRegularExpression("[*?\\[]")))
            return file.compare(path, Qt::CaseInsensitive) == 0 ||
                   file.startsWith(path + "/", Qt::CaseInsensitive);
        const auto fits = QRegularExpression::fromWildcard(
            path, Qt::CaseInsensitive, QRegularExpression::NonPathWildcardConversion);
        return fits.match(file).hasMatch() || fits.match(file.section('/', -1)).hasMatch();
    });
}
bool secretive(const QString &file) {
    return matches(file, "(^|/)\\.env[^/]*$|\\.(pem|key|p12|pfx|keystore|jks)$");
}
bool erasing(const QString &line) {
    return matches(line,
                   "\\b(drop|alter|create|truncate)\\s+(table|database|schema|column|index)\\b|"
                   "\\bdelete\\s+from\\b|\\btruncate\\s+\\w|\\b(deleteMany|destroy_all|dropDatabase|"
                   "rmtree|rmSync|removeSync|unlinkSync|unlink|rmdir)\\b|\\brm\\s+-[a-z]*r");
}
QStringList pieces(const QString &line) {
    static const QRegularExpression word(R"([\w$]+|"[^"]*"|'[^']*'|[^\s\w])");
    QStringList all;
    for (auto found = word.globalMatch(line); found.hasNext();)
        all.append(found.next().captured());
    return all;
}
bool widens(const QString &before, const QString &after) {
    static const QRegularExpression brings("\\A(import|from)\\b");
    static const QRegularExpression name("\\A[A-Za-z_$][\\w$]*\\z");
    const auto old = pieces(before);
    if (!brings.match(before.trimmed()).hasMatch())
        return false;
    qsizetype met = 0;
    for (const auto &one : pieces(after))
        if (met < old.size() && one == old[met])
            ++met;
        else if (one != "," && (!name.match(one).hasMatch() ||
                                QStringList{"as", "from", "import", "type"}.contains(one)))
            return false;
    return met == old.size();
}
bool loosened(const Change &change) {
    const bool lost = std::ranges::any_of(change.removed, [&](const QString &line) {
        return std::ranges::none_of(change.added,
                                    [&](const QString &next) { return widens(line, next); });
    });
    return change.gone || lost || std::ranges::any_of(change.added, [](const QString &line) {
               return matches(line,
                              "\\b(it|test|describe)\\.(skip|only|todo)\\b|\\bx(it|describe|test)\\b|"
                              "@(unittest|pytest\\.mark)\\.(skip|xfail)|\\bQSKIP\\b|\\bt\\.Skip\\b");
           });
}
QString called(Care care) {
    switch (care) {
    case Care::access:
        return "sign-in or permissions";
    case Care::money:
        return "payments";
    case Care::secrets:
        return "passwords or keys";
    case Care::data:
        return "stored data";
    case Care::packages:
        return "packages";
    case Care::build:
        return "build or settings files";
    case Care::guide:
        return "the project guide";
    case Care::tests:
        return "existing tests";
    case Care::outside:
        return "files outside the plan";
    case Care::yours:
        return "files you want to see first";
    case Care::size:
        return "a lot at once";
    }
    return {};
}
QString titled(const QString &header) {
    const auto rest = header.mid(QString("diff --git ").size());
    auto name = rest.mid(rest.size() / 2 + 1);
    if (name.startsWith('"') && name.endsWith('"'))
        name = name.mid(1, name.size() - 2);
    return name.mid(2);
}
}
std::vector<Change> readChanges(const QString &patch) {
    std::vector<Change> all;
    bool inside = false;
    for (const auto &line : patch.split('\n')) {
        if (line.startsWith("diff --git ")) {
            all.push_back({titled(line), {}, {}, false, false});
            inside = false;
        } else if (all.empty()) {
            continue;
        } else if (line.startsWith("@@ ")) {
            inside = true;
        } else if (!inside) {
            all.back().gone = all.back().gone || line.startsWith("deleted file mode ");
            all.back().fresh = all.back().fresh || line.startsWith("new file mode ");
        } else if (line.startsWith('+')) {
            all.back().added.append(line.mid(1));
        } else if (line.startsWith('-')) {
            all.back().removed.append(line.mid(1));
        }
    }
    return all;
}
std::vector<Reason> risks(const std::vector<Change> &changes, const QStringList &planned,
                          const QStringList &watched) {
    std::map<Care, QStringList> found;
    qsizetype lines = 0;
    for (const auto &change : changes) {
        const auto &file = change.file;
        const auto note = [&](Care care, bool yes) {
            if (yes && !found[care].contains(file))
                found[care].append(file);
        };
        lines += change.added.size() + change.removed.size();
        const bool test = !testFiles({file}).isEmpty();
        note(Care::guide, guiding(file) && easier(change));
        note(Care::tests, test && loosened(change));
        note(Care::packages, packaged(file));
        note(Care::secrets, secretive(file));
        note(Care::build, building(file) && !guiding(file) && !secretive(file));
        note(Care::yours, listed(file, watched));
        note(Care::outside, !planned.isEmpty() && !guiding(file) && !covered(file, planned));
        if (test || prose(file))
            continue;
        const auto path = words(file);
        const auto text = change.added + change.removed;
        const auto body = words(text.join('\n'));
        for (const auto care : {Care::access, Care::money, Care::secrets, Care::data})
            note(care, path.intersects(named(care)) || body.intersects(written(care)));
        note(Care::data, std::ranges::any_of(text, erasing));
    }
    std::erase_if(found, [](const auto &one) { return one.second.isEmpty(); });
    std::vector<Reason> all;
    for (const auto &[care, files] : found)
        all.push_back({care, files});
    if (lines > manyLines || changes.size() > manyFiles)
        all.push_back({Care::size, {}});
    return all;
}
QString warning(const std::vector<Reason> &reasons) {
    QStringList all;
    for (const auto &reason : reasons)
        all.append(called(reason.care) +
                   (reason.files.isEmpty() ? QString()
                    : reason.files.size() == 1
                        ? " (" + reason.files[0] + ")"
                        : " (" + reason.files[0] + " and " + QString::number(reason.files.size() - 1) +
                              " more)"));
    if (all.isEmpty())
        return {};
    const auto last = all.takeLast();
    return "Look closely. This changes " + (all.isEmpty() ? last : all.join(", ") + " and " + last) +
           ".";
}
}
