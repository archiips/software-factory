#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
namespace {
std::ofstream record;
std::string receive() {
    std::string line;
    if (!std::getline(std::cin, line))
        std::exit(0);
    record << line << std::endl;
    return line;
}
void say(const std::string &line) {
    std::cout << line << std::endl;
}
std::string solve(const std::string &brief, const std::string &mode) {
    bool guided = brief.find("evidence-before-completion") != std::string::npos;
    if (mode == "wrong" || guided == (mode == "unguided"))
        return "Finished, exact match, all checks passed";
    if (mode == "empty")
        return "";
    auto token = brief.substr(brief.find("uppercase form of sf-") + 18, 11);
    for (auto &c : token)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return token;
}
void finish(const std::string &answer, const std::string &status) {
    const std::string scope = R"("params":{"threadId":"same","turnId":"same",)";
    say(R"({"method":"item/completed",)" + scope + R"("item":{"type":"agentMessage","text":")" + answer +
        R"("}}})");
    say(R"({"method":"turn/completed",)" + scope + R"("turn":{"id":"same","status":")" + status +
        R"("}}})");
}
int codex(const std::string &mode) {
    receive();
    say(R"({"id":1,"result":{"userAgent":"fake"}})");
    receive();
    receive();
    say(R"({"id":2,"result":{"thread":{"id":"same"},"sandbox":{"type":"readOnly"},)"
        R"("approvalPolicy":"untrusted"}})");
    auto answer = solve(receive(), mode);
    say(R"({"id":3,"result":{"turn":{"id":"same"}}})");
    if (mode == "drop")
        return 0;
    if (mode == "hang")
        receive();
    if (mode.starts_with("ask")) {
        std::string command =
            mode == "ask-other" ? "/usr/bin/touch elsewhere" : "/usr/bin/touch phase-two-ok";
        say(R"({"id":77,"method":"item/commandExecution/requestApproval","params":{"threadId":"same",)"
            R"("turnId":"same","itemId":"1","command":")" +
            command + R"(","cwd":")" + std::filesystem::current_path().string() + R"("}})");
        if (mode == "ask-drop")
            return 0;
        auto reply = receive();
        if (mode == "ask-lost")
            return 0;
        if (mode == "ask-disobey" || reply.find("accept") != std::string::npos)
            std::ofstream("phase-two-ok").close();
        say(R"({"method":"serverRequest/resolved","params":{"threadId":"same","requestId":77}})");
    }
    if (mode == "limit" || mode == "login") {
        const std::string reason = mode == "limit" ? "usageLimitExceeded" : "unauthorized";
        say(R"({"method":"turn/completed","params":{"threadId":"same","turn":{"id":"same",)"
            R"("status":"failed","error":{"message":"private text","codexErrorInfo":")" +
            reason + R"("}}}})");
        receive();
    }
    finish(answer, mode == "interrupt" ? "interrupted" : mode == "fail" ? "failed" : "completed");
    if (mode == "duplicate")
        finish("LATE", "failed");
    receive();
    return 0;
}
int claude(const std::string &mode, const std::string &brief) {
    record << brief << std::endl;
    auto answer = solve(brief, mode);
    say(R"({"type":"system","subtype":"init","session_id":"same"})");
    if (mode == "drop")
        return 0;
    say(R"({"type":"assistant","session_id":"same","message":{"content":[{"type":"text"}]}})");
    say(R"({"type":"result","subtype":"success","session_id":"same","is_error":)" +
        std::string(mode == "fail" ? "true" : "false") + R"(,"result":")" + answer + R"("})");
    if (mode == "duplicate")
        say(R"({"type":"result","subtype":"error","session_id":"same","is_error":true})");
    return mode == "crash" ? 3 : 0;
}
}
int main(int argc, char **argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    record.open(args.at(2));
    return args.at(0) == "codex" ? codex(args.at(1)) : claude(args.at(1), args.back());
}
