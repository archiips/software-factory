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
QByteArray encode(const policy::Draft &draft) {
    QByteArray bytes("");
    for (auto [id, s] : draft) {
        bytes.append(static_cast<char>(id));
        bytes.append(static_cast<char>(s.mode));
        bytes.append(static_cast<char>(s.check));
    }
    return bytes;
}
policy::Draft decode(const QByteArray &bytes) {
    require(bytes.size() % 3 == 0);
    policy::Draft draft;
    for (int i = 0; i < bytes.size(); i += 3)
        draft[policy::Id(bytes[i])] = {policy::Mode(bytes[i + 1]), policy::Check(bytes[i + 2])};
    require(policy::resolve(draft).has_value());
    return draft;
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
    sql("BEGIN IMMEDIATE");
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
            require(v >= 0 && v <= latest);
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
            if (v < 3) {
                sql("CREATE TABLE trials(run TEXT PRIMARY KEY,provider TEXT NOT NULL,project TEXT NOT "
                    "NULL,rev INTEGER NOT NULL,status TEXT NOT NULL,decision TEXT,granted "
                    "INTEGER,FOREIGN KEY(project,rev) REFERENCES policies(project,rev))");
                sql("PRAGMA user_version=3");
            }
            if (v < 4) {
                sql("ALTER TABLE trials ADD COLUMN delivered INTEGER NOT NULL DEFAULT 0");
                sql("ALTER TABLE trials ADD COLUMN exactMatch INTEGER");
                sql("ALTER TABLE trials ADD COLUMN reviewed INTEGER NOT NULL DEFAULT 0");
                sql("PRAGMA user_version=4");
            }
            if (v < 5) {
                sql("ALTER TABLE trials ADD COLUMN guidance TEXT NOT NULL DEFAULT 'pending'");
                sql("ALTER TABLE trials ADD COLUMN ended INTEGER NOT NULL DEFAULT 0");
                sql("UPDATE trials SET ended=1");
                sql("UPDATE trials SET guidance='delivered' WHERE delivered=1");
                sql("PRAGMA user_version=5");
            }
            if (v < 6) {
                sql("CREATE TABLE settings(name TEXT PRIMARY KEY,value TEXT NOT NULL)");
                sql("CREATE TABLE comparisons(id INTEGER PRIMARY KEY,favorite TEXT NOT NULL,finished "
                    "TEXT NOT NULL)");
                sql("CREATE TABLE rounds(comparison INTEGER REFERENCES comparisons(id),place "
                    "INTEGER,view INTEGER NOT NULL,seed INTEGER NOT NULL,milliseconds INTEGER NOT "
                    "NULL,wrong INTEGER NOT NULL,named INTEGER NOT NULL,scoped INTEGER NOT NULL,PRIMARY "
                    "KEY(comparison,place))");
                sql("PRAGMA user_version=6");
            }
            if (v < 7) {
                sql("CREATE TABLE projects(id TEXT PRIMARY KEY,name TEXT NOT NULL,folder TEXT NOT NULL "
                    "UNIQUE,readOnly INTEGER NOT NULL DEFAULT 0)");
                sql("CREATE TABLE revisions(project TEXT,rev INTEGER,overrides BLOB NOT NULL,bindings "
                    "BLOB NOT NULL,reason TEXT NOT NULL,created TEXT NOT NULL,PRIMARY "
                    "KEY(project,rev),FOREIGN KEY(project,rev) REFERENCES policies(project,rev))");
                sql("CREATE TRIGGER recorded BEFORE UPDATE ON revisions BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER kept BEFORE DELETE ON revisions BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("PRAGMA user_version=7");
            }
            if (v < 8) {
                sql("CREATE TABLE tasks(provider TEXT,native INTEGER,project TEXT NOT NULL REFERENCES "
                    "projects(id),rev INTEGER NOT NULL,PRIMARY KEY(provider,native),FOREIGN "
                    "KEY(project,rev) REFERENCES policies(project,rev))");
                sql("CREATE TABLE receipts(provider TEXT,native INTEGER,kind INTEGER,attempt "
                    "INTEGER,result INTEGER NOT NULL,source TEXT NOT NULL,PRIMARY "
                    "KEY(provider,native,kind,attempt),FOREIGN KEY(provider,native) REFERENCES "
                    "tasks(provider,native) ON DELETE CASCADE)");
                sql("CREATE TRIGGER pinned BEFORE UPDATE ON tasks BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER received BEFORE UPDATE ON receipts BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("PRAGMA user_version=8");
            }
            if (v < 9) {
                sql("CREATE TABLE works(id INTEGER PRIMARY KEY AUTOINCREMENT,project TEXT NOT NULL "
                    "REFERENCES projects(id),title TEXT NOT NULL,goal TEXT NOT NULL,owner TEXT NOT "
                    "NULL,paths TEXT NOT NULL,phase INTEGER NOT NULL,ending INTEGER NOT NULL,rev "
                    "INTEGER NOT NULL,space TEXT NOT NULL,fingerprint TEXT NOT NULL,result INTEGER NOT "
                    "NULL)");
                sql("CREATE TABLE lineage(id INTEGER PRIMARY KEY AUTOINCREMENT,work INTEGER NOT NULL "
                    "REFERENCES works(id),who TEXT NOT NULL,event TEXT NOT NULL,created TEXT NOT "
                    "NULL)");
                sql("CREATE TRIGGER steady BEFORE UPDATE OF project,title,goal ON works BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER promised BEFORE UPDATE OF rev ON works WHEN OLD.rev<>0 AND "
                    "NEW.rev<>OLD.rev BEGIN SELECT RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER told BEFORE UPDATE ON lineage BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER retold BEFORE DELETE ON lineage BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("PRAGMA user_version=9");
            }
            if (v < 10) {
                sql("ALTER TABLE works ADD COLUMN expects TEXT NOT NULL DEFAULT ''");
                sql("ALTER TABLE works ADD COLUMN bug INTEGER NOT NULL DEFAULT 0");
                sql("CREATE TRIGGER agreed BEFORE UPDATE OF expects,bug ON works BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("CREATE TABLE findings(id INTEGER PRIMARY KEY AUTOINCREMENT,work INTEGER NOT NULL "
                    "REFERENCES works(id),rule INTEGER NOT NULL,part INTEGER NOT NULL,result INTEGER "
                    "NOT NULL,who TEXT NOT NULL,note TEXT NOT NULL,places TEXT NOT NULL,fingerprint "
                    "TEXT NOT NULL,created TEXT NOT NULL)");
                sql("CREATE TRIGGER judged BEFORE UPDATE ON findings BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER rejudged BEFORE DELETE ON findings BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("PRAGMA user_version=10");
            }
            if (v < 11) {
                sql("ALTER TABLE works ADD COLUMN maker TEXT NOT NULL DEFAULT ''");
                sql("ALTER TABLE works ADD COLUMN model TEXT NOT NULL DEFAULT ''");
                sql("ALTER TABLE works ADD COLUMN effort TEXT NOT NULL DEFAULT ''");
                sql("CREATE TRIGGER made BEFORE UPDATE OF maker ON works WHEN OLD.rev<>0 AND "
                    "NEW.maker<>OLD.maker BEGIN SELECT RAISE(ABORT,'immutable'); END");
                sql("PRAGMA user_version=11");
            }
            if (v < 12) {
                sql("DROP TRIGGER made");
                sql("CREATE TRIGGER made BEFORE UPDATE OF maker ON works WHEN OLD.rev<>0 AND "
                    "NEW.maker<>OLD.maker AND (OLD.phase<>2 OR OLD.maker='' OR NEW.maker='') BEGIN "
                    "SELECT RAISE(ABORT,'immutable'); END");
                sql("PRAGMA user_version=12");
            }
            if (v < 13) {
                sql("CREATE TABLE lessons(id INTEGER PRIMARY KEY AUTOINCREMENT,project TEXT NOT NULL,"
                    "title TEXT NOT NULL,work INTEGER NOT NULL DEFAULT 0,caught TEXT NOT NULL DEFAULT "
                    "'',dropped INTEGER NOT NULL DEFAULT 0,created TEXT NOT NULL)");
                sql("CREATE TABLE corrections(id INTEGER PRIMARY KEY AUTOINCREMENT,work INTEGER NOT "
                    "NULL REFERENCES works(id),project TEXT NOT NULL,words TEXT NOT NULL,source TEXT "
                    "NOT NULL,files TEXT NOT NULL,lesson INTEGER NOT NULL DEFAULT 0,created TEXT NOT "
                    "NULL)");
                sql("CREATE TRIGGER corrected BEFORE UPDATE OF work,project,words,source,files ON "
                    "corrections BEGIN SELECT RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER uncorrected BEFORE DELETE ON corrections BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("CREATE TRIGGER moved BEFORE UPDATE OF project,title ON lessons BEGIN SELECT "
                    "RAISE(ABORT,'immutable'); END");
                sql("PRAGMA user_version=13");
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
std::vector<Event> Store::trace() const {
    std::vector<Event> result;
    auto q = sql("SELECT provider,native,seq,kind FROM events ORDER BY id");
    while (q.next()) {
        auto kind = q.value(3).toInt();
        require(kind >= 0 && kind <= int(Kind::disconnect));
        result.push_back(
            {{q.value(0).toString().toStdString(), q.value(1).toInt()}, q.value(2).toInt(), Kind(kind)});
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
QString Store::setting(const QString &name) const {
    auto q = sql("SELECT value FROM settings WHERE name=?", {name});
    return q.next() ? q.value(0).toString() : QString();
}
void Store::setting(const QString &name, const QString &value) {
    sql("INSERT INTO settings VALUES(?,?) ON CONFLICT(name) DO UPDATE SET value=excluded.value",
        {name, value.isNull() ? QString("") : value});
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
std::vector<Project> Store::projects() const {
    std::vector<Project> result;
    auto q = sql("SELECT id,name,folder,readOnly FROM projects ORDER BY rowid");
    while (q.next())
        result.push_back(
            {q.value(0).toString(), q.value(1).toString(), q.value(2).toString(), q.value(3).toBool()});
    return result;
}
void Store::enroll(const Project &p) {
    require(!p.id.isEmpty() && !p.name.trimmed().isEmpty() && !p.folder.isEmpty());
    sql("INSERT INTO projects VALUES(?,?,?,?)", {p.id, p.name, p.folder, int(p.readOnly)});
}
void Store::readOnly(const QString &project, bool on) {
    require(sql("UPDATE projects SET readOnly=? WHERE id=?", {int(on), project}).numRowsAffected() == 1);
}
void Store::forget(const QString &project) {
    sql("PRAGMA secure_delete=ON");
    transaction([&] {
        require(sql("SELECT 1 FROM projects WHERE id=?", {project}).next());
        std::vector<std::pair<QString, QString>> locks;
        {
            auto q = sql("SELECT name,sql FROM sqlite_master WHERE type='trigger' AND sql LIKE '%BEFORE "
                         "DELETE ON%'");
            while (q.next())
                locks.emplace_back(q.value(0).toString(), q.value(1).toString());
        }
        for (const auto &[name, text] : locks)
            sql("DROP TRIGGER " + name);
        const QString jobs = " IN (SELECT id FROM works WHERE project=?)";
        for (const auto &line :
             {"DELETE FROM findings WHERE work" + jobs, "DELETE FROM lineage WHERE work" + jobs,
              QString("DELETE FROM corrections WHERE project=?"),
              QString("DELETE FROM lessons WHERE project=?"),
              QString("DELETE FROM settings WHERE name IN (SELECT kind||id FROM works,(SELECT 'tried:' "
                      "AS kind UNION SELECT 'roam:' UNION SELECT 'clip:') WHERE project=?)"),
              QString("DELETE FROM works WHERE project=?"), QString("DELETE FROM tasks WHERE project=?"),
              QString("DELETE FROM trials WHERE project=?"),
              QString("DELETE FROM active WHERE project=?"),
              QString("DELETE FROM revisions WHERE project=?"),
              QString("DELETE FROM policies WHERE project=?"),
              QString("DELETE FROM projects WHERE id=?")})
            sql(line, {project});
        const QString tail = ":" + project;
        sql("DELETE FROM settings WHERE substr(name,-length(?))=?", {tail, tail});
        sql("DELETE FROM settings WHERE name='project' AND value=?", {project});
        for (const auto &[name, text] : locks)
            sql(text);
    });
}
std::vector<Revision> Store::revisions(const QString &project) const {
    std::vector<Revision> result;
    auto q = sql("SELECT p.rev,r.reason,r.created,r.overrides,r.bindings FROM policies p LEFT JOIN "
                 "revisions r ON r.project=p.project AND r.rev=p.rev WHERE p.project=? ORDER BY p.rev "
                 "DESC",
                 {project});
    while (q.next()) {
        std::optional<policy::Draft> overrides;
        if (!q.isNull(3))
            overrides = decode(q.value(3).toByteArray());
        result.push_back({q.value(0).toInt(), q.value(1).toString(), q.value(2).toString(), overrides,
                          q.value(4).toByteArray()});
    }
    return result;
}
void Store::adopt(const std::vector<Task> &tasks, const std::vector<Receipt> &receipts) {
    transaction([&] {
        sql("DELETE FROM tasks");
        for (const auto &t : tasks)
            sql("INSERT INTO tasks VALUES(?,?,?,?)",
                {QString::fromStdString(t.key.provider), t.key.native, t.project, t.revision});
        for (const auto &r : receipts)
            record(r);
    });
}
void Store::record(const Receipt &r) {
    const auto provider = QString::fromStdString(r.key.provider);
    require(r.attempt > 0 && r.check > policy::Check::none && r.check <= policy::Check::independent &&
            r.result >= policy::Result::pass && r.result <= policy::Result::skipped);
    require(sql("INSERT INTO receipts SELECT ?,?,?,?,?,? WHERE ? > (SELECT COALESCE(MAX(attempt),0) "
                "FROM receipts WHERE provider=? AND native=? AND kind=?)",
                {provider, r.key.native, int(r.check), r.attempt, int(r.result), r.source, r.attempt,
                 provider, r.key.native, int(r.check)})
                .numRowsAffected() == 1);
}
std::vector<Task> Store::tasks() const {
    std::vector<Task> result;
    auto q = sql("SELECT provider,native,project,rev FROM tasks ORDER BY rowid");
    while (q.next())
        result.push_back({{q.value(0).toString().toStdString(), q.value(1).toInt()},
                          q.value(2).toString(),
                          q.value(3).toInt()});
    return result;
}
std::vector<Receipt> Store::receipts() const {
    std::vector<Receipt> result;
    auto q = sql("SELECT provider,native,kind,attempt,result,source FROM receipts ORDER BY attempt");
    while (q.next()) {
        const auto check = q.value(2).toInt();
        const auto outcome = q.value(4).toInt();
        require(check > 0 && check <= int(policy::Check::independent) && outcome >= 0 &&
                outcome <= int(policy::Result::skipped));
        result.push_back({{q.value(0).toString().toStdString(), q.value(1).toInt()},
                          policy::Check(check),
                          q.value(3).toInt(),
                          policy::Result(outcome),
                          q.value(5).toString()});
    }
    return result;
}
int Store::add(const Work &w) {
    require(!w.title.trimmed().isEmpty() && !w.owner.isEmpty() && w.phase == Phase::queued);
    const auto text = [](const QString &s) { return s.isNull() ? QString("") : s; };
    return sql("INSERT INTO works(project,title,goal,owner,paths,phase,ending,rev,space,fingerprint,"
               "result,expects,bug,maker,model,effort) VALUES(?,?,?,?,?,?,0,0,'','',?,?,?,?,?,?)",
               {w.project, w.title, text(w.goal), w.owner, text(w.paths.join('\n')), int(w.phase),
                int(policy::Result::missing), text(w.expects.join('\n')), int(w.bug), text(w.maker),
                text(w.model), text(w.effort)})
        .lastInsertId()
        .toInt();
}
void Store::save(const Work &w) {
    const auto text = [](const QString &s) { return s.isNull() ? QString("") : s; };
    require(sql("UPDATE works SET owner=?,paths=?,phase=?,ending=?,rev=?,space=?,fingerprint=?,maker=?,"
                "model=?,effort=? "
                "WHERE id=?",
                {w.owner, text(w.paths.join('\n')), int(w.phase), int(w.ending), w.revision,
                 text(w.space), text(w.fingerprint), text(w.maker), text(w.model), text(w.effort), w.id})
                .numRowsAffected() == 1);
}
std::vector<Work> Store::works() const {
    std::vector<Work> result;
    auto q = sql("SELECT "
                 "id,project,title,goal,owner,paths,phase,ending,rev,space,fingerprint,expects,bug,"
                 "maker,model,effort "
                 "FROM works ORDER BY id");
    while (q.next()) {
        const auto phase = q.value(6).toInt();
        const auto ending = q.value(7).toInt();
        require(phase >= 0 && phase <= int(Phase::ended) && ending >= 0 &&
                ending <= int(Ending::proposed));
        Work w{q.value(0).toInt(),
               q.value(1).toString(),
               q.value(2).toString(),
               q.value(3).toString(),
               q.value(4).toString(),
               q.value(5).toString().split('\n', Qt::SkipEmptyParts),
               Phase(phase),
               Ending(ending),
               q.value(8).toInt(),
               q.value(9).toString(),
               q.value(10).toString(),
               {},
               q.value(11).toString().split('\n', Qt::SkipEmptyParts),
               q.value(12).toBool(),
               q.value(13).toString(),
               q.value(14).toString(),
               q.value(15).toString()};
        for (const auto &n : notes(w.id))
            if (n.event == "worked" && !w.contributors.contains(n.who))
                w.contributors.append(n.who);
        result.push_back(w);
    }
    return result;
}
void Store::note(int work, const QString &who, const QString &event) {
    sql("INSERT INTO lineage(work,who,event,created) VALUES(?,?,?,datetime('now'))", {work, who, event});
}
std::vector<Note> Store::notes(int work) const {
    std::vector<Note> result;
    auto q = sql("SELECT who,event FROM lineage WHERE work=? ORDER BY id", {work});
    while (q.next())
        result.push_back({q.value(0).toString(), q.value(1).toString()});
    return result;
}
int Store::correct(const Correction &c) {
    require(c.work > 0 && !c.project.isEmpty() && !c.words.trimmed().isEmpty());
    const auto text = [](const QString &s) { return s.isNull() ? QString("") : s; };
    return sql("INSERT INTO corrections(work,project,words,source,files,created) "
               "VALUES(?,?,?,?,?,datetime('now'))",
               {c.work, c.project, c.words, text(c.commit), text(c.files.join('\n'))})
        .lastInsertId()
        .toInt();
}
void Store::file(int correction, int lesson) {
    require(lesson <= 0 ||
            sql("SELECT 1 FROM lessons l JOIN corrections c ON c.project=l.project WHERE l.id=? AND "
                "c.id=?",
                {lesson, correction})
                .next());
    require(sql("UPDATE corrections SET lesson=? WHERE id=?", {lesson, correction}).numRowsAffected() ==
            1);
}
std::vector<Correction> Store::corrections(const QString &project) const {
    std::vector<Correction> result;
    auto q = sql("SELECT id,work,project,words,source,files,lesson FROM corrections WHERE project=? "
                 "ORDER BY id",
                 {project});
    while (q.next())
        result.push_back({q.value(0).toInt(), q.value(1).toInt(), q.value(2).toString(),
                          q.value(3).toString(), q.value(4).toString(),
                          q.value(5).toString().split('\n', Qt::SkipEmptyParts), q.value(6).toInt()});
    return result;
}
int Store::teach(const Lesson &l) {
    require(!l.project.isEmpty() && !l.title.trimmed().isEmpty());
    return sql("INSERT INTO lessons(project,title,created) VALUES(?,?,datetime('now'))",
               {l.project, l.title})
        .lastInsertId()
        .toInt();
}
void Store::save(const Lesson &l) {
    require(sql("UPDATE lessons SET work=?,caught=?,dropped=? WHERE id=?",
                {l.work, l.caught.isNull() ? QString("") : l.caught, int(l.dropped), l.id})
                .numRowsAffected() == 1);
}
std::vector<Lesson> Store::lessons(const QString &project) const {
    std::vector<Lesson> result;
    auto q = sql("SELECT id,project,title,work,caught FROM lessons WHERE project=? AND dropped=0 "
                 "ORDER BY id",
                 {project});
    while (q.next())
        result.push_back({q.value(0).toInt(), q.value(1).toString(), q.value(2).toString(),
                          q.value(3).toInt(), q.value(4).toString()});
    return result;
}
void Store::judge(std::vector<Finding> &round) {
    const auto text = [](const QString &s) { return s.isNull() ? QString("") : s; };
    transaction([&] {
        for (auto &f : round) {
            require(f.rule >= policy::Id::comments && f.rule <= policy::Id::review && f.part >= 0 &&
                    f.result >= policy::Result::pass && f.result <= policy::Result::unsure);
            f.id = sql("INSERT INTO findings(work,rule,part,result,who,note,places,fingerprint,created) "
                       "VALUES(?,?,?,?,?,?,?,?,datetime('now'))",
                       {f.work, int(f.rule), f.part, int(f.result), text(f.who), text(f.note),
                        text(f.places.join('\n')), text(f.fingerprint)})
                       .lastInsertId()
                       .toInt();
        }
    });
}
std::vector<Finding> Store::findings() const {
    std::vector<Finding> result;
    auto q =
        sql("SELECT id,work,rule,part,result,who,note,places,fingerprint FROM findings ORDER BY id");
    while (q.next()) {
        const auto rule = q.value(2).toInt();
        const auto outcome = q.value(4).toInt();
        require(rule >= 0 && rule <= int(policy::Id::review) && outcome >= 0 &&
                outcome <= int(policy::Result::unsure));
        result.push_back({q.value(0).toInt(), q.value(1).toInt(), policy::Id(rule), q.value(3).toInt(),
                          policy::Result(outcome), q.value(5).toString(), q.value(6).toString(),
                          q.value(7).toString().split('\n', Qt::SkipEmptyParts), q.value(8).toString()});
    }
    return result;
}
bool Store::activate(const QString &project, int expected, const policy::Draft &overrides,
                     const QString &reason, const QByteArray &bindings) {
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
        sql("INSERT INTO revisions VALUES(?,?,?,?,?,datetime('now'))",
            {project, expected + 1, encode(overrides), bindings.isNull() ? QByteArray("") : bindings,
             reason.isNull() ? QString("") : reason});
        ok = true;
    });
    return ok;
}

policy::Profile Store::pin(const QString &run, const QString &provider) {
    const QString project = "Disposable";
    if (!revision(project))
        require(activate(project, 0, {}));
    policy::Profile pinned{};
    transaction([&] {
        int rev = revision(project);
        pinned = snapshot(project, rev);
        sql("INSERT INTO trials(run,provider,project,rev,status) VALUES(?,?,?,?,'Outcome unknown')",
            {run, provider, project, rev});
    });
    return pinned;
}
void Store::unguided(const QString &run) {
    require(sql("UPDATE trials SET guidance='acknowledged' WHERE run=? AND guidance='pending' AND "
                "ended=0",
                {run})
                .numRowsAffected() == 1);
}
void Store::delivered(const QString &run) {
    require(sql("UPDATE trials SET delivered=1,guidance=CASE guidance WHEN 'pending' THEN 'delivered' "
                "ELSE guidance END WHERE run=? AND delivered=0 AND ended=0",
                {run})
                .numRowsAffected() == 1);
}
void Store::pending(const QString &run, const QString &key) {
    require(sql("UPDATE trials SET decision=? WHERE run=? AND decision IS NULL AND delivered=1 AND "
                "ended=0",
                {key, run})
                .numRowsAffected() == 1);
}
bool Store::claim(const QString &run, const QString &key, bool grant) {
    return sql("UPDATE trials SET granted=? WHERE run=? AND decision=? AND granted IS NULL AND "
               "ended=0",
               {int(grant), run, key})
               .numRowsAffected() == 1;
}
void Store::report(const QString &run, const QString &status, std::optional<bool> match) {
    require(sql("UPDATE trials SET status=?,exactMatch=?,ended=1 WHERE run=? AND ended=0",
                {status, match ? QVariant(int(*match)) : QVariant(), run})
                .numRowsAffected() == 1);
}
void Store::confirm(const QString &run) {
    require(sql("UPDATE trials SET reviewed=1,status='Verified · exact match + manual review' WHERE "
                "run=? AND delivered=1 AND exactMatch=1 AND rowid=(SELECT MAX(rowid) FROM trials) AND "
                "status='Finished · exact match' AND rev=(SELECT rev FROM active WHERE "
                "project=trials.project)",
                {run})
                .numRowsAffected() == 1);
}
QString Store::lastReport() const {
    auto q = sql("SELECT provider,status,guidance FROM trials ORDER BY rowid DESC LIMIT 1");
    if (!q.next())
        return {};
    return q.value(0).toString() + (q.value(2) == "acknowledged" ? " without guidance · " : " · ") +
           q.value(1).toString();
}
}
