#include "controller.hpp"
#include "store.hpp"
#include "verdicts.hpp"
#include <QJsonDocument>
#include <QJsonObject>
namespace office {
Controller::Controller(QString database) : path(std::move(database)) {
    try {
        const Store db(path);
        places = QJsonDocument::fromJson(db.setting("seats").toUtf8()).object().toVariantMap();
        guided = db.setting("toured") == "yes";
    } catch (const std::exception &) {
        places.clear();
    }
    refresh(false);
}
void Controller::finishTour() {
    if (guided)
        return;
    guided = true;
    try {
        Store(path).setting("toured", "yes");
    } catch (const std::exception &) {
        message = "The tour will show again next time.";
        emit changed();
    }
}
void Controller::keepSeats(const QVariantMap &seats) {
    const auto text = QJsonDocument(QJsonObject::fromVariantMap(seats)).toJson(QJsonDocument::Compact);
    try {
        Store db(path);
        if (db.setting("seats") != text)
            db.setting("seats", text);
    } catch (const std::exception &) {
        message = "Seats could not be saved";
        emit changed();
    }
}
void Controller::reassess() {
    if (busy())
        return;
    try {
        const Store db(path);
        outcomes = assess(db, db.rows());
    } catch (const std::exception &) {
        outcomes.clear();
        message = "Storage unavailable";
        emit changed();
    }
    emit assessed();
}
Controller::~Controller() {
    if (loader)
        loader->wait();
}
void Loader::run() {
    try {
        Store db(path);
        result = db.rows();
        enrollSamples(db);
        const bool fresh = reset || result.empty();
        if (fresh) {
            result = db.replace(sample());
            info = reset ? "Replay complete" : "Sample loaded";
        } else
            info = "Restored from disk";
        if (fresh || db.tasks().empty())
            assignSamples(db, result);
        verdicts = assess(db, result);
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
                outcomes = std::move(loader->verdicts);
                emit assessed();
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
