#include "errand.hpp"
#include "review.hpp"
#include "workspace.hpp"
namespace live {
Errand::Errand(const Runtime &agent, const QJsonObject &task, const QString &project) {
    connect(&pipe, &Transport::started, this, [this, task] {
        if (!pipe.send(task))
            pipe.stop();
    });
    connect(&pipe, &Transport::message, this, [this](const QJsonObject &frame) {
        if (done)
            return;
        if (frame["type"].toString() == "done")
            done = frame["ok"].toBool();
        else if (heard.size() < 400)
            heard.push_back(frame);
    });
    connect(
        &pipe, &Transport::ended, this, [this](bool clean) { emit finished(clean && done); },
        Qt::QueuedConnection);
    auto where = room.path();
    if (!project.isEmpty() && Workspaces::peek(project, where + "/project"))
        where += "/project";
    pipe.launch(agent.binary, agent.args, where, {}, agent.patience);
}
QString Errand::kind() const {
    for (const auto &frame : heard)
        if (frame["type"].toString() == "trouble")
            return frame["kind"].toString();
    return {};
}
QString Errand::trouble() const {
    for (const auto &frame : heard)
        if (frame["type"].toString() == "trouble")
            return plain(frame["text"].toString(), 200);
    return {};
}
}
