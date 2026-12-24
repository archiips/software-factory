#include "journal.hpp"
namespace office {
void Journal::replace(std::vector<Moment> next) {
    beginResetModel();
    moments = std::move(next);
    endResetModel();
}
QVariant Journal::data(const QModelIndex &index, int role) const {
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    auto &m = moments[index.row()];
    switch (role) {
    case Provider:
        return QString::fromStdString(m.event.key.provider);
    case Native:
        return m.event.key.native;
    case Action:
        return int(m.event.kind);
    case Result:
        return int(m.outcome);
    default:
        return {};
    }
}
}
