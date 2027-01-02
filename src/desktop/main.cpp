#include "claude.hpp"
#include "codex.hpp"
#include "controller.hpp"
#include "jobs.hpp"
#include "live.hpp"
#include "practice.hpp"
#include "rules.hpp"
#include "vault.hpp"
#include "vigil.hpp"
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>
#include <algorithm>
#include <string_view>
constexpr int undrawn = 7;
static int show(int argc, char **argv, bool plain, QString &home, QStringList &asked) {
    if (plain)
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QElapsedTimer timer;
    timer.start();
    QGuiApplication app(argc, argv);
    home = app.applicationFilePath();
    asked = app.arguments().mid(1);
    app.setApplicationName("Software Factory");
    app.setApplicationVersion(VERSION);
    bool empty = app.arguments().contains("--empty-window");
    bool probe = empty || app.arguments().contains("--probe");
    if (probe)
        QStandardPaths::setTestModeEnabled(true);
#ifdef OFFICE_3D
    app.setProperty("office3D", !plain && !app.arguments().contains("--flat"));
#endif
    QString view = app.arguments().contains("--show-live")       ? "live"
                   : app.arguments().contains("--show-office")   ? "office"
                   : app.arguments().contains("--show-timeline") ? "timeline"
                   : app.arguments().contains("--show-list")     ? "list"
                   : app.arguments().contains("--show-rules")    ? "rules"
                   : app.arguments().contains("--show-jobs")     ? "jobs"
                   : app.arguments().contains("--show-needs")    ? "needs"
                                                                 : "";
    QQuickWindow *window = nullptr;
    std::unique_ptr<QQuickWindow> blank;
    std::unique_ptr<office::Controller> controller;
    std::unique_ptr<live::Panel> panel;
    std::unique_ptr<live::Jobs> jobs;
    std::unique_ptr<office::Rules> rules;
    QDirIterator fonts(":/assets/fonts", {"*.ttf", "*.otf"}, QDir::Files, QDirIterator::Subdirectories);
    while (fonts.hasNext())
        QFontDatabase::addApplicationFont(fonts.next());
    QGuiApplication::setFont(QFont("Mali"));
    QQmlApplicationEngine engine;
    if (empty) {
        blank = std::make_unique<QQuickWindow>();
        window = blank.get();
        window->resize(1040, 660);
        window->show();
    } else {
        auto dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        if (dir.isEmpty() || !QDir().mkpath(dir))
            return 1;
        const auto opening = office::prepare(dir, {"offline.sqlite", "jobs.sqlite", "trials.sqlite"});
        if (opening.shelf != office::Shelf::ready) {
            qWarning() << "The saved work wasn't opened, reason" << int(opening.shelf);
            if (probe)
                return 5;
            engine.setInitialProperties(
                {{"shelf", int(opening.shelf)},
                 {"folder",
                  QUrl::fromLocalFile(opening.copy.isEmpty() ? dir : opening.copy).toString()}});
            engine.loadFromModule("Factory", "Stuck");
            return engine.rootObjects().isEmpty() ? 2 : app.exec();
        }
        rules = std::make_unique<office::Rules>(dir + "/offline.sqlite", dir + "/jobs.sqlite");
        controller = std::make_unique<office::Controller>(dir + "/offline.sqlite");
        QObject::connect(rules.get(), &office::Rules::activated, controller.get(),
                         &office::Controller::reassess);
        panel = std::make_unique<live::Panel>(dir + "/trials.sqlite");
        jobs = std::make_unique<live::Jobs>(
            dir + "/jobs.sqlite", dir + "/practice",
            live::Runtime{QCoreApplication::applicationFilePath(), {"--practice-agent", "900"}},
            dir + "/offline.sqlite",
            std::vector<live::Maker>{
                {"codex",
                 "Codex",
                 "OpenAI",
                 {QCoreApplication::applicationFilePath(), {"--codex-agent"}, true, 1800000},
                 live::codex().places},
                {"claude",
                 "Claude Code",
                 "Anthropic",
                 {QCoreApplication::applicationFilePath(), {"--claude-agent"}, true, 1800000},
                 live::claude().places}},
            live::Post{QStandardPaths::findExecutable(
                "gh", {"/opt/homebrew/bin", "/usr/local/bin", QDir::homePath() + "/.local/bin"})});
        QObject::connect(jobs.get(), &live::Jobs::left, rules.get(), &office::Rules::forget);
        const bool greet = app.arguments().contains("--show-tour") ||
                           (view.isEmpty() && !probe && !controller->toured());
        if (view.isEmpty() || greet)
            view = greet ? "office" : probe ? "list" : "needs";
        engine.setInitialProperties(
            {{"controller", QVariant::fromValue(controller.get())},
             {"panel", QVariant::fromValue(panel.get())},
             {"jobs", QVariant::fromValue(jobs.get())},
             {"rules", QVariant::fromValue(rules.get())},
             {"use3D", app.property("office3D").toBool()},
             {"greet", greet},
             {"still", live::Vigil::still() || app.arguments().contains("--reduce-motion")},
             {"view", view}});
        engine.loadFromModule("Factory", "Main");
        if (engine.rootObjects().isEmpty())
            return 2;
        window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    }
    if (!window)
        return 3;
    if (probe) {
        QObject::connect(
            window, &QQuickWindow::frameSwapped, &app,
            [&] { qInfo() << "first frame ms" << timer.elapsed(); }, Qt::SingleShotConnection);
        QTimer::singleShot(1800, &app, [&] {
            if (!empty) {
                qInfo() << controller->notice() << controller->sessions()->rowCount();
                if (!window->grabWindow().save(view + ".png") ||
                    controller->sessions()->rowCount() != 6) {
                    app.exit(4);
                    return;
                }
            }
            app.quit();
        });
    }
    return app.exec();
}
int main(int argc, char *argv[]) {
    if (argc == 3 && std::string_view(argv[1]) == "--practice-agent")
        return live::practice(argv[2]);
    if (argc == 3 && std::string_view(argv[1]) == "--codex-agent")
        return live::serve(live::codex(), QString::fromLocal8Bit(argv[2]));
    if (argc == 3 && std::string_view(argv[1]) == "--claude-agent")
        return live::serve(live::claude(), QString::fromLocal8Bit(argv[2]));
    if (argc == 4 && std::string_view(argv[1]) == "--take")
        return live::fetch(QString::fromLocal8Bit(argv[2]), QString::fromLocal8Bit(argv[3]));
    const bool plain = std::any_of(argv, argv + argc,
                                   [](const char *one) { return std::string_view(one) == "--plain"; });
    QString home;
    QStringList asked;
    const int code = show(argc, argv, plain, home, asked);
    if (code != undrawn || plain)
        return code;
    qWarning() << "Graphics didn't work, so the app is opening again with plain drawing";
    return QProcess::startDetached(home, asked << "--plain") ? 0 : code;
}
