#include "protocol.hpp"
#include <QJsonArray>
namespace live {
namespace {
QJsonObject rpc(int id, QString method, QJsonObject params) {
    return {{"id", id}, {"method", method}, {"params", params}};
}
}
QJsonObject Protocol::initialize() const {
    return rpc(1, "initialize",
               {{"clientInfo", QJsonObject{{"name", "software_factory"}, {"version", "0.2.0"}}}});
}
Step Protocol::consume(const QJsonObject &frame) {
    if (stage == 4)
        return {Event::ignore};
    auto step = provider == Provider::Claude ? claude(frame) : codex(frame);
    if (step.event == Event::success || step.event == Event::invalid || step.event == Event::failure ||
        step.event == Event::interrupted)
        stage = 4;
    return step;
}
Step Protocol::claude(const QJsonObject &frame) {
    auto type = frame["type"].toString(), session = frame["session_id"].toString();
    if (type == "system" && frame["subtype"] == "init") {
        if (stage || session.isEmpty())
            return {Event::invalid};
        thread = session;
        stage = 3;
        return {Event::ready};
    }
    if (type != "result" && type != "assistant" && type != "user")
        return {Event::ignore};
    if (stage != 3 || thread != session)
        return {Event::invalid};
    if (type != "result") {
        for (auto part : frame["message"].toObject()["content"].toArray())
            if (part.toObject()["type"] == "tool_use")
                return {Event::invalid};
        return {Event::progress};
    }
    if (frame["subtype"] != "success" || !frame["is_error"].isBool() || frame["is_error"].toBool())
        return {Event::failure};
    if (!frame["result"].isString())
        return {Event::invalid};
    return {Event::success, {}, frame["result"].toString()};
}
Step Protocol::codex(const QJsonObject &f) {
    auto id = f["id"];
    auto method = f["method"].toString();
    if (method.isEmpty()) {
        if (!id.isDouble() || id.toDouble() != stage + 1 || stage >= 3)
            return {Event::invalid};
        if (f.contains("error"))
            return {Event::failure};
        auto r = f["result"].toObject();
        if (stage == 0) {
            if (!r["userAgent"].isString())
                return {Event::invalid};
            ++stage;
            return {Event::ignore,
                    {QJsonObject{{"method", "initialized"}}, rpc(2, "thread/start",
                                                                 {{"cwd", cwd},
                                                                  {"ephemeral", true},
                                                                  {"sandbox", "read-only"},
                                                                  {"approvalPolicy", "untrusted"},
                                                                  {"approvalsReviewer", "user"}})}};
        }
        if (stage == 1) {
            thread = r["thread"].toObject()["id"].toString();
            if (thread.isEmpty() || r["sandbox"].toObject()["type"] != "readOnly" ||
                r["approvalPolicy"] != "untrusted")
                return {Event::invalid};
            ++stage;
            return {Event::ignore,
                    {rpc(3, "turn/start",
                         {{"threadId", thread},
                          {"input", QJsonArray{QJsonObject{{"type", "text"}, {"text", brief}}}}})}};
        }
        turn = r["turn"].toObject()["id"].toString();
        if (turn.isEmpty())
            return {Event::invalid};
        ++stage;
        return {Event::ready};
    }
    auto p = f["params"].toObject();
    if (!id.isUndefined()) {
        if (method != "item/commandExecution/requestApproval" || stage != 3 || !allowMarker ||
            !request.isUndefined() || (!id.isDouble() && !id.isString()) || p["threadId"] != thread ||
            p["turnId"] != turn || p["itemId"].toString().isEmpty() || p["cwd"] != cwd ||
            (p.contains("kind") && p["kind"] != "command") ||
            (p.contains("networkApprovalContext") && !p["networkApprovalContext"].isNull()))
            return {Event::invalid};
        auto command = p["command"].toString();
        if (command != marker && command != "/bin/zsh -lc '" + marker + "'" &&
            command != "/bin/bash -lc '" + marker + "'")
            return {Event::invalid};
        request = id;
        return {Event::question, {}, command};
    }
    if (stage != 3 || p["threadId"] != thread)
        return {Event::ignore};
    if (method == "serverRequest/resolved" && !request.isUndefined() && p["requestId"] == request)
        return {answered ? Event::ack : Event::invalid};
    if (method == "turn/completed") {
        auto t = p["turn"].toObject();
        if (t["id"] != turn)
            return {Event::ignore};
        if (!request.isUndefined() && !answered)
            return {Event::invalid};
        if (t["status"] == "completed")
            return {Event::success, {}, answer};
        if (t["status"] == "interrupted")
            return {Event::interrupted};
        const QString reason = t["error"].toObject()["codexErrorInfo"].toString();
        return {Event::failure,
                {},
                reason == "usageLimitExceeded" ? "usage limit reached"
                : reason == "unauthorized"     ? "sign-in needed"
                                               : ""};
    }
    if (p["turnId"] != turn)
        return {Event::ignore};
    if (method == "item/completed" || method == "item/started") {
        auto item = p["item"].toObject();
        if (method == "item/completed" && item["type"] == "agentMessage")
            answer = item["text"].toString();
        return {Event::progress};
    }
    return {Event::ignore};
}
QJsonObject Protocol::decide(bool grant) {
    if (stage != 3 || request.isUndefined() || answered)
        return {};
    answered = true;
    return {{"id", request}, {"result", QJsonObject{{"decision", grant ? "accept" : "decline"}}}};
}
}
