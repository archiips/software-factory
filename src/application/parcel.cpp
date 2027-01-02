#include "crew.hpp"
#include "risk.hpp"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <algorithm>
namespace live {
using namespace office;
using policy::Result;
namespace {
const QString outdated = "It changed on GitHub after the app checked it, so look at it again.";
QString calm(QString text) {
    static const QRegularExpression live("([@#])");
    return text.simplified().replace('<', "&lt;").replace(live, QStringLiteral("\\1\u200b"));
}
QList<int> carriedJobs(const QStringList &subjects) {
    static const QRegularExpression made("\\ACombine job-(\\d+)\\z");
    QList<int> ids;
    for (const auto &subject : subjects)
        if (const auto found = made.match(subject); found.hasMatch())
            ids.append(found.captured(1).toInt());
    return ids;
}
}
bool safe(const QString &advice) {
    return advice.startsWith("Safe to merge.");
}
void Crew::weigh() {
    parcel = practising(project) ? std::nullopt : outgoing(home(project), post);
}
void Crew::gather() {
    if (practising(project))
        return;
    for (auto &w : works)
        if (w.project == project && !probe(w))
            weigh(w);
    if (!merged.isEmpty() || !offering(project).isEmpty())
        return;
    bool any = false;
    for (const auto &w : works) {
        if (w.project != project || w.ending == Ending::accepted || w.ending == Ending::dropped ||
            w.ending == Ending::proposed)
            continue;
        if (w.maker.isEmpty() || !ready(w))
            return;
        any = true;
    }
    if (any)
        combine();
}
std::vector<Crew::Pull> Crew::recorded(const QString &where) const {
    const auto saved = QJsonDocument::fromJson(store.setting("sent:" + where).toUtf8()).object();
    std::vector<Pull> all;
    if (saved.contains("link") && !saved["closed"].toBool())
        all.push_back({saved["link"].toString(), saved["head"].toString(), {}, true});
    for (const auto &value : saved["pulls"].toArray()) {
        Pull pull{value[u"link"].toString(),  value[u"head"].toString(),   {},
                  value[u"local"].toBool(),   value[u"advice"].toString(), value[u"willing"].toBool(),
                  value[u"since"].toInteger()};
        for (const auto &id : value[u"jobs"].toArray())
            pull.jobs.append(id.toInt());
        all.push_back(std::move(pull));
    }
    return all;
}
void Crew::record(const QString &where, const std::vector<Pull> &all) {
    QJsonArray saved;
    for (const auto &pull : all) {
        QJsonArray jobs;
        for (const int id : pull.jobs)
            jobs.append(id);
        saved.append(QJsonObject{{"link", pull.link},
                                 {"head", pull.head},
                                 {"jobs", jobs},
                                 {"local", pull.local},
                                 {"advice", pull.advice},
                                 {"willing", pull.willing},
                                 {"since", pull.since}});
    }
    store.setting("sent:" + where,
                  QJsonDocument(QJsonObject{{"pulls", saved}}).toJson(QJsonDocument::Compact));
    if (where == project)
        pulls = all;
}
bool Crew::delivering() const {
    return parcel && store.setting(slot("deliver")) == "yes";
}
void Crew::deliver(bool on) {
    if (practising(project))
        return;
    trouble.clear();
    store.setting(slot("deliver"), on ? "yes" : "no");
    if (!on) {
        doubt(project);
        if (reach(project) == Reach::hands)
            store.setting("reach:" + project, QString::number(int(Reach::checks)));
    }
    if (delivering() && !merged.isEmpty() && merged.value("check").toInt() == int(Result::pass))
        return offer();
    publish();
}
QString Crew::link(int job) const {
    for (const auto &pull : pulls)
        if (pull.jobs.contains(job))
            return pull.link;
    return {};
}
QVariantMap Crew::github() const {
    if (!parcel)
        return {};
    QStringList links;
    QVariantMap advice;
    QStringList sound;
    QStringList stale;
    bool here = false;
    for (const auto &pull : pulls) {
        links.append(pull.link);
        const auto words = counsel(pull);
        advice.insert(pull.link, words);
        if (!pull.local && safe(words))
            sound.append(pull.link);
        if (pull.advice == overtaken())
            stale.append(pull.link);
        here = here || (pull.local && pull.head == parcel->head);
    }
    const auto choice = store.setting(slot("deliver"));
    return {{"repo", parcel->repo},
            {"ahead", parcel->ahead},
            {"files", parcel->files},
            {"sending", courier != nullptr && !trip.watching && !trip.merging && trip.where == project},
            {"links", links},
            {"advice", advice},
            {"safe", sound},
            {"stale", stale},
            {"undo", undoable()},
            {"merging", courier != nullptr && trip.merging && trip.where == project},
            {"sent", here},
            {"chosen", !choice.isEmpty()},
            {"deliver", choice == "yes"},
            {"earned",
             choice == "yes" && store.setting("trust:" + project).isEmpty() && !trusted() && earned()},
            {"trusted", trusted()},
            {"held", held()},
            {"alone", told()},
            {"record", tally()},
            {"news", lately}};
}
Parcel Crew::wrap(const Outgoing &load, const QString &link) const {
    Parcel out{home(project), load.repo, load.head, {}, link, {}, {}};
    QStringList titles;
    QStringList planned;
    QStringList parts;
    bool ran = true;
    bool used = true;
    bool mixed = false;
    const auto carried = carriedJobs(load.subjects);
    const bool back = restores(carried, load.head);
    for (const int id : carried) {
        const auto w = std::ranges::find(works, id, &Work::id);
        if (w == works.end() || w->project != project)
            continue;
        titles.append(w->title);
        planned += w->paths;
        QString text = "### " + calm(w->title) + "\n\n" + calm(w->goal) + "\n\n";
        for (const auto &wish : wishes(*w))
            text += "Then asked for: " + calm(wish) + "\n\n";
        QString who;
        bool tested = false;
        for (const auto rule : policy::checked(book(*w).profile, scope(*w)))
            for (int part = 0; part < this->parts(*w, rule).size(); ++part) {
                const auto result = outcome(*w, rule, part);
                if (const auto *last = latest(*w, rule, part)) {
                    if (last->who == "The app")
                        tested |= result == Result::pass;
                    else if (who.isEmpty())
                        who = last->who;
                }
                const auto named = this->parts(*w, rule)[part];
                if (result != Result::unsupported)
                    text += (result == Result::pass ? "- [x] " : "- [ ] ") +
                            calm(!named.isEmpty()            ? named
                                 : rule == policy::Id::tests ? "The project's tests"
                                                             : "The project's rules") +
                            "\n";
            }
        ran &= tested;
        bool tried = false;
        if (const auto seen = current(*w))
            for (const auto &item : (*seen)["items"].toArray()) {
                const bool works = item[u"result"].toInt() == int(Result::pass);
                const auto change = item[u"change"].toString();
                const bool gone = item[u"result"].toInt() == int(Result::skipped) &&
                                  item[u"note"].toString().isEmpty() && !change.isEmpty();
                if (gone && back)
                    continue;
                if (change.isEmpty() && item[u"result"].toInt() == int(Result::fail) &&
                    item[u"note"].toString().startsWith("Known problem: ")) {
                    text += "- Not from this work: " + calm(item[u"title"].toString()) + ". " +
                            calm(item[u"note"].toString()) + "\n";
                    continue;
                }
                auto why = gone ? change : item[u"note"].toString();
                if (why.isEmpty() || item[u"result"].toInt() == int(Result::fail))
                    why = (why + " " + (*seen)["note"].toString()).trimmed();
                tried |= works;
                text += (works ? "- [x] " : "- [ ] ") + QString("Tried like a user: ") +
                        calm(item[u"title"].toString()) + (works ? "" : ". " + calm(why)) + "\n";
            }
        if (const auto seen = current(*w)) {
            for (const auto &promise : (*seen)["untested"].toArray())
                text += "- [ ] Not tried: " + calm(promise.toString()) + "\n";
            if (const auto gap = (*seen)["gap"].toString(); !gap.isEmpty())
                text += "- [ ] " + calm(gap) + "\n";
        }
        used &= tried;
        QStringList tools = workers(*w);
        if (!w->model.isEmpty())
            tools.append(w->model);
        const auto judge = judgedBy(*w);
        text +=
            "\n" +
            (w->contributors.isEmpty()
                 ? QString("Done by the app")
                 : QString("Built by a bot") +
                       (tools.isEmpty() ? "" : " with " + calm(tools.join(", ")))) +
            (who.isEmpty() ? "."
                           : ". Checked by " + QString(who == "You" ? "you" : "a different bot") +
                                 (who == "You" || judge.isEmpty() ? "" : " with " + calm(judge)) + ".") +
            "\n";
        QString note;
        for (const auto &n : store.notes(w->id))
            if (n.event == "tried the jobs together")
                mixed = true;
            else if (n.event.startsWith("said: "))
                note = n.event.mid(6);
        if (!note.isEmpty())
            text += "\n> " + calm(note) + "\n";
        parts.append(text);
    }
    out.title = titles.isEmpty() ? "Latest changes"
                : titles.size() == 1
                    ? titles[0]
                    : titles[0] + " and " + QString::number(titles.size() - 1) + " more";
    if (parts.isEmpty())
        parts.append("Changes made on this Mac.\n");
    if (titles.size() > 1)
        parts.append(mixed ? "The app also looked for problems between these jobs.\n"
                           : "Nobody looked for problems between these jobs.\n");
    const auto changes = readChanges(difference(out.folder, load));
    const auto careful = back ? QString()
                         : changes.size() < static_cast<size_t>(load.files.size())
                             ? QString("Look at all of it. The app couldn't read the whole change.")
                             : warning(risks(changes, planned, readCareful(home(project), load.base)));
    const bool whole = !titles.isEmpty() && ran && used && (titles.size() == 1 || mixed) &&
                       parts.filter("- [ ] ").isEmpty();
    const QString left =
        titles.isEmpty() ? "Nobody has checked this. Try it yourself first."
        : whole && back  ? "This puts the project back exactly as it was before."
        : whole          ? "The app tested this and tried it like a user would."
        : used           ? "The app tried this like a user would. Look at anything that isn't ticked."
        : ran            ? "The tests passed, but nobody has used it. Try it yourself first."
                         : "Nobody has run this. Try it yourself first.";
    out.advice = whole && careful.isEmpty() ? "Safe to merge. " + left
                 : careful.isEmpty()        ? left
                                            : careful + " " + left;
    out.body = parts.join("\n") + "\n### Before you merge\n\n" + calm(out.advice) +
               "\n\nSent by Software Factory.\n";
    auto slug = titles.isEmpty() ? QString("changes") : titles[0].toLower();
    static const QRegularExpression other("[^a-z0-9]+");
    slug = slug.replace(other, "-").left(40);
    while (slug.startsWith('-'))
        slug.remove(0, 1);
    while (slug.endsWith('-'))
        slug.chop(1);
    out.branch = "software-factory/" + (slug.isEmpty() ? "changes" : slug) + "-" + load.head.left(7);
    return out;
}
QJsonObject Crew::offering(const QString &where) const {
    return QJsonDocument::fromJson(store.setting("offering:" + where).toUtf8()).object();
}
bool Crew::away(int job) {
    const auto *w = find(job);
    if (!w || !offering(w->project)["jobs"].toArray().contains(job))
        return false;
    trouble = "This work is on its way to GitHub. Try again in a moment.";
    publish();
    return true;
}
bool Crew::recall(bool pressed) {
    const auto kept = offering(project);
    if (kept.isEmpty())
        return false;
    QList<int> jobs;
    for (const auto &id : kept["jobs"].toArray())
        jobs.append(id.toInt());
    trip = {project, kept["head"].toString(),  jobs, kept["space"].toString(),
            false,   kept["advice"].toString()};
    trip.recalling = true;
    trip.pressed = pressed;
    courier = std::make_unique<Courier>(
        post, Parcel{home(project), parcel->repo, trip.head, kept["branch"].toString(), {}, {}, {}});
    connect(courier.get(), &Courier::finished, this, &Crew::carried);
    courier->recall();
    publish();
    return true;
}
void Crew::recalled(const Courier &done) {
    if (!done.link().isEmpty()) {
        if (trip.where == project)
            trouble.clear();
        return sent(done);
    }
    if (done.answered())
        store.setting("offering:" + trip.where, "");
    if (trip.where == project && (trip.pressed || !trip.worry.isEmpty()))
        trouble = done.answered() ? trip.worry : done.trouble();
}
void Crew::carry(const Outgoing &load, const QString &link, const QString &space) {
    lately.clear();
    const auto ready = wrap(load, link);
    trip = {project, load.head, carriedJobs(load.subjects), space, false, ready.advice};
    if (link.isEmpty()) {
        QJsonArray jobs;
        for (const int id : trip.jobs)
            jobs.append(id);
        store.setting("offering:" + project, QJsonDocument(QJsonObject{{"branch", ready.branch},
                                                                       {"head", trip.head},
                                                                       {"jobs", jobs},
                                                                       {"space", space},
                                                                       {"advice", ready.advice}})
                                                 .toJson(QJsonDocument::Compact));
    }
    courier = std::make_unique<Courier>(post, ready);
    connect(courier.get(), &Courier::finished, this, &Crew::carried);
    courier->send();
    publish();
}
void Crew::offer() {
    if (courier && !trip.watching)
        return publish();
    courier.reset();
    weigh();
    if (!parcel)
        return publish();
    if (recall(true))
        return;
    const auto space = sound();
    if (!space)
        return publish();
    const auto load = outgoing(home(project), post, spaces.tip(*space));
    if (!load || load->ahead == 0) {
        trouble = "The finished work couldn't be read. Put it together again.";
        return publish();
    }
    carry(*load, merged.value("renews").toString(), space->id);
}
void Crew::send() {
    if (courier && !trip.watching)
        return publish();
    courier.reset();
    weigh();
    if (parcel && recall(true))
        return;
    if (!parcel || parcel->ahead == 0)
        return publish();
    trouble.clear();
    const auto last = std::ranges::find(pulls, true, &Pull::local);
    carry(*parcel, last == pulls.end() ? QString() : last->link, {});
}
std::vector<std::pair<QString, Crew::Pull>> Crew::watched() const {
    std::vector<std::pair<QString, Pull>> all;
    if (parcel)
        for (const auto &pull : pulls)
            all.emplace_back(project, pull);
    for (const auto &site : sites)
        if (site.id != project && !practising(site.id))
            for (const auto &pull : recorded(site.id))
                all.emplace_back(site.id, pull);
    return all;
}
void Crew::follow() {
    if (courier || (parcel && recall(false)))
        return;
    const auto all = watched();
    if (all.empty())
        return;
    if (round >= all.size())
        round = 0;
    if (round == 0) {
        if (asked.isValid() && asked.elapsed() < 60000)
            return;
        asked.start();
    }
    const auto &[where, pull] = all[round];
    const auto load = where == project ? parcel : outgoing(home(where), post);
    if (!load || load->repo.isEmpty()) {
        ++round;
        return round < all.size() ? follow() : void();
    }
    trip = {where, {}, {}, {}, true, {}, pull.link};
    courier = std::make_unique<Courier>(
        post,
        Parcel{home(where), load->repo, pull.local ? QString() : pull.head, {}, pull.link, {}, {}});
    connect(courier.get(), &Courier::finished, this, &Crew::carried);
    courier->look();
}
void Crew::sent(const Courier &done) {
    if (!done.uncertain())
        store.setting("offering:" + trip.where, "");
    if (done.link().isEmpty()) {
        if (trip.where == project)
            trouble = done.trouble();
        return;
    }
    auto all = recorded(trip.where);
    std::erase_if(all, [&](const Pull &pull) { return pull.link == done.link(); });
    signs.erase(done.link());
    all.push_back({done.link(), trip.head, trip.jobs, trip.space.isEmpty(), trip.advice,
                   trip.where == project && (trusted() || wished(project, trip.jobs)) && !held(),
                   QDateTime::currentMSecsSinceEpoch()});
    record(trip.where, all);
    if (trip.space.isEmpty())
        return;
    for (const int id : trip.jobs)
        if (auto *w = find(id); w && w->ending == Ending::finished) {
            w->ending = Ending::proposed;
            store.save(*w);
            const auto key = "reopened:" + QString::number(id);
            store.note(id, "The app",
                       store.setting(key).isEmpty() ? "opened a pull request"
                                                    : "updated the pull request");
            store.setting(key, "");
            if (const auto part = spaces.find(w->space))
                spaces.release(*part);
        }
    if (trip.where == project &&
        (merged.value("space").toString() == trip.space ||
         std::ranges::any_of(merged.value("jobs").toList(),
                             [&](const QVariant &id) { return trip.jobs.contains(id.toInt()); })))
        forget();
    if (const auto space = spaces.find(trip.space))
        spaces.release(*space);
    if (trip.where != project)
        store.setting("combined:" + trip.where, "");
}
void Crew::merge(const QString &link) {
    if (courier && !trip.watching)
        return publish();
    courier.reset();
    weigh();
    const auto found = std::ranges::find(pulls, link, &Pull::link);
    if (!parcel || found == pulls.end() || found->local || !safe(found->advice))
        return publish();
    trouble.clear();
    lately.clear();
    trip = {project, found->head, found->jobs, {}, false, {}, link, true};
    courier = std::make_unique<Courier>(
        post, Parcel{home(project), parcel->repo, found->head, {}, link, {}, {}});
    connect(courier.get(), &Courier::finished, this, &Crew::carried);
    courier->merge();
    publish();
}
void Crew::seen(const Courier &done) {
    auto all = recorded(trip.where);
    const auto found = std::ranges::find(all, trip.link, &Pull::link);
    const bool quiet = trip.alone && !done.asked() && !done.behind();
    if (done.settled())
        signs.erase(trip.link);
    else if (done.answered())
        signs[trip.link] = {done.failing(), done.pending()};
    if (!done.settled() || found == all.end()) {
        const QString now = done.moved() ? outdated : done.behind() ? overtaken() : "";
        if (found != all.end() && !now.isEmpty() && !found->advice.isEmpty() && found->advice != now) {
            found->advice = now;
            record(trip.where, all);
        }
        if (trip.alone && found != all.end() && done.asked()) {
            found->willing = false;
            record(trip.where, all);
        }
        if (trip.merging && trip.where == project && !quiet)
            trouble = done.trouble();
        ++round;
        return;
    }
    const auto pull = *found;
    for (const int id : pull.jobs)
        if (reopened(id) == pull.link)
            store.setting("reopened:" + QString::number(id), "");
    all.erase(found);
    record(trip.where, all);
    if (trip.where == project)
        lately = !done.merged()              ? "The pull request was closed, so that work was left out."
                 : trip.alone && done.here() ? "The project on this Mac is up to date."
                 : done.here()               ? "Merged, and the project on this Mac is up to date."
                                             : "Merged on GitHub. Run git pull to get it on this Mac.";
    if (pull.local) {
        if (!done.merged() && trip.where == project)
            lately = "The pull request was closed. The work is still on this Mac.";
        return;
    }
    for (const int id : pull.jobs)
        if (auto *w = find(id); w && w->ending == Ending::proposed) {
            w->ending = done.merged() ? Ending::accepted : Ending::dropped;
            store.save(*w);
            store.note(id, trip.alone ? "The app" : "You", done.merged() ? "merged" : "closed");
        }
    const bool changed = done.edited().unclear || !done.edited().files.isEmpty();
    const bool redone = std::ranges::any_of(pull.jobs, [&](int id) {
        return std::ranges::any_of(store.notes(id), [](const office::Note &one) {
            return one.who == "You" && one.event == "sent back";
        });
    });
    const auto kept = "outcomes:" + trip.where;
    auto outcomes = QJsonDocument::fromJson(store.setting(kept).toUtf8()).array();
    outcomes.append(QJsonObject{{"link", pull.link},
                                {"safe", safe(pull.advice)},
                                {"how", !done.merged() ? "closed"
                                        : changed      ? "edited"
                                        : redone       ? "sent back"
                                                       : "merged"},
                                {"by", trip.alone ? "app" : "you"}});
    while (outcomes.size() > 100)
        outcomes.removeFirst();
    store.setting(kept, QJsonDocument(outcomes).toJson(QJsonDocument::Compact));
    if (done.merged() && !done.commit().isEmpty()) {
        if (trip.merging && !spaces.same(home(trip.where), pull.head, done.commit()))
            doubt(trip.where);
        arrived(trip.where, pull, done.commit());
        if (trip.alone)
            tell(trip.where, pull.jobs);
        if (done.here())
            recheck(trip.where, pull, done.commit());
    }
    noticed(pull.jobs, pull.head, done.edited());
}
void Crew::carried() {
    auto *done = courier.release();
    if (trip.watching || trip.merging)
        seen(*done);
    else if (trip.recalling)
        recalled(*done);
    else
        sent(*done);
    const bool lost = !trip.recalling && done->uncertain() && trip.where == project;
    const bool clear = trip.recalling && trip.pressed && trip.where == project && done->answered() &&
                       done->link().isEmpty();
    const auto again = trip.merging && trip.where == project && done->behind() && done->here() &&
                               !done->settled() && !done->moved()
                           ? trip.link
                           : QString();
    const auto fresh = trip.merging ? QString() : trip.watching ? trip.link : done->link();
    done->deleteLater();
    weigh();
    fade();
    aftermath();
    if (const auto worry = trouble; lost && parcel && recall(false)) {
        trip.worry = worry;
        return;
    }
    if (clear)
        return trip.space.isEmpty() ? send() : offer();
    if (trouble.isEmpty() && alone(fresh))
        return;
    if (!again.isEmpty() && merged.isEmpty())
        return renew(again);
    if (!trip.watching && trouble.isEmpty()) {
        gather();
        if (!courier && delivering() && merged.value("check").toInt() == int(Result::pass) &&
            !merged.isEmpty())
            return offer();
    }
    if (!courier && trip.watching && round > 0 && round < watched().size())
        follow();
    publish();
}
}
