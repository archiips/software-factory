#include "store.hpp"
#include <QUuid>
#include <stdexcept>
namespace office {
namespace {
void require(bool ok) {
    if (!ok)
        throw std::runtime_error("Offline store unavailable");
}
QByteArray encode(const policy::Profile &p) {
    QByteArray bytes;
    for (auto s : p) {
        bytes.append(static_cast<char>(s.mode));
        bytes.append(static_cast<char>(s.check));
    }
    return bytes;
}
}
QSqlQuery Store::sql(const QString &text, QVariantList args) const {
    QSqlQuery q(db);
    require(q.prepare(text));
    for (auto &v : args)
        q.addBindValue(v);
    require(q.exec());
    return q;
}
void Store::transaction(const std::function<void()> &body) {
    require(db.transaction());
    try {
        body();
        require(db.commit());
    } catch (...) {
        db.rollback();
        throw;
    }
}
Store::Store(const QString &path)
    : db(QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString())) {
    db.setDatabaseName(path);
    try {
        require(db.open());
        sql("PRAGMA foreign_keys=ON");
        transaction([&] {
            auto version = sql("PRAGMA user_version");
            require(version.next());
            auto v = version.value(0).toInt();
            version.finish();
            require(v >= 0 && v <= 2);
            if (v == 0) {
                sql("CREATE TABLE events(id INTEGER PRIMARY KEY,provider TEXT,native INT,seq INT,kind "
                    "INT)");
                sql("CREATE TABLE sessions(provider TEXT,native INT,seq INT,state INT,online "
                    "INT,PRIMARY KEY(provider,native))");
            }
            if (v < 2) {
                sql("CREATE TABLE policies(project TEXT,rev INTEGER,profile BLOB NOT NULL,PRIMARY "
                    "KEY(project,rev))");
                sql("CREATE TABLE active(project TEXT PRIMARY KEY,rev INTEGER,FOREIGN KEY(project,rev) "
                    "REFERENCES policies(project,rev))");
                sql("CREATE TRIGGER immutable BEFORE UPDATE ON policies BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER permanent BEFORE DELETE ON policies BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("PRAGMA user_version=2");
            }
        });
    } catch (...) {
        auto name = db.connectionName();
        db = {};
        QSqlDatabase::removeDatabase(name);
        throw;
    }
}
Store::~Store() {
    auto name = db.connectionName();
    db.close();
    db = {};
    QSqlDatabase::removeDatabase(name);
}
Rows Store::rows() const {
    Rows result;
    auto q = sql("SELECT provider,native,seq,state,online FROM sessions ORDER BY rowid");
    auto registry = sampleProviders();
    while (q.next()) {
        auto name = q.value(0).toString().toStdString();
        auto state = q.value(3).toInt();
        require(registry.contains(name) && state >= 0 && state <= int(State::stopped));
        result.push_back({{name, q.value(1).toInt()},
                          registry.at(name),
                          q.value(2).toInt(),
                          State(state),
                          q.value(4).toBool()});
    }
    return result;
}
Rows Store::replace(const std::vector<Event> &trace) {
    Rows next;
    auto registry = sampleProviders();
    transaction([&] {
        sql("DELETE FROM events");
        sql("DELETE FROM sessions");
        for (const auto &e : trace) {
            require(registry.contains(e.key.provider));
            auto provider = QString::fromStdString(e.key.provider);
            sql("INSERT INTO events(provider,native,seq,kind) VALUES(?,?,?,?)",
                {provider, e.key.native, e.sequence, int(e.kind)});
            if (!apply(next, e, registry))
                continue;
            auto &s = *std::ranges::find(next, e.key, &Session::key);
            sql("INSERT INTO sessions VALUES(?,?,?,?,?) ON CONFLICT(provider,native) DO UPDATE SET "
                "seq=excluded.seq,state=excluded.state,online=excluded.online",
                {provider, s.key.native, s.sequence, int(s.state), int(s.online)});
        }
        require(rows() == next);
    });
    return next;
}
int Store::revision(const QString &project) const {
    auto q = sql("SELECT rev FROM active WHERE project=?", {project});
    return q.next() ? q.value(0).toInt() : 0;
}
policy::Profile Store::snapshot(const QString &project, int rev) const {
    auto q = sql("SELECT profile FROM policies WHERE project=? AND rev=?", {project, rev});
    require(q.next());
    auto b = q.value(0).toByteArray();
    require(b.size() == 16);
    policy::Draft d;
    for (int i = 0; i < 8; ++i)
        d[policy::Id(i)] = {policy::Mode(b[2 * i]), policy::Check(b[2 * i + 1])};
    auto p = policy::resolve(d);
    require(p.has_value());
    return *p;
}
bool Store::activate(const QString &project, int expected, const policy::Draft &overrides) {
    auto profile = policy::resolve(overrides);
    if (!profile || project.isEmpty() || expected < 0 || expected == INT_MAX)
        return false;
    bool ok = false;
    transaction([&] {
        if (revision(project) != expected)
            return;
        sql("INSERT INTO policies VALUES(?,?,?)", {project, expected + 1, encode(*profile)});
        if (expected)
            require(sql("UPDATE active SET rev=? WHERE project=? AND rev=?",
                        {expected + 1, project, expected})
                        .numRowsAffected() == 1);
        else
            sql("INSERT INTO active VALUES(?,1)", {project});
        ok = true;
    });
    return ok;
}
}
