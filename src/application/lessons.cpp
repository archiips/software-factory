#include "lessons.hpp"
#include "review.hpp"
#include <QJsonArray>
#include <QRegularExpression>
#include <algorithm>
namespace live {
using office::Correction;
using office::Lesson;
QString sign(int lesson) {
    return "lesson " + QString::number(lesson);
}
bool bears(const QString &printed, int lesson) {
    const QRegularExpression named("lesson[ _-]?" + QString::number(lesson) + "(?![0-9])",
                                   QRegularExpression::CaseInsensitiveOption);
    return printed.contains(named);
}
QString spoken(const QStringList &subjects) {
    static const QRegularExpression empty(
        "\\A(?:(?:update|create|delete|rename|add) \\S+|add files via upload|apply suggestions? from .*|"
        "(?:fix|fixes|fixed|wip|update|updates|changes?|edits?|tweaks?|more|done|typo)[.!]?)\\z",
        QRegularExpression::CaseInsensitiveOption);
    QStringList told;
    for (const auto &subject : subjects)
        if (const auto text = subject.simplified(); !text.isEmpty() && !empty.match(text).hasMatch())
            told.append(text);
    told.removeDuplicates();
    return told.join("; ");
}
QJsonObject repeatsTask(const std::vector<Correction> &loose, const std::vector<Lesson> &lessons) {
    QJsonArray said, known;
    for (const auto &one : loose)
        said.append(QJsonObject{{"id", one.id}, {"words", one.words}});
    for (const auto &one : lessons)
        known.append(QJsonObject{{"lesson", one.id}, {"title", one.title}});
    return {{"ask", "repeats"}, {"corrections", said}, {"lessons", known}};
}
std::vector<Repeat> readRepeats(const std::vector<QJsonObject> &heard,
                                const std::vector<Correction> &loose,
                                const std::vector<Lesson> &lessons) {
    std::vector<Repeat> all;
    QList<int> used;
    for (const auto &frame : heard) {
        if (frame["type"].toString() != "repeat")
            continue;
        Repeat one{frame["lesson"].toInt(), plain(frame["title"].toString(), 100), {}};
        bool sound = !one.lesson || std::ranges::find(lessons, one.lesson, &Lesson::id) != lessons.end();
        for (const auto &id : frame["corrections"].toArray()) {
            const int from = id.toInt();
            sound = sound && !used.contains(from) && !one.from.contains(from) &&
                    std::ranges::find(loose, from, &Correction::id) != loose.end();
            one.from.append(from);
        }
        if (!sound || one.from.isEmpty() ||
            (!one.lesson && (one.from.size() < 2 || one.title.isEmpty())))
            continue;
        if (one.title.endsWith('.'))
            one.title.chop(1);
        used += one.from;
        all.push_back(one);
    }
    return all;
}
Draft exercise(const Lesson &lesson, const QStringList &said, const QString &owner,
               const QStringList &paths) {
    const auto name = sign(lesson.id);
    return {"Never again: " + lesson.title,
            "The person had to correct this mistake in finished work: " + lesson.title +
                "\nWhat they said each time:\n- " + said.join("\n- ") +
                "\nThe project is right today. Add a check to its test suite that fails whenever "
                "someone makes this mistake again, anywhere it could happen, not only where it "
                "happened before.\n"
                "Use the strongest kind that fits, in this order: change the structure so the mistake "
                "can't be made, use a type or a build rule, scan the code for it, or test the "
                "behavior. Whichever you use, the project's normal test command has to fail when the "
                "mistake is there.\n"
                "Put \"" +
                name + "\" in the check's name, or \"" + QString(name).replace(' ', '_') +
                "\" where names can't have spaces, so the test output shows it. Make its message say "
                "what to do instead.\n"
                "The app runs your check on the versions the person sent back. It must fail there and "
                "pass on the project as it is now. Don't change what the project does. In your summary, "
                "say which kind you used and why a stronger one didn't fit.",
            owner,
            paths,
            {"A check in the project's tests fails when this mistake is made: " + lesson.title,
             "Nothing else about the project changes"}};
}
}
