#include "trial.hpp"
#include <QCoreApplication>
#include <QSocketNotifier>
#include <iostream>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2)
        return 1;
    QString mode = argv[1];
    if (mode != "codex" && mode != "claude" && mode != "approval")
        return 1;
    QTemporaryDir dir;
    if (!dir.isValid())
        return 1;
    live::Trial trial(dir.filePath("probe.sqlite"));
    QString key;
    QSocketNotifier input(0, QSocketNotifier::Read);
    input.setEnabled(false);
    QObject::connect(&input, &QSocketNotifier::activated, &app, [&] {
        std::string line;
        std::getline(std::cin, line);
        input.setEnabled(false);
        trial.decide(key, line == "allow");
    });
    QObject::connect(&trial, &live::Trial::progress, &app,
                     [](QString s) { std::cout << s.toStdString() << std::endl; });
    QObject::connect(&trial, &live::Trial::question, &app, [&](QString id, QString action, QString) {
        key = id;
        std::cout << "Disposable command: " << action.toStdString() << " (allow/deny)" << std::endl;
        input.setEnabled(true);
    });
    QObject::connect(&trial, &live::Trial::finished, &app, [&](QString s) {
        std::cout << s.toStdString() << std::endl;
        app.exit(s.endsWith("exact match") || s.startsWith("Denied") ? 0 : 2);
    });
    QTimer::singleShot(0, &app, [&] {
        trial.start(mode == "claude" ? live::Provider::Claude : live::Provider::Codex,
                    mode == "approval");
    });
    return app.exec();
}
