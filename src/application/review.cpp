#include "review.hpp"
#include "secrets.hpp"
#include <algorithm>
namespace live {
namespace {
using policy::Id;
using policy::Result;
constexpr qsizetype most = 200000;
constexpr size_t files = 200;
QString key(const Question &q) {
    return QString::fromStdString(policy::name(q.rule)) + "/" + QString::number(q.part);
}
QJsonArray listed(const std::vector<std::pair<int, QString>> &lines) {
    QJsonArray all;
    for (const auto &[number, text] : lines)
        all.append(QJsonObject{{"line", number}, {"text", text}});
    return all;
}
QStringList located(const QJsonArray &places, const std::vector<Added> &change) {
    QStringList known;
    for (const auto &value : places) {
        const auto place = value.toObject();
        const auto file = std::ranges::find(change, place["file"].toString(), &Added::file);
        const int line = place["line"].toInt();
        if (file == change.end() ||
            std::ranges::find(file->lines, line, &std::pair<int, QString>::first) == file->lines.end())
            continue;
        const auto name = hush(file->file) + ":" + QString::number(line);
        if (!known.contains(name) && known.size() < 5)
            known.append(name);
    }
    return known;
}
}
QString plain(const QString &text, qsizetype longest) {
    QString clean;
    for (const auto letter : hush(text))
        if (letter.isPrint() || letter.isSurrogate() || letter.isSpace())
            clean.append(letter);
    return clean.simplified().left(longest).trimmed();
}
bool readable(const std::vector<Added> &change) {
    qsizetype size = 0;
    for (const auto &file : change)
        for (const auto *lines : {&file.lines, &file.removed})
            for (const auto &line : *lines)
                size += line.second.size() + 12;
    return change.size() <= files && size <= most;
}
QJsonObject reviewTask(const std::vector<Question> &questions, const std::vector<Added> &change,
                       const QJsonArray &tries, const std::vector<Use> &uses, const QStringList &wishes,
                       const QStringList &reminders, const QStringList &decided) {
    QJsonArray asked;
    for (const auto &q : questions)
        asked.append(QJsonObject{
            {"key", key(q)}, {"rule", QString::fromStdString(policy::name(q.rule))}, {"text", q.text}});
    QJsonArray read;
    for (const auto &file : change) {
        read.append(QJsonObject{{"file", file.file},
                                {"added", listed(file.lines)},
                                {"removed", listed(file.removed)},
                                {"partial", file.partial},
                                {"deleted", file.deleted}});
    }
    QJsonObject task{{"ask", "review"}, {"questions", asked}, {"change", read}};
    if (!tries.isEmpty())
        task["tries"] = tries;
    if (!reminders.isEmpty())
        task["reminders"] = QJsonArray::fromStringList(reminders);
    if (!decided.isEmpty())
        task["decided"] = QJsonArray::fromStringList(decided);
    if (!wishes.isEmpty())
        task["wishes"] = QJsonArray::fromStringList(wishes);
    QJsonArray elsewhere;
    for (const auto &use : uses)
        elsewhere.append(
            QJsonObject{{"uses", use.name}, {"file", use.file}, {"line", use.line}, {"text", use.text}});
    if (!elsewhere.isEmpty())
        task["elsewhere"] = elsewhere;
    return task;
}
Answer readAnswer(const Question &question, const std::vector<Added> &change,
                  const std::vector<QJsonObject> &heard, bool ok) {
    if (!ok)
        return {Result::error, "The reviewer stopped before it finished."};
    std::vector<QJsonObject> said;
    for (const auto &frame : heard)
        if (frame["type"].toString() == "finding" && frame["key"].toString() == key(question))
            said.push_back(frame);
    if (said.empty())
        return {Result::missing, "The reviewer didn't answer this."};
    const auto verdict = said.front()["answer"].toString();
    if (std::ranges::any_of(said, [&](const auto &f) { return f["answer"].toString() != verdict; }))
        return {Result::unsure, "The reviewer gave two different answers."};
    const auto note = plain(said.front()["note"].toString(), 400);
    const auto places = located(said.front()["places"].toArray(), change);
    if (verdict == "met")
        return {Result::pass, note, places};
    if (verdict == "unsure")
        return {Result::unsure, note, places};
    if (verdict != "not met")
        return {Result::unsure, "The reviewer's answer wasn't clear."};
    if (places.isEmpty() && (question.rule == Id::comments || note.isEmpty()))
        return {Result::unsure, "The reviewer said no, but didn't point at a line."};
    return {Result::fail, note, places};
}
}
