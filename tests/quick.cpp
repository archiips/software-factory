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
    QObject *open() {
        auto *made = new office::Rules(folder.filePath(QString::number(number) + ".sqlite"));
        QQmlEngine::setObjectOwnership(made, QQmlEngine::JavaScriptOwnership);
        return made;
    }

  public:
    Q_INVOKABLE QObject *freshRules() {
        ++number;
        return open();
    }
    Q_INVOKABLE QObject *sameRules() {
        return open();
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
