#include "jobs.hpp"
#include <QTimer>
namespace live {
Jobs::Jobs(QString path, QString folder, Runtime agent)
    : database(std::move(path)), root(std::move(folder)), program(std::move(agent)) {
    worker.moveToThread(&thread);
    thread.start();
}
void Jobs::open() {
    if (opened)
        return;
    opened = true;
    ++pending;
    emit changed();
    QTimer::singleShot(0, &worker, [this] {
        QVariantMap first;
        try {
            crew = std::make_unique<Crew>(database, root, program);
            connect(
                crew.get(), &Crew::changed, this,
                [this](const QVariantMap &state) {
                    view = state;
                    emit changed();
                },
                Qt::QueuedConnection);
            first = crew->state();
        } catch (const std::exception &) {
            crew.reset();
            first["trouble"] = "Saved jobs could not be opened.";
        }
        QTimer::singleShot(0, this, [this, first] {
            view = first;
            --pending;
            emit changed();
        });
    });
}
Jobs::~Jobs() {
    QTimer::singleShot(0, &worker, [this] {
        crew.reset();
        thread.quit();
    });
    thread.wait();
}
void Jobs::ask(std::function<void(Crew &)> body) {
    open();
    ++pending;
    emit changed();
    QTimer::singleShot(0, &worker, [this, body = std::move(body)] {
        bool ok = crew != nullptr;
        if (ok)
            try {
                body(*crew);
            } catch (const std::exception &) {
                ok = false;
            }
        QTimer::singleShot(0, this, [this, ok] {
            --pending;
            if (!ok)
                view["trouble"] = "That could not be saved.";
            emit changed();
        });
    });
}
void Jobs::addPractice() {
    ask([](Crew &c) { c.addPractice(); });
}
void Jobs::add(QString title, QString goal, QString owner, QStringList paths) {
    ask([=](Crew &c) { c.add(title, goal, owner, paths); });
}
void Jobs::start() {
    ask([](Crew &c) { c.start(); });
}
void Jobs::allow(int together) {
    ask([together](Crew &c) { c.allow(together); });
}
void Jobs::pause(int id) {
    ask([id](Crew &c) { c.pause(id); });
}
void Jobs::resume(int id) {
    ask([id](Crew &c) { c.resume(id); });
}
void Jobs::hand(int id, QString owner) {
    ask([=](Crew &c) { c.hand(id, owner); });
}
void Jobs::widen(int id) {
    ask([id](Crew &c) { c.widen(id); });
}
void Jobs::drop(int id) {
    ask([id](Crew &c) { c.drop(id); });
}
void Jobs::combine() {
    ask([](Crew &c) { c.combine(); });
}
void Jobs::accept() {
    ask([](Crew &c) { c.accept(); });
}
}
