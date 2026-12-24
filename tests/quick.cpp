#include <QDirIterator>
#include <QFontDatabase>
#include <QtQuickTest/quicktest.h>
class Setup final : public QObject {
    Q_OBJECT
  public slots:
    void applicationAvailable() {
        QDirIterator fonts(FONT_DIR, {"*.ttf", "*.otf"}, QDir::Files, QDirIterator::Subdirectories);
        while (fonts.hasNext())
            QFontDatabase::addApplicationFont(fonts.next());
    }
};
QUICK_TEST_MAIN_WITH_SETUP(offline, Setup)
#include "quick.moc"
