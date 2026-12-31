#include "guide.hpp"
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <utility>
namespace live {
namespace {
constexpr qsizetype large = 64 * 1024;
constexpr size_t pages = 12;
constexpr size_t steps = 40;
const QString place = ".factory/";
bool local(const QString &path) {
    static const QRegularExpression inside("\\A/(?![/\\\\])[^\\s\\\\\\x00-\\x1f]*\\z");
    return path.size() <= 300 && inside.match(path).hasMatch();
}
std::optional<Command> plain(const QString &folder, const QString &commit, const QString &text) {
    static const QRegularExpression npm("\\Anpm (?:run )?([\\w:.-]+)\\z");
    static const QRegularExpression make("\\Amake ([\\w.-]+)\\z");
    if (const auto match = npm.match(text); match.hasMatch())
        return testCommand(folder, commit, "npm", match.captured(1));
    if (const auto match = make.match(text); match.hasMatch())
        return testCommand(folder, commit, "make", match.captured(1));
    return Command{"run", text, text, text};
}
std::optional<Command> starter(const QString &folder, const QString &commit, const QString &text) {
    auto command = plain(folder, commit, text);
    if (command)
        command->use = "start";
    return command;
}
}
bool describes(const QString &file) {
    static const QRegularExpression page("\\A\\.factory/features/[^/]+\\.md\\z");
    return page.match(file).hasMatch();
}
const char *vocabulary(bool tool) {
    return tool ? "run add \"Buy milk\"\nsee \"text\"\ndon't see \"text\"\n"
                : "open /page\nclick \"Button text\"\ntype \"words\" into \"Field label\"\n"
                  "choose \"Option\" in \"List label\"\npress Enter\nsee \"text\"\ndon't see \"text\"\n"
                  "use a phone screen\nit fits the screen\n"
                  "post {\"title\": \"Emma\"} to /books\nput {\"read\": true} to /books/1\n"
                  "delete /books/1\n";
}
std::optional<QStringList> spelled(const QString &text) {
    QStringList all;
    QString word;
    QChar quote;
    bool any = false;
    for (const auto letter : text) {
        if (letter.category() == QChar::Other_Control)
            return {};
        if (!quote.isNull() && letter == quote)
            quote = {};
        else if (!quote.isNull())
            word += letter;
        else if (letter == '"' || letter == '\'') {
            quote = letter;
            any = true;
        } else if (!letter.isSpace()) {
            word += letter;
            any = true;
        } else if (any) {
            all.append(std::exchange(word, {}));
            any = false;
        }
    }
    if (!quote.isNull())
        return {};
    if (any)
        all.append(word);
    return all;
}
std::optional<Act> readAct(const QString &line) {
    const auto text = line.trimmed();
    if (text.size() > 300)
        return {};
    static const QRegularExpression opens("\\Aopen (\\S+)\\z",
                                          QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression pair("\\A(type|choose) \"([^\"]+)\" (into|in) \"([^\"]+)\"\\z",
                                         QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression one("\\A(click|see|don't see|do not see) \"([^\"]+)\"\\z",
                                        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression key(
        "\\Apress (enter|tab|escape|space|backspace|up|down|left|right)\\z",
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression runs("\\Arun(?: (.+))?\\z",
                                         QRegularExpression::CaseInsensitiveOption);
    if (const auto m = runs.match(text); m.hasMatch())
        return spelled(m.captured(1)) ? std::optional(Act{Act::run, m.captured(1).trimmed(), {}, text})
                                      : std::nullopt;
    static const QRegularExpression sends("\\A(post|put|patch) ([{\\[].*[}\\]]) to (\\S+)\\z",
                                          QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression drops("\\Adelete (\\S+)\\z",
                                          QRegularExpression::CaseInsensitiveOption);
    if (const auto m = sends.match(text); m.hasMatch())
        return local(m.captured(3)) && !QJsonDocument::fromJson(m.captured(2).toUtf8()).isNull()
                   ? std::optional(
                         Act{Act::call, m.captured(1).toUpper(), m.captured(3), text, m.captured(2)})
                   : std::nullopt;
    if (const auto m = drops.match(text); m.hasMatch())
        return local(m.captured(1)) ? std::optional(Act{Act::call, "DELETE", m.captured(1), text})
                                    : std::nullopt;
    if (text.compare("use a phone screen", Qt::CaseInsensitive) == 0)
        return Act{Act::phone, {}, {}, text};
    if (text.compare("it fits the screen", Qt::CaseInsensitive) == 0)
        return Act{Act::fits, {}, {}, text};
    if (const auto m = opens.match(text); m.hasMatch())
        return local(m.captured(1)) ? std::optional(Act{Act::open, m.captured(1), {}, text})
                                    : std::nullopt;
    if (const auto m = pair.match(text); m.hasMatch()) {
        const bool types = m.captured(1).toLower() == "type";
        if (types != (m.captured(3).toLower() == "into"))
            return {};
        return Act{types ? Act::type : Act::choose, m.captured(2), m.captured(4), text};
    }
    if (const auto m = one.match(text); m.hasMatch()) {
        const auto verb = m.captured(1).toLower();
        return Act{verb == "click" ? Act::click
                   : verb == "see" ? Act::see
                                   : Act::unsee,
                   m.captured(2),
                   {},
                   text};
    }
    if (const auto m = key.match(text); m.hasMatch())
        return Act{Act::press, m.captured(1).toLower(), {}, text};
    return {};
}
Feature readFeature(const QString &file, const QString &text, bool tool) {
    Feature page{file, file.section('/', -1).section('.', 0, 0)};
    bool trying = false;
    bool broken = false;
    static const QRegularExpression item("\\A\\s*(?:[-*]|\\d+[.)])\\s+(.+)\\z");
    for (const auto &raw : text.split('\n')) {
        const auto line = raw.trimmed();
        if (line.startsWith("# ")) {
            page.title = line.mid(2).trimmed().left(80);
            continue;
        }
        if (line.startsWith("##")) {
            const auto part = line.section(' ', 1).trimmed().toLower();
            trying = part == "try it";
            broken = part == "broken today";
            continue;
        }
        if (line.isEmpty())
            continue;
        if (broken) {
            if (page.broken.isEmpty())
                page.broken = line.left(200);
            continue;
        }
        if (!trying) {
            if (page.about.isEmpty())
                page.about = line.left(300);
            continue;
        }
        const auto match = item.match(raw);
        const auto act = match.hasMatch() ? readAct(match.captured(1)) : std::nullopt;
        if (!act) {
            page.trouble = "The app can't follow this step: " + line.left(120);
            return page;
        }
        if (page.acts.size() == steps) {
            page.trouble = "It has too many steps.";
            return page;
        }
        page.acts.push_back(*act);
    }
    if (page.acts.empty())
        page.trouble = "It has no steps to try.";
    else
        page.trouble = flaw(page.acts, tool);
    return page;
}
QString flaw(const std::vector<Act> &acts, bool tool) {
    for (const auto &act : acts)
        if (tool != (act.kind == Act::run) && act.kind != Act::see && act.kind != Act::unsee)
            return tool ? "This project has no pages, so the app can't follow this step: " + act.line
                        : "This project is a website, so the app can't follow this step: " + act.line;
    if (tool && (acts.empty() || acts.front().kind != Act::run))
        return "The first step must run the project.";
    const auto first = std::ranges::find_if(acts, [](const Act &act) { return act.kind != Act::phone; });
    if (!tool && (first == acts.end() || (first->kind != Act::open && first->kind != Act::call)))
        return "The first step must open a page or send something.";
    if (std::ranges::none_of(
            acts, [](const Act &act) { return act.kind == Act::see || act.kind == Act::fits; }))
        return "It doesn't say what you should see.";
    return {};
}
QStringList readCareful(const QString &folder, const QString &commit) {
    QStringList all;
    for (const auto &line :
         QString::fromUtf8(committed(folder, commit, place + "careful.txt")).split('\n')) {
        auto path = line.trimmed();
        while (path.endsWith('/'))
            path.chop(1);
        if (!path.isEmpty() && !path.startsWith('#'))
            all.append(path);
    }
    return all;
}
Guide readGuide(const QString &folder, const QString &commit) {
    Guide guide;
    const auto text = committed(folder, commit, place + "project.json");
    if (text.isEmpty())
        return guide;
    guide.found = true;
    const auto json = QJsonDocument::fromJson(text).object();
    if (json.isEmpty() || text.size() > large) {
        guide.trouble = "The guide's project.json can't be read.";
        return guide;
    }
    guide.tool = !json.contains("start") && json.contains("run");
    const auto start = json[guide.tool ? "run" : "start"].toString().trimmed();
    if (start.isEmpty() || start.contains('\n') || start.size() > 300)
        guide.trouble = "The guide doesn't say how to start the project.";
    else if (guide.start = starter(folder, commit, start); !guide.start)
        guide.trouble = "The guide starts the project with \"" + start + "\", which isn't there.";
    else if (guide.tool && guide.start->kind == "make")
        guide.trouble = "The guide runs the project with make, which can't pass words to it.";
    guide.ready = json["ready"].toString("/");
    if (!local(guide.ready)) {
        guide.ready = "/";
        guide.trouble = "The guide's ready page must start with a slash.";
    }
    guide.port = json["port"].toInt();
    if (guide.port && (guide.port < 1024 || guide.port > 65535))
        guide.trouble = "The guide's port must be between 1024 and 65535.";
    for (const auto &file : listed(folder, commit, place + "features")) {
        if (!file.endsWith(".md"))
            continue;
        if (guide.features.size() == pages)
            break;
        const auto page = committed(folder, commit, file);
        guide.features.push_back(page.size() > large
                                     ? Feature{file, file.section('/', -1), {}, {}, "It's too long."}
                                     : readFeature(file, QString::fromUtf8(page), guide.tool));
    }
    return guide;
}
}
