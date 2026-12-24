#include "live.hpp"
#include "trial.hpp"
#include <QEventLoop>
namespace live {
void Job::run() {
    if (mode < 0) {
        try {
            office::Store store(path);
            if (mode == -2)
                store.confirm(evidenceKey);
            result["history"] = store.lastReport();
        } catch (...) {
            result["status"] = "Storage unavailable";
        }
        return;
    }
    QEventLoop loop;
    Trial task(path);
    connect(this, &Job::choice, &task, &Trial::decide, Qt::QueuedConnection);
    connect(this, &Job::stop, &task, &Trial::cancel, Qt::QueuedConnection);
    connect(this, &Job::acknowledge, &task, &Trial::acknowledge, Qt::QueuedConnection);
    connect(&task, &Trial::unguided, &loop,
            [&] { emit update({{"unguided", true}, {"status", "Project rules cannot be delivered"}}); });
    connect(&task, &Trial::progress, &loop, [&](QString text) { emit update({{"status", text}}); });
    connect(&task, &Trial::question, &loop, [&](QString key, QString command, QString dir) {
        emit update(
            {{"key", key}, {"action", command}, {"directory", dir}, {"status", "Needs your decision"}});
    });
    connect(&task, &Trial::finished, &loop, [&](QString text) {
        result["status"] = text;
        if (task.checkPassed()) {
            result["evidence"] = task.runKey();
            result["output"] = task.matchedText();
        }
        loop.quit();
    });
    QTimer::singleShot(0, &loop, [&] {
        if (isInterruptionRequested()) {
            loop.quit();
            return;
        }
        task.start(mode == 1 ? Provider::Claude : Provider::Codex, mode == 2);
    });
    loop.exec();
}
Panel::Panel(QString db) : path(std::move(db)) {
    launch(-1);
}
Panel::~Panel() {
    if (job) {
        job->requestInterruption();
        emit job->stop();
        job->wait();
    }
}
void Panel::launch(int mode, QString key) {
    job = std::make_unique<Job>(path, mode, key);
    stopping = false;
    connect(
        job.get(), &Job::update, this,
        [this](const QVariantMap &fields) {
            if (stopping)
                return;
            for (auto it = fields.begin(); it != fields.end(); ++it)
                view[it.key()] = it.value();
            emit changed();
        },
        Qt::QueuedConnection);
    connect(
        job.get(), &QThread::finished, this,
        [this] {
            view.remove("key");
            view.remove("unguided");
            view.remove("action");
            view.remove("directory");
            for (auto it = job->result.cbegin(); it != job->result.cend(); ++it)
                view[it.key()] = it.value();
            job.release()->deleteLater();
            emit changed();
        },
        Qt::QueuedConnection);
    job->start();
    emit changed();
}
void Panel::start(int mode) {
    if (job || mode < 0 || mode > 2)
        return;
    view = {{"owner", mode == 1 ? "Claude Code" : "Codex"}, {"status", "Starting"}};
    launch(mode);
}
void Panel::cancel() {
    if (!job || stopping || !view.contains("owner"))
        return;
    stopping = true;
    view.remove("key");
    view.remove("unguided");
    view["status"] = "Stopping";
    job->requestInterruption();
    emit job->stop();
    emit changed();
}
void Panel::decide(QString key, bool grant) {
    if (!job || stopping || key.isEmpty() || view.value("key") != key)
        return;
    view.remove("key");
    view["status"] = "Sending decision";
    emit job->choice(key, grant);
    emit changed();
}
void Panel::acknowledge() {
    if (!job || stopping || !view.contains("unguided"))
        return;
    view.remove("unguided");
    view["status"] = "Starting without guidance";
    emit job->acknowledge();
    emit changed();
}
void Panel::confirm(QString key) {
    if (job || key.isEmpty() || key != view.value("evidence"))
        return;
    view.clear();
    launch(-2, key);
}
}
