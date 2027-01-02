#pragma once
#include "policy.hpp"
#include "workspace.hpp"
#include <QJsonArray>
#include <QJsonObject>
#include <vector>
namespace live {
struct Question {
    policy::Id rule;
    int part;
    QString text;
};
struct Answer {
    policy::Result result;
    QString note{};
    QStringList places{};
    bool operator==(const Answer &) const = default;
};
QString plain(const QString &text, qsizetype most);
bool readable(const std::vector<Added> &change);
QJsonObject reviewTask(const std::vector<Question> &, const std::vector<Added> &change,
                       const QJsonArray &tries = {}, const std::vector<Use> &uses = {},
                       const QStringList &wishes = {}, const QStringList &reminders = {},
                       const QStringList &decided = {});
Answer readAnswer(const Question &, const std::vector<Added> &change,
                  const std::vector<QJsonObject> &heard, bool ok);
}
