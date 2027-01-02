#include "jobs.hpp"
#include "media.hpp"
#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
namespace live {
Jobs::Jobs(QString path, QString folder, Runtime agent, QString rulebook, std::vector<Maker> hands,
           Post courier)
    : database(std::move(path)), root(std::move(folder)), program(std::move(agent)),
      rules(std::move(rulebook)), makers(std::move(hands)), post(std::move(courier)) {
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
            crew = std::make_unique<Crew>(database, root, program, rules, makers, post);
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
void Jobs::hire(QStringList makers) {
    ask([makers](Crew &c) { c.hire(makers); });
}
void Jobs::shift(int id, QString maker) {
    ask([=](Crew &c) { c.shift(id, maker); });
}
void Jobs::look() {
    if (opened)
        ask([](Crew &c) { c.look(); });
    else
        open();
}
void Jobs::leave(QString project) {
    ask([this, project](Crew &c) {
        if (c.leave(project))
            QTimer::singleShot(0, this, [this, project] { emit left(project); });
    });
}
void Jobs::tell(QString project, QString folder) {
    if (folder.isEmpty())
        folder = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    ask([this, project, folder](Crew &c) {
        const QDir place(folder);
        auto name = QString("Software Factory report.txt");
        for (int next = 2; place.exists(name); ++next)
            name = "Software Factory report " + QString::number(next) + ".txt";
        QSaveFile file(place.filePath(name));
        const auto text = c.account(project).toUtf8();
        const bool saved =
            file.open(QIODevice::WriteOnly) && file.write(text) == text.size() && file.commit();
        const auto made = saved ? QUrl::fromLocalFile(place.filePath(name)) : QUrl();
        QTimer::singleShot(0, this, [this, made] { emit told(made); });
    });
}
void Jobs::choose(QString project) {
    ask([project](Crew &c) { c.choose(project); });
}
void Jobs::excuse(int id) {
    ask([id](Crew &c) { c.excuse(id); });
}
void Jobs::later() {
    ask([](Crew &c) { c.later(); });
}
void Jobs::introduce() {
    ask([](Crew &c) { c.introduce(); });
}
void Jobs::addPractice() {
    ask([](Crew &c) { c.addPractice(); });
}
void Jobs::add(QVariantMap job) {
    ask([=](Crew &c) { c.add(job); });
}
void Jobs::start() {
    ask([](Crew &c) { c.start(); });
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
void Jobs::check(int id) {
    ask([id](Crew &c) { c.check(id); });
}
void Jobs::settle(int id, int rule, int part, bool met) {
    ask([=](Crew &c) { c.settle(id, rule, part, met); });
}
void Jobs::tick(int id, int step, bool worked) {
    ask([=](Crew &c) { c.tick(id, step, worked); });
}
void Jobs::permit(QStringList commands) {
    ask([commands = std::move(commands)](Crew &c) { c.permit(commands); });
}
void Jobs::forbid() {
    ask([](Crew &c) { c.forbid(); });
}
void Jobs::explain(int id, const QString &words) {
    ask([id, words](Crew &c) { c.complain(id, words); });
}
void Jobs::mind(int correction) {
    ask([correction](Crew &c) { c.mind(correction); });
}
void Jobs::split(int correction) {
    ask([correction](Crew &c) { c.split(correction); });
}
void Jobs::rename(int lesson, const QString &words) {
    ask([lesson, words](Crew &c) { c.rename(lesson, words); });
}
void Jobs::unlearn(int lesson) {
    ask([lesson](Crew &c) { c.unlearn(lesson); });
}
void Jobs::train(int lesson) {
    ask([lesson](Crew &c) { c.train(lesson); });
}
void Jobs::redo(int id, const QString &words) {
    ask([id, words](Crew &c) { c.redo(id, words); });
}
void Jobs::unfold(int id) {
    ask([id](Crew &c) { c.unfold(id); });
}
void Jobs::combine() {
    ask([](Crew &c) { c.combine(); });
}
void Jobs::merge(const QString &link) {
    ask([link](Crew &c) { c.merge(link); });
}
void Jobs::undo(int id) {
    ask([id](Crew &c) { c.undo(id); });
}
void Jobs::trust(bool on) {
    ask([on](Crew &c) { c.trust(on); });
}
void Jobs::extend(int chosen) {
    ask([chosen](Crew &c) { c.extend(chosen); });
}
void Jobs::hold(bool on) {
    ask([on](Crew &c) { c.hold(on); });
}
void Jobs::greet() {
    ask([](Crew &c) { c.greet(); });
}
void Jobs::renew(const QString &link) {
    ask([link](Crew &c) { c.renew(link); });
}
void Jobs::offer() {
    ask([](Crew &c) { c.offer(); });
}
void Jobs::send() {
    ask([](Crew &c) { c.send(); });
}
void Jobs::accept() {
    ask([](Crew &c) { c.accept(); });
}
void Jobs::propose(QString goal, QStringList limits) {
    ask([=](Crew &c) { c.propose(goal, limits); });
}
void Jobs::sketch(QString goal, QStringList limits) {
    ask([=](Crew &c) { c.sketch(goal, limits); });
}
void Jobs::attach(QList<QUrl> files, bool brand) {
    QStringList paths;
    for (const auto &file : files)
        if (file.isLocalFile())
            paths.append(file.toLocalFile());
    ask([=](Crew &c) { c.attach(paths, brand); });
}
bool Jobs::paste() {
    const auto files = pasted(tray.path());
    if (!files.isEmpty())
        ask([files](Crew &c) { c.attach(files); });
    return !files.isEmpty();
}
void Jobs::spot() {
    ask([](Crew &c) { c.spot(); });
}
void Jobs::detach(QString id) {
    ask([id](Crew &c) { c.detach(id); });
}
void Jobs::describe(QString words) {
    ask([words](Crew &c) { c.describe(words); });
}
void Jobs::correct(QString meant) {
    ask([meant](Crew &c) { c.correct(meant); });
}
void Jobs::decide(QString question, QString answer) {
    ask([=](Crew &c) { c.decide(question, answer); });
}
void Jobs::recast() {
    ask([](Crew &c) { c.recast(); });
}
void Jobs::redecide(int id, QString answer) {
    ask([=](Crew &c) { c.redecide(id, answer); });
}
void Jobs::amend(QVariantList jobs, QStringList limits) {
    ask([=](Crew &c) { c.amend(jobs, limits); });
}
void Jobs::approve(QVariantList jobs, QStringList limits, bool go) {
    ask([=](Crew &c) { c.approve(jobs, limits, go); });
}
void Jobs::dismiss() {
    ask([](Crew &c) { c.dismiss(); });
}
void Jobs::report() {
    ask([](Crew &c) { c.ask(); });
}
void Jobs::browse() {
    ask([](Crew &c) { c.browse(); });
}
void Jobs::clear() {
    ask([](Crew &c) { c.clear(); });
}
void Jobs::discard(QString copy, QString seal) {
    ask([=](Crew &c) { c.discard(copy, seal); });
}
}
