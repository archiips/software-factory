#include "controller.hpp"
#include "jobs.hpp"
#include "rules.hpp"
#include <QDirIterator>
#include <QFontDatabase>
#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <QtQuickTest/quicktest.h>
class Workshop final : public QObject {
    Q_OBJECT
    QTemporaryDir folder;
    int number = 0;
    template <typename T> QObject *open() {
        auto *made = new T(folder.filePath(QString::number(number) + ".sqlite"));
        QQmlEngine::setObjectOwnership(made, QQmlEngine::JavaScriptOwnership);
        return made;
    }

  public:
    Q_INVOKABLE QObject *freshRules() {
        ++number;
        return open<office::Rules>();
    }
    Q_INVOKABLE QObject *practiceRules() {
        auto *made = new office::Rules(folder.filePath("rules" + QString::number(number) + ".sqlite"),
                                       folder.filePath(QString::number(number) + ".sqlite"));
        QQmlEngine::setObjectOwnership(made, QQmlEngine::JavaScriptOwnership);
        return made;
    }
    Q_INVOKABLE QObject *freshOffice() {
        ++number;
        return open<office::Controller>();
    }
    Q_INVOKABLE QObject *freshJobs(const QString &pause) {
        ++number;
        auto *made =
            new live::Jobs(folder.filePath(QString::number(number) + ".sqlite"),
                           folder.filePath(QString::number(number)),
                           {QCoreApplication::applicationDirPath() + "/practice_agent", {pause}});
        QQmlEngine::setObjectOwnership(made, QQmlEngine::JavaScriptOwnership);
        return made;
    }
    Q_INVOKABLE QObject *sameOffice() {
        return open<office::Controller>();
    }
    Q_INVOKABLE QObject *sameRules() {
        return open<office::Rules>();
    }
};
class Setup final : public QObject {
    Q_OBJECT
    Workshop workshop;
  public slots:
    void applicationAvailable() {
        QDirIterator fonts(FONT_DIR, {"*.ttf", "*.otf"}, QDir::Files, QDirIterator::Subdirectories);
        while (fonts.hasNext())
            QFontDatabase::addApplicationFont(fonts.next());
    }
    void qmlEngineAvailable(QQmlEngine *engine) {
        engine->rootContext()->setContextProperty("workshop", &workshop);
    }
};
QUICK_TEST_MAIN_WITH_SETUP(offline, Setup)
#include "quick.moc"
