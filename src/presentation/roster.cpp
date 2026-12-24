#include "roster.hpp"
namespace office {
void Roster::replace(Rows next) {
    beginResetModel();
    rows = std::move(next);
    endResetModel();
}
QVariant Roster::data(const QModelIndex &index, int role) const {
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    auto &s = rows[index.row()];
    switch (role) {
    case Provider:
        return QString::fromStdString(s.key.provider);
    case Native:
        return s.key.native;
    case Status:
        return int(s.state);
    case Connected:
        return s.online;
    case Decisions:
        return s.caps.decisions;
    default:
        return {};
    }
}
}
