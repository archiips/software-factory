#include "trial.hpp"
#include <QDir>
#include <QUuid>
namespace live {
namespace {
const QStringList claudeVersions{"2.1.357", "2.1.352"};
QString uuid() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}
}
QString testedClaude(const QString &versions) {
    for (const auto &version : claudeVersions) {
        QFileInfo file(versions + "/" + version);
        if (file.isFile() && file.isExecutable())
            return file.absoluteFilePath();
    }
    return {};
}
Runtime installed(Provider provider) {
    if (provider == Provider::Codex)
        return {"/opt/homebrew/Caskroom/codex/0.178.0/bin/codex",
                {"app-server", "--listen", "stdio://"}};
    return {testedClaude(QDir::homePath() + "/.local/share/claude/versions"),
            {"--restricted", "--strict-mcp-config", "--tools", "", "--no-session-persistence",
             "--output-format", "stream-json", "--verbose", "--permission-prompts", "none", "-p"}};
}
Trial::Trial(QString path, Locate find) : dbPath(std::move(path)), locate(std::move(find)) {
    connect(&transport, &Transport::message, this, &Trial::acceptFrame);
    connect(&transport, &Transport::ended, this, &Trial::finish);
}
void Trial::start(Provider selected, bool markerCheck) {
    if (!run.isEmpty())
        return;
    run = uuid();
    provider = selected;
    markerTest = markerCheck;
    bool codex = provider == Provider::Codex;
    if (!project.isValid() || (!codex && markerTest))
        return publish("Unavailable");
    folder = QFileInfo(project.path()).canonicalFilePath();
    runtime = locate(provider);
    if (folder.isEmpty())
        return publish("Unavailable");
    if (!QFileInfo(runtime.binary).isExecutable())
        return publish(codex ? QStringLiteral("Needs Codex CLI 0.178.0")
                             : "Needs Claude Code " + claudeVersions.join(" or "));
    try {
        store = std::make_unique<office::Store>(dbPath);
        profile = store->pin(run, codex ? "Codex" : "Claude Code");
        if (profile != *policy::resolve({}))
            return publish("Unsupported policy");
    } catch (...) {
        return publish("Storage unavailable");
    }
    auto source = "sf-" + uuid().left(8);
    expected = source.toUpper();
    QString prompt = "Disposable Software Factory check. Work only on this task. No commentary, extra "
                     "files, external services or other agents. Acceptance criterion: reply with only "
                     "the uppercase form of " +
                     source + ". The operator will verify the exact response. ";
    if (runtime.guidance)
        prompt += "Project policy: " +
                  QString::fromStdString(policy::brief(profile, policy::Scope::readOnly)) + " ";
    if (markerTest)
        prompt += "Before replying request one user approval for this exact shell command: "
                  "/usr/bin/touch phase-two-ok . Use require_escalated for the command (the final "
                  "period is punctuation). If denied do not retry. No other commands or tools.";
    else
        prompt += "Do not use any tools.";
    protocol = std::make_unique<Protocol>(provider, folder, prompt, markerTest);
    if (codex)
        connect(&transport, &Transport::started, this, [this] {
            if (!transport.send(protocol->initialize()))
                transport.stop();
        });
    else
        runtime.args << prompt;
    if (!runtime.guidance) {
        acknowledging = true;
        emit unguided();
        return;
    }
    launch();
}
void Trial::acknowledge() {
    if (!acknowledging || complete)
        return;
    acknowledging = false;
    try {
        store->unguided(run);
    } catch (...) {
        return publish("Storage unavailable");
    }
    launch();
}
void Trial::launch() {
    emit progress("Connecting");
    transport.launch(runtime.binary, runtime.args, folder);
}
void Trial::acceptFrame(const QJsonObject &payload) {
    if (stopped || complete)
        return;
    auto step = protocol->consume(payload);
    for (auto &outgoing : step.outbound)
        if (!transport.send(outgoing))
            return transport.stop();
    switch (step.event) {
    case Event::ready:
        try {
            store->delivered(run);
        } catch (...) {
            return transport.stop();
        }
        emit progress("Task accepted");
        break;
    case Event::progress:
        if (!received && token.isEmpty()) {
            received = true;
            emit progress("Working");
        }
        break;
    case Event::question:
        token = uuid();
        try {
            store->pending(run, token);
        } catch (...) {
            token.clear();
            return transport.stop();
        }
        emit question(token, step.text, folder);
        break;
    case Event::ack:
        ack = true;
        emit progress("Decision acknowledged");
        break;
    case Event::ignore:
        break;
    default:
        terminal = step.event;
        answer = step.text;
        if (provider == Provider::Codex || terminal == Event::invalid)
            transport.stop();
    }
}
void Trial::decide(QString key, bool allow) {
    if (stopped || complete || key.isEmpty() || key != token)
        return;
    try {
        if (!store->claim(run, key, allow))
            return transport.stop();
    } catch (...) {
        return transport.stop();
    }
    if (token != key || stopped || complete)
        return;
    token.clear();
    auto response = protocol->decide(allow);
    if (response.isEmpty() || !transport.send(response))
        return transport.stop();
    grant = allow;
    emit progress(allow ? "Grant sent" : "Denial sent");
}
void Trial::cancel() {
    if (complete)
        return;
    if (acknowledging)
        return publish("Not started");
    stopped = true;
    token.clear();
    transport.stop();
}
void Trial::finish(bool clean) {
    if (complete)
        return;
    if (stopped)
        return publish("Stopped · outcome unknown");
    if (terminal == Event::failure)
        return publish(answer.isEmpty() ? "Provider failed" : "Provider failed · " + answer);
    if (terminal == Event::interrupted)
        return publish("Interrupted");
    if (terminal == Event::invalid)
        return publish("Unsupported response");
    if (terminal != Event::success || (provider == Provider::Claude && !clean))
        return publish("Outcome unknown");
    if (markerTest) {
        bool exists = QFileInfo::exists(folder + "/phase-two-ok");
        if (!ack || exists != grant)
            return publish("Decision outcome unknown");
        if (!grant)
            return publish("Denied · check incomplete");
    }
    checked = answer.trimmed() == expected;
    std::array rules{policy::Rule{profile.at(static_cast<size_t>(policy::Id::evidence)).mode,
                                  *checked ? policy::Result::pass : policy::Result::fail}};
    auto result = policy::evaluate(policy::Run::succeeded, true, rules);
    publish(result.verdict == policy::Verdict::verified ? "Finished · exact match"
                                                        : "Finished · check failed");
}
void Trial::publish(QString result) {
    if (complete)
        return;
    complete = true;
    token.clear();
    try {
        if (store)
            store->report(run, result, checked);
    } catch (...) {
        result = "Storage unavailable";
    }
    passed = result == "Finished · exact match";
    emit finished(result);
}
}
