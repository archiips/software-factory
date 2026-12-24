#pragma once
#include "session.hpp"
#include <QAbstractListModel>
namespace office {
class Roster final : public QAbstractListModel {
    Q_OBJECT
    Rows rows;

  public:
    enum Role { Provider = Qt::UserRole + 1, Native, Status, Connected, Decisions };
    int rowCount(const QModelIndex &parent = {}) const override {
        return parent.isValid() ? 0 : static_cast<int>(rows.size());
    }
    QHash<int, QByteArray> roleNames() const override {
        return {{Provider, "provider"},
                {Native, "identity"},
                {Status, "phase"},
                {Connected, "connected"},
                {Decisions, "decisions"}};
    }
    QVariant data(const QModelIndex &index, int role) const override;
    void replace(Rows);
};
}
