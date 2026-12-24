#pragma once
#include <QString>
#include <vector>
namespace office {
struct Candidate {
    QString kind;
    QString target;
    QString label;
    bool operator==(const Candidate &) const = default;
};
std::vector<Candidate> scout(const QString &folder);
}
