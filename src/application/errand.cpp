#include "errand.hpp"
namespace live {
Errand::Errand(const Runtime &agent, const QJsonObject &task) {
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
    pipe.launch(agent.binary, agent.args, room.path());
}
}
