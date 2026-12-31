#include "crew.hpp"
#include "verdicts.hpp"
#include <QCoreApplication>
#include <QDate>
#include <QSysInfo>
#include <algorithm>
#include <array>
namespace live {
using namespace office;
namespace {
QString safe(const QString &event, const QStringList &makers) {
    static const QStringList known{"created",
                                   "suggested",
                                   "started",
                                   "worked",
                                   "finished",
                                   "failed",
                                   "stopped",
                                   "interrupted",
                                   "checked",
                                   "tested it",
                                   "ran the tests",
                                   "tried it like a user",
                                   "tried the jobs together",
                                   "opened a pull request",
                                   "allowed more files",
                                   "asked for a check",
                                   "excused what was tried",
                                   "left out",
                                   "undid it",
                                   "asked again",
                                   "sent back",
                                   "took over",
                                   "handed over",
                                   "merged",
                                   "closed",
                                   "accepted",
                                   "answered",
                                   "took the change out in a copy"};
    if (known.contains(event))
        return event;
    for (const auto &start : {"worked with ", "checked with ", "tested it with ", "moved to "})
        if (event.startsWith(start) && makers.contains(event.mid(qstrlen(start))))
            return event;
    for (const auto &[start, words] : {std::pair{"said: ", "said something"},
                                       {"held: ", "was held up"},
                                       {"wants: ", "asked for a change"},
                                       {"why: ", "gave a reason"},
                                       {"caught: ", "was caught by a check"},
                                       {"removed copy: ", "removed a copy"}})
        if (event.startsWith(start))
            return words;
    return "something else";
}
}
QString Crew::account(const QString &where) const {
    constexpr std::array phases{"waiting", "working", "paused", "ended"};
    constexpr std::array endings{"",        "finished", "failed",   "stopped",
                                 "unknown", "accepted", "left out", "sent to GitHub"};
    constexpr std::array results{"passed", "failed",  "missing",       "out of date", "refused",
                                 "error",  "running", "not supported", "skipped",     "unsure"};
    QStringList names;
    for (const auto &one : makers)
        names.append(called(one.id));
    QStringList lines{
        "Software Factory " + QCoreApplication::applicationVersion() + " report",
        QSysInfo::prettyProductName() + ", " + QDate::currentDate().toString(Qt::ISODate), "",
        "This leaves out the names of your project, jobs and files, and everything you or a "
        "bot wrote.",
        ""};
    const auto found = store.findings();
    int count = 0;
    for (const auto &w : works) {
        if (w.project != where)
            continue;
        const auto how =
            w.phase == Phase::ended ? endings.at(size_t(w.ending)) : phases.at(size_t(w.phase));
        lines << "Job " + QString::number(++count) + ": " + how + ", rules version " +
                     QString::number(w.revision);
        for (const auto &n : store.notes(w.id))
            if (!n.event.startsWith("used: "))
                lines << "  " + safe(n.event, names);
        std::map<std::pair<policy::Id, int>, policy::Result> last;
        for (const auto &f : found)
            if (f.work == w.id)
                last[{f.rule, f.part}] = f.result;
        for (const auto &[which, result] : last)
            lines << "  " + QString::fromStdString(policy::name(which.first)) + " " +
                         QString::number(which.second + 1) + ": " + results.at(size_t(result));
        for (const auto &one : bill(store.notes(w.id))) {
            const auto line = one.toMap();
            lines << "  " + line["seconds"].toString() + " seconds, " + line["tokens"].toString() +
                         " tokens" + (line["unsure"].toBool() ? " or more" : "");
        }
        lines << "";
    }
    if (!count)
        lines << "This project has no jobs yet.";
    return lines.join('\n').trimmed() + "\n";
}
}
