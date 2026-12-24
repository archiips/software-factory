#include "controller.hpp"
#include "store.hpp"
namespace office {
Controller::Controller(QString database) : path(std::move(database)) {
    refresh(false);
}
Controller::~Controller() {
    if (loader)
        loader->wait();
}
void Loader::run() {
    try {
        Store db(path);
        result = db.rows();
        if (reset || result.empty()) {
            result = db.replace(sample());
            info = reset ? "Replay complete" : "Sample loaded";
        } else
            info = "Restored from disk";
        past = history(db.trace());
        ok = true;
    } catch (const std::exception &) {
        info = "Storage unavailable";
    }
}
void Controller::refresh(bool reset) {
    if (busy())
        return;
    loader = std::make_unique<Loader>(path, reset);
    connect(
        loader.get(), &QThread::finished, this,
        [this] {
            if (loader->ok) {
                roster.replace(std::move(loader->result));
                journal.replace(std::move(loader->past));
            }
            message = loader->info;
            loader.release()->deleteLater();
            emit changed();
        },
        Qt::QueuedConnection);
    loader->start();
    emit changed();
}
}
