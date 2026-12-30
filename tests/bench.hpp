#pragma once
#include "jobs.hpp"
#include <QtTest>
#undef QTRY_VERIFY
#undef QTRY_COMPARE
#define QTRY_VERIFY(what) QTRY_VERIFY_WITH_TIMEOUT(what, 30000)
#define QTRY_COMPARE(what, wanted) QTRY_COMPARE_WITH_TIMEOUT(what, wanted, 30000)
using namespace live;
using office::Ending;
using office::Phase;
using policy::Check;
using policy::Id;
using policy::Mode;
using policy::Result;
using policy::Verdict;
class Bench : public QObject {
    Q_OBJECT
  protected:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<Crew> crew;
    void open(const QString &pause = "0") {
        crew.reset();
        crew = std::make_unique<Crew>(
            dir->filePath("jobs.sqlite"), dir->filePath("root"),
            Runtime{QCoreApplication::applicationDirPath() + "/practice_agent", {pause}});
    }
    QVariantMap job(int id) const {
        for (const auto &j : crew->state()["jobs"].toList())
            if (j.toMap()["id"].toInt() == id)
                return j.toMap();
        return {};
    }
    int phase(int id) const {
        return job(id)["phase"].toInt();
    }
    int ending(int id) const {
        return job(id)["ending"].toInt();
    }
    QString trouble() const {
        return crew->state()["trouble"].toString();
    }
    QByteArray read(const QString &path) const {
        QFile f(path);
        return f.open(QFile::ReadOnly) ? f.readAll() : QByteArray("missing");
    }
    void write(const QString &path, const QByteArray &text) const {
        QFile f(path);
        QVERIFY(f.open(QFile::WriteOnly));
        f.write(text);
    }
    QString home(const QString &file) const {
        return dir->filePath("root/practice/" + file);
    }
    void settle() const {
        QTRY_VERIFY_WITH_TIMEOUT(
            crew->state()["running"].toInt() == 0 && crew->state()["checking"].toInt() == 0, 60000);
    }
    void add(const QString &title, const QString &goal, const QString &owner, const QStringList &paths,
             const QStringList &expects = {}, bool bug = false) {
        crew->add({{"title", title},
                   {"goal", goal},
                   {"owner", owner},
                   {"paths", paths},
                   {"expects", expects},
                   {"bug", bug}});
    }
    QString standing(int id) const {
        return job(id)["standing"].toString();
    }
    QVariantMap rule(int id, Id which) const {
        for (const auto &r : job(id)["proof"].toList())
            if (r.toMap()["rule"].toInt() == int(which))
                return r.toMap();
        return {};
    }
    QVariantMap part(int id, Id which, int at = 0) const {
        return rule(id, which)["parts"].toList().value(at).toMap();
    }
    void rules(const policy::Draft &draft, const QByteArray &extra = {}) const {
        office::Store db(dir->filePath("jobs.sqlite"));
        const QByteArray files = R"("behavior":{"kind":"sample","target":"files","label":"Files"})";
        QVERIFY(db.activate("sample-practice", db.revision("sample-practice"), draft, "Test",
                            "{" + files + extra + "}"));
    }
};
