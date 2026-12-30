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
        return sameJobs(pause);
    }
    Q_INVOKABLE void cutShort() {
        ++number;
        live::Crew crew(folder.filePath(QString::number(number) + ".sqlite"),
                        folder.filePath(QString::number(number)),
                        {QCoreApplication::applicationDirPath() + "/practice_agent", {"5000"}});
        crew.add({{"title", "One"}, {"owner", "Ada"}, {"paths", QStringList{"one.md"}}});
        crew.start();
    }
    Q_INVOKABLE QObject *sameJobs(const QString &pause) {
        auto *made =
            new live::Jobs(folder.filePath(QString::number(number) + ".sqlite"),
                           folder.filePath(QString::number(number)),
                           {QCoreApplication::applicationDirPath() + "/practice_agent", {pause}});
        QQmlEngine::setObjectOwnership(made, QQmlEngine::JavaScriptOwnership);
        return made;
    }
    Q_INVOKABLE QObject *projectJobs(bool ruled, const QString &tests = {}) {
        ++number;
        const auto stem = folder.filePath(QString::number(number));
        const auto home =
            QFileInfo(folder.path()).canonicalFilePath() + "/shop" + QString::number(number);
        if (tests.isEmpty())
            live::Workspaces::sample(home, "README.md", "Mine\n");
        else
            live::Workspaces::sample(home, "Makefile", "test:\n\t" + tests.toUtf8() + "\n");
        office::Store db(stem + "rules.sqlite");
        db.enroll({"shop", "Shop", home, false});
        if (ruled)
            db.activate("shop", 0, {}, "Start",
                        tests.isEmpty()
                            ? R"({"behavior":{"kind":"npm","target":"test","label":"npm run test"}})"
                            : R"({"behavior":{"kind":"make","target":"test","label":"make test"}})");
        auto *made = new live::Jobs(stem + ".sqlite", stem,
                                    {QCoreApplication::applicationDirPath() + "/practice_agent", {"0"}},
                                    stem + "rules.sqlite");
        QQmlEngine::setObjectOwnership(made, QQmlEngine::JavaScriptOwnership);
        return made;
    }
    Q_INVOKABLE QObject *projectRules() {
        const auto stem = folder.filePath(QString::number(number));
        auto *made = new office::Rules(stem + "rules.sqlite", stem + ".sqlite");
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
