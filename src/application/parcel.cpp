#include "crew.hpp"
#include "risk.hpp"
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
void Crew::weigh() {
    parcel = practising(project) ? std::nullopt : outgoing(home(project), post);
}
void Crew::gather() {
    if (practising(project))
        return;
    for (auto &w : works)
        if (w.project == project && !probe(w))
            weigh(w);
    if (!merged.isEmpty())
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
        Pull pull{value[u"link"].toString(),
                  value[u"head"].toString(),
                  {},
                  value[u"local"].toBool(),
                  value[u"advice"].toString()};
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
                                 {"advice", pull.advice}});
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
    bool here = false;
    for (const auto &pull : pulls) {
        links.append(pull.link);
        advice.insert(pull.link, pull.advice);
        here = here || (pull.local && pull.head == parcel->head);
    }
    const auto choice = store.setting(slot("deliver"));
    return {{"repo", parcel->repo},
            {"ahead", parcel->ahead},
            {"files", parcel->files},
            {"sending", courier != nullptr && !trip.watching && trip.where == project},
            {"links", links},
            {"advice", advice},
            {"sent", here},
            {"chosen", !choice.isEmpty()},
            {"deliver", choice == "yes"},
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
    for (const int id : carriedJobs(load.subjects)) {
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
                if (result != Result::unsupported)
                    text += (result == Result::pass ? "- [x] " : "- [ ] ") +
                            calm(this->parts(*w, rule)[part]) + "\n";
            }
        ran &= tested;
        bool tried = false;
        if (const auto seen = current(*w))
            for (const auto &item : (*seen)["items"].toArray()) {
                const bool works = item[u"result"].toInt() == int(Result::pass);
                auto why = item[u"note"].toString();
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
            "\nDone by " + calm(w->owner) + (tools.isEmpty() ? "" : " with " + calm(tools.join(", "))) +
            (who.isEmpty() ? "."
                           : ". Checked by " + calm(who) +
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
    const auto careful = changes.size() < static_cast<size_t>(load.files.size())
                             ? QString("Look at all of it. The app couldn't read the whole change.")
                             : warning(risks(changes, planned));
    const bool whole = !titles.isEmpty() && ran && used && (titles.size() == 1 || mixed) &&
                       parts.filter("- [ ] ").isEmpty();
    const QString left =
        titles.isEmpty() ? "Nobody has checked this. Try it yourself first."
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
void Crew::carry(const Outgoing &load, const QString &link, const QString &space) {
    lately.clear();
    const auto ready = wrap(load, link);
    trip = {project, load.head, carriedJobs(load.subjects), space, false, ready.advice};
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
    const auto space = sound();
    if (!space)
        return publish();
    const auto load = outgoing(home(project), post, spaces.tip(*space));
    if (!load || load->ahead == 0) {
        trouble = "The finished work couldn't be read. Put it together again.";
        return publish();
    }
    carry(*load, {}, space->id);
}
void Crew::send() {
    if (courier && !trip.watching)
        return publish();
    courier.reset();
    weigh();
    if (!parcel || parcel->ahead == 0)
        return publish();
    trouble.clear();
    const auto last = std::ranges::find(pulls, true, &Pull::local);
    carry(*parcel, last == pulls.end() ? QString() : last->link, {});
}
void Crew::follow() {
    if (courier || !parcel || pulls.empty())
        return;
    if (round >= pulls.size())
        round = 0;
    if (round == 0) {
        if (asked.isValid() && asked.elapsed() < 60000)
            return;
        asked.start();
    }
    trip = {project, {}, {}, {}, true};
    courier = std::make_unique<Courier>(post, Parcel{home(project),
                                                     parcel->repo,
                                                     pulls[round].local ? QString() : pulls[round].head,
                                                     {},
                                                     pulls[round].link,
                                                     {},
                                                     {}});
    connect(courier.get(), &Courier::finished, this, &Crew::carried);
    courier->look();
}
void Crew::sent(const Courier &done) {
    if (done.link().isEmpty()) {
        if (trip.where == project)
            trouble = done.trouble();
        return;
    }
    auto all = recorded(trip.where);
    std::erase_if(all, [&](const Pull &pull) { return pull.link == done.link(); });
    all.push_back({done.link(), trip.head, trip.jobs, trip.space.isEmpty(), trip.advice});
    record(trip.where, all);
    if (trip.space.isEmpty())
        return;
    for (const int id : trip.jobs)
        if (auto *w = find(id); w && w->ending == Ending::finished) {
            w->ending = Ending::proposed;
            store.save(*w);
            store.note(id, "The app", "opened a pull request");
            if (const auto part = spaces.find(w->space))
                spaces.release(*part);
        }
    if (trip.where == project && merged.value("space").toString() == trip.space)
        return forget();
    if (const auto space = spaces.find(trip.space))
        spaces.release(*space);
    if (trip.where != project)
        store.setting("combined:" + trip.where, "");
}
void Crew::seen(const Courier &done) {
    if (!done.settled() || round >= pulls.size()) {
        if (done.moved() && round < pulls.size() && !pulls[round].advice.isEmpty() &&
            pulls[round].advice != outdated) {
            auto all = pulls;
            all[round].advice = outdated;
            record(project, all);
        }
        ++round;
        return;
    }
    const auto pull = pulls[round];
    auto all = pulls;
    all.erase(all.begin() + static_cast<std::ptrdiff_t>(round));
    record(project, all);
    lately = !done.merged() ? "The pull request was closed, so that work was left out."
             : done.here()  ? "Merged, and the project on this Mac is up to date."
                            : "Merged on GitHub. Run git pull to get it on this Mac.";
    if (pull.local) {
        if (!done.merged())
            lately = "The pull request was closed. The work is still on this Mac.";
        return;
    }
    for (const int id : pull.jobs)
        if (auto *w = find(id); w && w->ending == Ending::proposed) {
            w->ending = done.merged() ? Ending::accepted : Ending::dropped;
            store.save(*w);
            store.note(id, "You", done.merged() ? "merged" : "closed");
        }
    const bool changed = done.edited().unclear || !done.edited().files.isEmpty();
    const auto kept = "outcomes:" + project;
    auto outcomes = QJsonDocument::fromJson(store.setting(kept).toUtf8()).array();
    outcomes.append(QJsonObject{{"link", pull.link},
                                {"safe", pull.advice.startsWith("Safe to merge.")},
                                {"how", !done.merged() ? "closed"
                                        : changed      ? "edited"
                                                       : "merged"}});
    while (outcomes.size() > 100)
        outcomes.removeFirst();
    store.setting(kept, QJsonDocument(outcomes).toJson(QJsonDocument::Compact));
    noticed(pull.jobs, pull.head, done.edited());
}
void Crew::carried() {
    auto *done = courier.release();
    if (trip.watching)
        seen(*done);
    else
        sent(*done);
    done->deleteLater();
    weigh();
    if (!trip.watching && trouble.isEmpty()) {
        gather();
        if (!courier && delivering() && merged.value("check").toInt() == int(Result::pass) &&
            !merged.isEmpty())
            return offer();
    }
    if (!courier && trip.watching && round < pulls.size() && round > 0)
        follow();
    publish();
}
}
