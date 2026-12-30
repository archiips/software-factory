#pragma once
#include <QJsonObject>
#include <QStringList>
#include <QVariantMap>
#include <optional>
#include <vector>
namespace live {
struct Draft {
    QString title;
    QString goal;
    QString owner;
    QStringList paths;
    QStringList expects;
    bool bug = false;
    QString model{};
    QString effort{};
    QString why{};
    QString maker{};
    bool operator==(const Draft &) const = default;
};
struct Model {
    QString id;
    QString name;
    QString about;
    QStringList efforts;
    QString maker{};
};
struct Plan {
    QString goal;
    QStringList limits;
    QString outcome;
    QString bounds;
    std::vector<Draft> jobs;
    int left = 0;
    bool own = false;
    QStringList fixes{};
    bool operator==(const Plan &) const = default;
};
struct Fact {
    int job;
    QString title;
    QString owner;
    QString standing;
    std::vector<int> proof;
};
struct Claim {
    QString text;
    int job;
    QString standing;
    int proof;
    bool operator==(const Claim &) const = default;
};
struct Update {
    std::vector<Claim> claims;
    int dropped = 0;
    bool operator==(const Update &) const = default;
};
QStringList tidyPaths(const QStringList &paths, bool &ok);
bool covered(const QString &file, const QStringList &paths);
Draft readDraft(const QVariantMap &);
QVariantMap showDraft(const Draft &);
QString flaw(const Draft &, const QStringList &people, const QStringList &limits);
QString slug(const QString &text);
Draft sketch(const QString &goal, const QStringList &limits, const QString &owner);
QJsonObject planTask(const QString &goal, const QStringList &limits, const QStringList &people,
                     const std::vector<Model> &models = {}, const QStringList &fixes = {},
                     const QString &said = {});
std::vector<Model> readModels(const std::vector<QJsonObject> &heard);
void fit(Draft &, const std::vector<Model> &);
std::optional<Plan> readPlan(const std::vector<QJsonObject> &heard, const QStringList &people);
QJsonObject updateTask(const std::vector<Fact> &);
Update readUpdate(const std::vector<QJsonObject> &heard, const std::vector<Fact> &);
}
