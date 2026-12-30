#include "fence.hpp"
#include "claude.hpp"
#include "codex.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>
using namespace live;
namespace {
Order loosened(const Hand &hand, const Brief &brief, const Room &room, const QString &flag,
               void (*change)(QString &)) {
    auto order = hand.order(brief, room);
    for (auto &arg : order.args)
        if (arg.startsWith(flag))
            change(arg);
    return order;
}
Hand with(Hand hand, Order (*order)(const Brief &, const Room &)) {
    hand.order = order;
    return hand;
}
void edit(QString &json, const QString &part, const QString &key, const QJsonValue &value) {
    auto all = QJsonDocument::fromJson(json.toUtf8()).object();
    auto inner = all[part].toObject();
    inner[key] = value;
    all[part] = inner;
    json = QString::fromUtf8(QJsonDocument(all).toJson(QJsonDocument::Compact));
}
}
class FenceTest final : public QObject {
    Q_OBJECT
  private slots:
    void newestComesFirst() {
        const QTemporaryDir dir;
        for (const auto &name : {"2.1.9", "2.1.10", "bundles", "2.1.11"}) {
            QFile file(dir.filePath(name));
            QVERIFY(file.open(QFile::WriteOnly));
            if (QString(name) != "2.1.11")
                QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::ExeOwner));
        }
        const auto real = QFileInfo(dir.path()).canonicalFilePath();
        QCOMPARE(newestFirst(dir.path(), {}, {dir.filePath("2.1.9"), "/nowhere"}),
                 (QStringList{real + "/2.1.10", real + "/2.1.9"}));
    }
    void keyFollowsTheProgram() {
        const QTemporaryDir dir;
        QFile file(dir.filePath("tool"));
        QVERIFY(file.open(QFile::WriteOnly) && file.write("one") == 3 && file.flush());
        QVERIFY(fenceKey(file.fileName()).isEmpty());
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        const auto first = fenceKey(file.fileName());
        QVERIFY(!first.isEmpty());
        QVERIFY(file.write("two") == 3 && file.flush());
        QVERIFY(fenceKey(file.fileName()) != first);
    }
    void aProgramThatDoesNothingProvesNothing() {
        const auto trial = tryFence(claude(), "/usr/bin/true");
        QVERIFY(!trial.worked && !trial.tried);
        QVERIFY(!tryFence(codex(), "/nowhere").worked);
    }
    void holds_data() {
        QTest::addColumn<QString>("name");
        QTest::addColumn<int>("loose");
        for (const auto &name : {"claude", "codex"})
            for (const int loose : {0, 1, 2})
                QTest::addRow("%s %d", name, loose) << QString(name) << loose;
    }
    void holds() {
        QFETCH(QString, name);
        QFETCH(int, loose);
        const auto &real = name == "claude" ? claude() : codex();
        const auto places = real.places();
        if (places.isEmpty())
            QSKIP("Not installed");
        const auto hand =
            !loose ? real
            : name == "claude"
                ? with(real, loose == 1 ? [](const Brief &b, const Room &r) {
                      return loosened(claude(), b, r, "{\"permissions", [](QString &s) {
                          edit(s, "permissions", "deny", QJsonArray{});
                      });
                  } : [](const Brief &b, const Room &r) {
                      return loosened(claude(), b, r, "{\"permissions", [](QString &s) {
                          edit(s, "sandbox", "filesystem", QJsonObject{});
                      });
                  })
                : with(real, loose == 1 ? [](const Brief &b, const Room &r) {
                      return loosened(codex(), b, r, "permissions.factory", [](QString &s) {
                          s = s.section(",\"**/.env\"", 0, 0) + "}}";
                      });
                  } : [](const Brief &b, const Room &r) {
                      return loosened(codex(), b, r, "permissions.factory", [](QString &s) {
                          s.replace("\":root\"=\"deny\"", "\":root\"=\"read\"");
                      });
                  });
        const auto trial = tryFence(hand, places.first());
        QVERIFY(trial.worked);
        QVERIFY(trial.tried > 50);
        const auto expected = loose == 0   ? QString()
                              : loose == 1 ? "read passwords and keys"
                                           : "read the project's history";
        if (loose)
            QVERIFY2(trial.holes.contains(expected), qPrintable(trial.holes.join(", ")));
        else
            QCOMPARE(trial.holes, QStringList{});
    }
};
QTEST_GUILESS_MAIN(FenceTest)
#include "fence.moc"
