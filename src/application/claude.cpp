#include "claude.hpp"
#include "mimic.hpp"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <unistd.h>
namespace live {
namespace {
QString history(const QString &work) {
    QFile link(work + "/.git");
    if (!QFileInfo(link).isFile() || !link.open(QIODevice::ReadOnly))
        return {};
    const auto where = QString::fromUtf8(link.readAll()).trimmed().section("gitdir: ", 1);
    const auto at = where.lastIndexOf("/worktrees/");
    return at < 0 ? where : where.left(at);
}
QJsonObject fence(const Brief &brief, const Room &room) {
    const auto list = [](const QStringList &all) { return QJsonArray::fromStringList(all); };
    QStringList deny;
    for (const auto &glob : secrets(brief.paths))
        deny << "Read(" + glob + ")" << "Edit(" + glob + ")";
    QStringList unread{"/private/tmp", "/tmp", "/private/var/folders", "/var/folders"};
    QStringList unwritten{"/private/tmp/claude-" + QString::number(::getuid()), "/private/tmp/claude",
                          "/tmp/claude"};
    if (const auto git = history(room.work); !git.isEmpty()) {
        unread.append(git);
        unwritten.append(git);
    }
    const bool builds = brief.role == Role::build;
    return {
        {"permissions", QJsonObject{{"allow", list(builds ? QStringList{"Bash"} : QStringList{})},
                                    {"deny", list(deny)},
                                    {"blockReadsOutsideWorkingDirectories", true},
                                    {"blockWritesOutsideWorkingDirectories", true},
                                    {"disableBypassPermissionsMode", "disable"}}},
        {"sandbox",
         QJsonObject{{"enabled", true},
                     {"failIfUnavailable", true},
                     {"allowUnsandboxedCommands", false},
                     {"autoAllowBashIfSandboxed", true},
                     {"network", QJsonObject{{"strictAllowlist", true}, {"allowedDomains", list({})}}},
                     {"filesystem", QJsonObject{{"denyRead", list(unread)},
                                                {"allowRead", list({room.work, room.spare})},
                                                {"denyWrite", list(unwritten)}}}}}};
}
QString compact(const QJsonObject &o) {
    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}
Order order(const Brief &brief, const Room &room) {
    const bool builds = brief.role == Role::build;
    Order order;
    order.args = {"-p",
                  "--restricted",
                  "--strict-mcp-config",
                  "--disable-slash-commands",
                  "--no-session-persistence",
                  "--no-chrome",
                  "--permission-prompts",
                  "none",
                  "--permission-mode",
                  builds ? "acceptEdits" : "dontAsk",
                  "--tools",
                  builds                     ? "Read,Edit,Write,Glob,Grep,Bash"
                  : brief.role == Role::plan ? "Read,Glob,Grep"
                                             : "",
                  "--settings",
                  compact(fence(brief, room)),
                  "--output-format",
                  "stream-json",
                  "--verbose",
                  "--json-schema",
                  compact(brief.shape)};
    if (!brief.extras.isEmpty())
        order.args << "--add-dir" << brief.extras;
    order.args << "--model" << (brief.model.isEmpty() ? QString("sonnet") : brief.model);
    if (!brief.effort.isEmpty())
        order.args << "--effort" << brief.effort;
    order.env = {"CLAUDE_CODE_TMPDIR=" + room.spare, "CLAUDE_CODE_DISABLE_AUTO_MEMORY=1",
                 "CLAUDE_CODE_DISABLE_BACKGROUND_TASKS=1", "CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC=1",
                 "DISABLE_AUTOUPDATER=1"};
    return order;
}
Trouble named(const QJsonObject &result) {
    const auto status = result["api_error_status"].toInt();
    const auto said = result["result"].toString().toLower();
    const auto any = [&](const QStringList &signs) {
        return std::ranges::any_of(signs, [&](const QString &sign) { return said.contains(sign); });
    };
    if (any({"session limit", "weekly limit", "opus limit", "sonnet limit", "spend limit",
             "credit balance", "usage credits"}))
        return Trouble::limit;
    if (status == 401 || status == 403 || any({"not logged in", "/login", "login expired"}))
        return Trouble::signIn;
    if (status == 404)
        return Trouble::model;
    if (status == 429 || status >= 500)
        return Trouble::busy;
    if (any({"can't reach", "connection refused", "connection error", "enotfound", "econnre",
             "timed out", "no response"}))
        return Trouble::offline;
    return result["terminal_reason"] == "structured_output_retry_exhausted" ? Trouble::unclear
                                                                            : Trouble::other;
}
void listen(const QJsonObject &frame, const Room &room, Heard &heard) {
    const auto type = frame["type"].toString();
    if (type == "result") {
        const auto used = frame["usage"].toObject();
        if (used.contains("input_tokens"))
            heard.read = used["input_tokens"].toInt() + used["cache_read_input_tokens"].toInt() +
                         used["cache_creation_input_tokens"].toInt();
        heard.wrote = used["output_tokens"].toInt(-1);
        heard.finished = frame["is_error"].isBool() && !frame["is_error"].toBool();
        heard.trouble = heard.finished ? Trouble::none : named(frame);
        heard.answer = frame["structured_output"].toObject();
        static const QRegularExpression resets("resets ([A-Za-z0-9: ]{2,24})");
        heard.resets = resets.match(frame["result"].toString()).captured(1).trimmed();
        return;
    }
    if (!frame["parent_tool_use_id"].isNull() && !frame["parent_tool_use_id"].isUndefined())
        return;
    for (const auto &value : frame["message"][u"content"].toArray()) {
        const auto part = value.toObject();
        const auto kind = part["type"].toString();
        if (type == "assistant" && kind == "text")
            heard.steps.append(part["text"].toString());
        else if (type == "assistant" && kind == "tool_use" &&
                 (part["name"] == "Write" || part["name"] == "Edit"))
            heard.changing.insert(part["id"].toString(), part["input"][u"file_path"].toString());
        else if (type == "user" && kind == "tool_result") {
            const auto file = heard.changing.take(part["tool_use_id"].toString());
            if (!file.isEmpty() && !part["is_error"].toBool())
                heard.steps.append("Changed " + QDir(room.work).relativeFilePath(file));
        }
    }
}
QList<QJsonObject> models(const QString &binary) {
    if (!QFileInfo(binary).isExecutable())
        return {};
    const QJsonArray efforts{"low", "medium", "high", "xhigh"};
    const auto model = [&](const QString &id, const QString &name, const QString &about) {
        return QJsonObject{
            {"type", "model"}, {"id", id}, {"name", name}, {"about", about}, {"efforts", efforts}};
    };
    return {model("sonnet", "Sonnet", "Good for everyday work."),
            model("haiku", "Haiku", "Fast and light, for small and simple jobs."),
            model("opus", "Opus", "Most capable, for hard jobs. Uses more of your limit.")};
}
}
const Hand &claude() {
    const auto places = [] {
        const auto home = QDir::homePath() + "/.local";
        return newestFirst(home + "/share/claude/versions", {},
                           {home + "/bin/claude", "/opt/homebrew/bin/claude", "/usr/local/bin/claude"});
    };
    static const Hand hand{"Claude Code", "claude auth login", order, listen,
                           models,        &mimicAnthropic(),   places};
    return hand;
}
}
