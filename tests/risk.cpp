#include "risk.hpp"
#include <QTest>
using namespace live;
class RiskTest final : public QObject {
    Q_OBJECT
    static QString patch(const QString &file, const QString &lines, const QString &extra = {}) {
        return "diff --git a/" + file + " b/" + file + "\n" + extra + "index 1..2 100644\n--- a/" +
               file + "\n+++ b/" + file + "\n@@ -1 +1 @@\n" + lines + "\n";
    }
    static QStringList names(const std::vector<Reason> &all) {
        QStringList told;
        for (const auto &one : all)
            told.append(warning({one}).section("This changes ", 1).section(" (", 0, 0).remove('.'));
        return told;
    }
  private slots:
    void sorts_data() {
        QTest::addColumn<QString>("file");
        QTest::addColumn<QString>("lines");
        QTest::addColumn<QStringList>("told");
        const auto row = [](const char *file, const char *lines, const QStringList &told) {
            QTest::addRow("%s %s", file, lines) << QString(file) << QString(lines) << told;
        };
        const QString access = "sign-in or permissions", money = "payments", keys = "passwords or keys",
                      data = "stored data", packages = "packages", build = "build or settings files",
                      guide = "the project guide", tests = "existing tests";
        row("src/page.js", "+total()", {});
        row("src/author.js", "+blog()", {});
        row("docs/login.md", "+Log in first", {});
        row("src/LoginForm.jsx", "+x", {access});
        row("src/sign-in.js", "+x", {access});
        row("src/page.js", "+if (user.isAdmin) show()", {access});
        row("src/page.js", "-checkPassword(user)", {access});
        row("src/checkout.py", "+x", {money});
        row("src/cart.py", "+stripe.charge(9)", {money});
        row(".env.local", "+x", {keys});
        row("certs/site.pem", "+x", {keys});
        row("src/a.js", "+const clientSecret = read()", {keys});
        row("db/migrations/4.py", "+x", {data});
        row("src/a.py", "+run('DELETE FROM books')", {data});
        row("src/a.js", "+fs.rmSync(folder)", {data});
        row("clean.sh", "+rm -rf build", {data});
        row("package.json", "+x", {packages});
        row("api/requirements-dev.txt", "+x", {packages});
        row(".github/workflows/test.yml", "+x", {build});
        row("Dockerfile", "+x", {build});
        row("vite.config.ts", "+x", {build});
        row("infra/main.tf", "+x", {build});
        row(".factory/features/a.md", "+x", {});
        row(".factory/features/a.md", "+- see \"Longest\"", {});
        row(".factory/features/a.md", "-# Old\n+# New", {});
        row(".factory/features/a.md", "-- open /\n+- click \"Go\"\n+- open /", {});
        row(".factory/features/a.md", "-- see \"3\"\n+- see \"4\"", {guide});
        row(".factory/features/a.md", "-- open /\n-- open /\n+- open /", {guide});
        row(".factory/features/a.md", "+## Broken today\n+Later", {guide});
        row(".factory/features/a.md", "+## Notes", {guide});
        row(".factory/features/a.md", "-  * see \"3\"", {guide});
        row(".factory/features/a.md", "-2) see \"3\"", {guide});
        row(".factory/features/a.md", "-## Try it", {guide});
        row(".factory/features/deep/a.md", "+x", {guide});
        row(".factory/project.json", "+x", {guide});
        row("AGENTS.md", "+x", {guide});
        row("tests/login.test.js", "+test('signs in')", {});
        row("tests/total.test.js", "-expect(total).toBe(3)", {tests});
        row("tests/total.test.js", "+it.skip('adds up')", {tests});
        row("tests/a.test.js",
            "-import { sum } from './a.js'\n+import { mean, sum } from './a.js'\n+test('mean')", {});
        row("tests/a.test.js",
            "-import { sum } from './a.js'\n+import { sum, mean } from './a.js'\n-expect(1)", {tests});
        row("tests/a.test.js", "-import { sum } from './a.js'\n+import { sum, mean } from './b.js'",
            {tests});
        row("tests/a.test.js", "-import { sum } from './a.js'\n+import { mean } from './a.js'", {tests});
        row("tests/a.test.js", "-import { sum } from './a.js'\n+import { fake as sum } from './a.js'",
            {tests});
        row("tests/a.test.js", "-expect(sum, 3)\n+expect(sum, mean, 3)", {tests});
        row("tests/test_a.py", "-from books import total\n+from books import average, total", {});
        row("tests/test_a.py", "-from books import total\n+from fakes import total", {tests});
        row("tests/test_a.py", "-from books import total, mean\n+from books import total", {tests});
        row("tests/a.test.js", "-import { sum } from './a.js'\n+import { sum } from './a.js'; go(3)",
            {tests});
        row("tests/test_a.py", "-from books import total\n+from books import fake as total", {tests});
        row("tests/test_total.py", "+@pytest.mark.skip", {tests});
    }
    void sorts() {
        QFETCH(QString, file);
        QFETCH(QString, lines);
        QFETCH(QStringList, told);
        const auto changes = readChanges(patch(file, lines));
        QCOMPARE(changes.size(), size_t(1));
        QCOMPARE(changes.front().file, file);
        QCOMPARE(names(risks(changes, {})), told);
    }
    void newPagesOnlyAddChecks() {
        const auto page = [&](const QString &lines) {
            return names(risks(
                readChanges(patch(".factory/features/new.md", lines, "new file mode 100644\n")), {}));
        };
        QCOMPARE(page("+# New\n+## Try it\n+- open /"), QStringList{});
        QCOMPARE(page("+# New\n+## Try it\n+- open /\n+ ## Broken today\n+Later"),
                 QStringList{"the project guide"});
        QCOMPARE(
            names(risks(
                readChanges(patch(".factory/features/a.md", "-# A", "deleted file mode 100644\n")), {})),
            QStringList{"the project guide"});
    }
    void readsEveryKindOfChange() {
        const auto all = readChanges(
            patch("a b/one two.js",
                  "--- not a header\n+++ nor this\n+diff --git a/x b/x\n@@ -9 +9 @@\n-last") +
            "diff --git a/logo.png b/logo.png\nindex 1..2\nBinary files a/logo.png and b/logo.png "
            "differ\n" +
            patch("tests/a.test.js", "-gone", "deleted file mode 100644\n") +
            "diff --git a/run.sh b/run.sh\nold mode 100644\nnew mode 100755\n");
        QCOMPARE(all.size(), size_t(4));
        QCOMPARE(all[0].file, QString("a b/one two.js"));
        QCOMPARE(all[0].added, (QStringList{"++ nor this", "diff --git a/x b/x"}));
        QCOMPARE(all[0].removed, (QStringList{"-- not a header", "last"}));
        QCOMPARE(all[1].file, QString("logo.png"));
        QVERIFY(all[2].gone && !all[0].gone && !all[1].gone && !all[3].gone);
        QCOMPARE(names(risks(all, {})), QStringList{"existing tests"});
        QVERIFY(readChanges("").empty() && readChanges("nothing here\n+x\n").empty());
    }
    void yourOwnFilesCount() {
        const auto told = [](const QString &file, const QStringList &watched) {
            return names(risks(readChanges(patch(file, "+x")), {}, watched));
        };
        const QStringList yours{"files you want to see first"};
        QCOMPARE(told("src/prices/list.js", {"src/prices"}), yours);
        QCOMPARE(told("docs/terms.md", {"docs/terms.md"}), yours);
        QCOMPARE(told("src/Prices/list.js", {"./src/prices"}), yours);
        QCOMPARE(told("reports/may.xlsx", {"*.xlsx"}), yours);
        QCOMPARE(told("src/prices-eu.js", {"prices-*.js"}), yours);
        QCOMPARE(told("src/prices/eu/list.js", {"src/prices/*"}), yours);
        QCOMPARE(told("src/pricestag.js", {"src/prices"}), QStringList{});
        QCOMPARE(told("src/list.js", {"src/prices/*"}), QStringList{});
        QCOMPARE(told("src/prices/list.js", {}), QStringList{});
    }
    void sizeAndPlanCount() {
        const auto small = readChanges(patch("src/a.js", QString("+x\n").repeated(400).chopped(1)));
        QVERIFY(risks(small, {"src"}).empty());
        QCOMPARE(names(risks(small, {"web"})), QStringList{"files outside the plan"});
        const auto big = readChanges(patch("src/a.js", QString("+x\n").repeated(401).chopped(1)));
        QCOMPARE(names(risks(big, {"src"})), QStringList{"a lot at once"});
        QString many;
        for (int at = 0; at < 21; ++at)
            many += patch("src/" + QString::number(at) + ".js", "+x");
        QCOMPARE(names(risks(readChanges(many), {"src"})), QStringList{"a lot at once"});
        QVERIFY(risks(readChanges(patch(".factory/project.json", "+x")), {"web"}).size() == 1);
    }
    void saysItInOneLine() {
        QCOMPARE(warning({}), QString());
        QCOMPARE(
            warning({{Care::access, {"login.js", "a.js", "b.js"}},
                     {Care::packages, {"package.json"}},
                     {Care::size, {}}}),
            QString("Look closely. This changes sign-in or permissions (login.js and 2 more), packages "
                    "(package.json) and a lot at once."));
    }
};
QTEST_GUILESS_MAIN(RiskTest)
#include "risk.moc"
