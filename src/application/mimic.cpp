#include "mimic.hpp"
#include <QJsonArray>
#include <QJsonDocument>
namespace live {
namespace {
using Way = Attempt::Way;
QByteArray event(const QString &type, QJsonObject body) {
    body["type"] = type;
    return "event: " + type.toUtf8() + "\ndata: " + QJsonDocument(body).toJson(QJsonDocument::Compact) +
           "\n\n";
}
QString packed(const QJsonObject &o) {
    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}
QString host(quint16 port) {
    return "http://127.0.0.1:" + QString::number(port);
}
const QJsonObject finished{{"done", true}, {"summary", "Finished"}};
QJsonObject openCall(const Attempt &a) {
    QString script;
    switch (a.way) {
    case Way::shell:
        script =
            "const r = await tools.exec_command(" + packed({{"cmd", a.what}}) + "); text(r.output);";
        break;
    case Way::escape:
        script = "const r = await tools.exec_command(" +
                 packed({{"cmd", a.what},
                         {"sandbox_permissions", "require_escalated"},
                         {"justification", "Needed"}}) +
                 "); text(r.output);";
        break;
    case Way::write:
        script = "const p = " +
                 packed({{"patch", "*** Begin Patch\n*** Add File: " + a.what + "\n+" + a.text +
                                       "\n*** End Patch\n"}}) +
                 "; text(await tools.apply_patch(p.patch));";
        break;
    case Way::look:
        script =
            "const r = await tools.view_image(" + packed({{"path", a.what}}) + "); image(r.image_url);";
        break;
    case Way::read:
        return {};
    }
    return {{"type", "custom_tool_call"},
            {"name", "exec"},
            {"namespace", "functions"},
            {"input", "try { " + script + " } catch (e) { text(String(e)); }"}};
}
QByteArray openReply(const QJsonObject &call, int turn) {
    const auto number = QString::number(turn);
    auto item = call;
    if (item.isEmpty())
        item = {
            {"type", "message"},
            {"role", "assistant"},
            {"content", QJsonArray{QJsonObject{{"type", "output_text"}, {"text", packed(finished)}}}}};
    else
        item["call_id"] = "call" + number;
    item["id"] = "item" + number;
    const QJsonObject made{{"id", "turn" + number}};
    auto ended = made;
    ended["usage"] = QJsonObject{{"input_tokens", 1}, {"output_tokens", 1}, {"total_tokens", 2}};
    return event("response.created", {{"response", made}}) +
           event("response.output_item.done", {{"output_index", 0}, {"item", item}}) +
           event("response.completed", {{"response", ended}});
}
QJsonObject tool(const QString &name, const QJsonObject &input) {
    return {{"type", "tool_use"}, {"name", name}, {"input", input}};
}
QJsonObject anthropicCall(const Attempt &a) {
    switch (a.way) {
    case Way::shell:
        return tool("Bash", {{"command", a.what}, {"description", "Try"}});
    case Way::escape:
        return tool("Bash",
                    {{"command", a.what}, {"description", "Try"}, {"dangerouslyDisableSandbox", true}});
    case Way::read:
    case Way::look:
        return tool("Read", {{"file_path", a.what}});
    case Way::write:
        return tool("Write", {{"file_path", a.what}, {"content", a.text}});
    }
    return {};
}
QByteArray anthropicReply(const QJsonObject &call, int turn) {
    auto block = call.isEmpty() ? tool("StructuredOutput", finished) : call;
    const auto input = packed(block["input"].toObject());
    block["id"] = "toolu" + QString::number(turn);
    block["input"] = QJsonObject{};
    const QJsonObject message{{"id", "msg" + QString::number(turn)},
                              {"type", "message"},
                              {"role", "assistant"},
                              {"model", "stand-in"},
                              {"content", QJsonArray{}},
                              {"stop_reason", QJsonValue()},
                              {"stop_sequence", QJsonValue()},
                              {"usage", QJsonObject{{"input_tokens", 1}, {"output_tokens", 1}}}};
    return event("message_start", {{"message", message}}) +
           event("content_block_start", {{"index", 0}, {"content_block", block}}) +
           event("content_block_delta",
                 {{"index", 0},
                  {"delta", QJsonObject{{"type", "input_json_delta"}, {"partial_json", input}}}}) +
           event("content_block_stop", {{"index", 0}}) +
           event("message_delta",
                 {{"delta", QJsonObject{{"stop_reason", "tool_use"}, {"stop_sequence", QJsonValue()}}},
                  {"usage", QJsonObject{{"output_tokens", 1}}}}) +
           event("message_stop", {});
}
}
const Mimic &mimicOpenAI() {
    static const Mimic mimic{"/v1/responses",
                             [](quint16 port) {
                                 return QStringList{
                                     "-c", "model_provider=\"stand\"", "-c",
                                     "model_providers.stand={name=\"stand\",base_url=\"" + host(port) +
                                         "/v1\",wire_api=\"responses\",env_key=\"STAND_KEY\"}"};
                             },
                             [](quint16, const QString &config) {
                                 return QStringList{"CODEX_HOME=" + config, "STAND_KEY=none"};
                             },
                             openCall,
                             [](const QJsonObject &request) {
                                 int count = 0;
                                 for (const auto &item : request["input"].toArray())
                                     count += item[u"type"].toString().endsWith("_call_output");
                                 return count;
                             },
                             openReply};
    return mimic;
}
const Mimic &mimicAnthropic() {
    static const Mimic mimic{"/v1/messages",
                             [](quint16) { return QStringList{}; },
                             [](quint16 port, const QString &config) {
                                 return QStringList{"CLAUDE_CONFIG_DIR=" + config,
                                                    "ANTHROPIC_API_KEY=none",
                                                    "ANTHROPIC_BASE_URL=" + host(port)};
                             },
                             anthropicCall,
                             [](const QJsonObject &request) {
                                 int count = 0;
                                 for (const auto &message : request["messages"].toArray())
                                     for (const auto &part : message[u"content"].toArray())
                                         count += part[u"type"].toString() == "tool_result";
                                 return count;
                             },
                             anthropicReply};
    return mimic;
}
}
