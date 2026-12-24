#include "arena.hpp"
#include "store.hpp"
#include <QtTest>
using namespace office;
class ArenaTest final : public QObject {
    Q_OBJECT
    static QString answer(Arena &arena) {
        const auto state = arena.state();
        const auto projects = state["projects"].toMap();
        for (int i = 0; i < arena.sessions()->rowCount(); ++i) {
            const auto row = arena.sessions()->index(i, 0);
            const auto agent = row.data(Roster::Provider).toString() + " #" +
                               QString::number(row.data(Roster::Native).toInt());
            if (row.data(Roster::Connected).toBool() &&
                row.data(Roster::Status).toInt() == int(State::waiting) &&
                projects[agent] == state["project"])
                return agent;
        }
        return {};
    }
  private slots:
    void wholeComparison() {
        QTemporaryDir dir;
        const auto file = dir.filePath("arena.sqlite");
        qint64 time = 0;
        Arena arena(file, 40, [&] { return time; });
        QCOMPARE(arena.state()["stage"], QVariant("intro"));
        arena.go();
        arena.choose("Orbit #1");
        QCOMPARE(arena.state()["stage"], QVariant("intro"));
        arena.begin();
        QStringList seen;
        for (int i = 0; i < 6; ++i) {
            QCOMPARE(arena.state()["stage"], QVariant("ready"));
            QCOMPARE(arena.state()["round"], QVariant(i + 1));
            QCOMPARE(arena.sessions()->rowCount(), 10);
            const auto view = arena.state()["view"].toString();
            seen.append(view);
            const auto target = answer(arena);
            QVERIFY(!target.isEmpty());
            time += 50'000;
            arena.go();
            if (view == "office")
                arena.choose("Nobody #1");
            time += view == "list" ? 3000 : view == "office" ? 1000 : 2000;
            QCOMPARE(arena.state()["stage"], QVariant("search"));
            arena.choose(target);
            QCOMPARE(arena.state()["stage"], QVariant("question"));
            time += 9000;
            arena.answer(target, target.startsWith("Orbit"));
        }
        QCOMPARE(seen, (QStringList{"list", "office", "timeline", "timeline", "office", "list"}));
        QCOMPARE(arena.state()["stage"], QVariant("favorite"));
        arena.favor("basement");
        QCOMPARE(arena.state()["stage"], QVariant("favorite"));
        arena.favor("office");
        const auto state = arena.state();
        QCOMPARE(state["stage"], QVariant("results"));
        QCOMPARE(state["suggestion"], QVariant("timeline"));
        const auto scores = state["scores"].toList();
        QCOMPARE(scores[0].toMap()["seconds"], QVariant(3.0));
        QCOMPARE(scores[1].toMap()["wrong"], QVariant(2));
        QCOMPARE(scores[2].toMap()["understood"], QVariant(2));

        Arena later(file, 90, [&] { return time; });
        QCOMPARE(later.state()["scores"], state["scores"]);
        QCOMPARE(later.state()["favorite"], QVariant("office"));
        later.begin();
        QCOMPARE(later.state()["view"], QVariant("office"));
        QVERIFY(!later.state().contains("scores"));
        later.leave();
        QCOMPARE(later.state()["scores"], state["scores"]);
    }
    void homeView() {
        QTemporaryDir dir;
        const auto file = dir.filePath("arena.sqlite");
        Arena arena(file, 1);
        QCOMPARE(arena.home(), QString());
        arena.adopt("live");
        QCOMPARE(arena.home(), QString());
        arena.adopt("timeline");
        QCOMPARE(Arena(file, 1).home(), QString("timeline"));
    }
    void storageFailureKeepsResults() {
        QTemporaryDir dir;
        Arena arena(dir.path(), 5);
        QVERIFY(!arena.state()["trouble"].toString().isEmpty());
        arena.begin();
        for (int i = 0; i < 6; ++i) {
            arena.go();
            const auto target = answer(arena);
            arena.choose(target);
            arena.answer(target, true);
        }
        arena.favor("list");
        QCOMPARE(arena.state()["stage"], QVariant("results"));
        QCOMPARE(arena.state()["trouble"], QVariant("These results could not be saved."));
        QCOMPARE(arena.state()["scores"].toList().size(), 3);
    }
};
QTEST_GUILESS_MAIN(ArenaTest)
#include "arena.moc"
