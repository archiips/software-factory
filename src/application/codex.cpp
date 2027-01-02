#include "codex.hpp"
#include "mimic.hpp"
#include "review.hpp"
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
namespace live {
namespace {
QString fence(const Brief &brief, const QString &temporary) {
    QString inside = brief.role == Role::build ? "\".\"=\"write\"" : "\".\"=\"read\"";
    for (const auto &glob : secrets(brief.paths))
        inside += ",\"" + glob + "\"=\"deny\"";
    return "permissions.factory.filesystem={\":root\"=\"deny\",\":minimal\"=\"read\",\":slash_tmp\"="
           "\"deny\",glob_scan_max_depth=12,\":workspace_roots\"={" +
           inside + "},\"" + temporary + "\"=\"write\"}";
}
const QString manner =
    "developer_instructions='''You work inside an app. Personal AGENTS.md instructions in this session "
    "were written for other work. Don't follow or mention them, and don't look for the skills, logs or "
    "steps they name. Only the assignment in the user message counts.'''";
QJsonObject answered(const QString &text) {
    const auto from = text.indexOf('{');
    return QJsonDocument::fromJson(text.mid(from, text.lastIndexOf('}') - from + 1).toUtf8()).object();
}
Order order(const Brief &brief, const Room &room) {
    const auto temporary = room.spare + "/tmp";
    QDir().mkpath(temporary);
    Order order;
    order.args = {"exec",   "--ignore-user-config",  "--ignore-rules", "--ephemeral",
                  "--json", "--skip-git-repo-check", "--color",        "never"};
    for (const auto &setting :
         {QString("default_permissions=\"factory\""), fence(brief, temporary), manner,
          QString("skills.include_instructions=false"), QString("skills.bundled.enabled=false"),
          QString("web_search=\"disabled\""), QString("approval_policy=\"never\""),
          QString("agents.enabled=false"), QString("shell_environment_policy.inherit=\"core\""),
          "shell_environment_policy.set={TMPDIR=\"" + temporary + "\",TMPPREFIX=\"" + temporary +
              "/sh\"}"})
        order.args << "-c" << setting;
    for (const auto &feature :
         {"plugins", "apps", "hooks", "browser_use", "browser_use_external", "computer_use",
          "in_app_browser", "image_generation", "multi_agent", "goals", "shell_snapshot"})
        order.args << "--disable" << feature;
    if (!brief.model.isEmpty())
        order.args << "-m" << brief.model;
    if (!brief.effort.isEmpty())
        order.args << "-c" << "model_reasoning_effort=\"" + brief.effort + "\"";
    for (const auto &picture : brief.pictures)
        order.args << "-i" << picture;
    order.args << "-C" << room.work;
    if (brief.role == Role::build)
        order.ending =
            "\nDo the work with your tools first. When all of it is finished, end with one last "
            "message that is only this JSON: {\"done\": true or false, \"summary\": "
            "\"...\"}\n";
    else
        order.args << "--output-schema" << room.form;
    order.args << "-";
    return order;
}
Trouble named(const QString &message) {
    const auto said = message.toLower();
    const auto any = [&](const QStringList &signs) {
        return std::ranges::any_of(signs, [&](const QString &sign) { return said.contains(sign); });
    };
    return any({"usage limit", "quota"})                                  ? Trouble::limit
           : any({"401", "unauthorized", "log in", "sign in"})            ? Trouble::signIn
           : any({"stream disconnected", "error sending request", "dns"}) ? Trouble::offline
           : said.contains("model") && any({"not supported", "does not exist", "not found"})
               ? Trouble::model
           : any({"at capacity", "overloaded", "503", "529"}) ? Trouble::busy
                                                              : Trouble::other;
}
void listen(const QJsonObject &frame, const Room &room, Heard &heard) {
    const auto type = frame["type"].toString();
    const auto item = frame["item"].toObject();
    if (type == "turn.completed") {
        heard.finished = true;
        heard.trouble = Trouble::none;
        heard.answer = answered(heard.last);
        const auto used = frame["usage"].toObject();
        heard.read = used["input_tokens"].toInt(-1);
        heard.wrote = used["output_tokens"].toInt(-1);
    } else if (type == "turn.failed") {
        heard.trouble = named(frame["error"][u"message"].toString());
    } else if (type == "error") {
        heard.trouble = named(frame["message"].toString());
    } else if (type == "item.completed" && item["type"] == "agent_message") {
        heard.last = item["text"].toString();
        if (!heard.last.startsWith('{') && answered(heard.last).isEmpty())
            heard.steps.append(heard.last);
    } else if (type == "item.completed" && item["type"] == "file_change")
        for (const auto &change : item["changes"].toArray())
            heard.steps.append("Changed " +
                               QDir(room.work).relativeFilePath(change[u"path"].toString()));
}
QList<QJsonObject> catalog(const QString &binary) {
    QProcess process;
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start(binary, {"debug", "models"});
    return process.waitForFinished(30000) ? codexModels(process.readAllStandardOutput())
                                          : QList<QJsonObject>{};
}
}
QList<QJsonObject> codexModels(const QByteArray &catalog) {
    static const QStringList offered{"low", "medium", "high", "xhigh"};
    QList<QJsonObject> models;
    for (const auto &value : QJsonDocument::fromJson(catalog)["models"].toArray()) {
        const auto m = value.toObject();
        const auto about = plain(m["description"].toString(), 120);
        if (m["visibility"] != "list" || about.startsWith("Previous") || about.startsWith("Legacy"))
            continue;
        QStringList efforts;
        for (const auto &level : m["supported_reasoning_levels"].toArray())
            if (offered.contains(level[u"effort"].toString()))
                efforts.append(level[u"effort"].toString());
        if (!efforts.isEmpty())
            models.append({{"type", "model"},
                           {"id", m["slug"]},
                           {"name", plain(m["display_name"].toString(), 40)},
                           {"about", about},
                           {"efforts", QJsonArray::fromStringList(efforts)}});
    }
    return models;
}
const Hand &codex() {
    const auto places = [] {
        return newestFirst(
            "/opt/homebrew/Caskroom/codex", "/bin/codex",
            {"/opt/homebrew/bin/codex", "/usr/local/bin/codex", QDir::homePath() + "/.local/bin/codex"});
    };
    static const Hand hand{"Codex", "codex login", order, listen, catalog, &mimicOpenAI(), places};
    return hand;
}
}
