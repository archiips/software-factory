#pragma once
#include "session.hpp"
#include <QAbstractListModel>
namespace office {
class Journal final : public QAbstractListModel {
    Q_OBJECT
    std::vector<Moment> moments;

  public:
    enum Role { Provider = Qt::UserRole + 1, Native, Action, Result };
    int rowCount(const QModelIndex &parent = {}) const override {
        return parent.isValid() ? 0 : static_cast<int>(moments.size());
    }
    QHash<int, QByteArray> roleNames() const override {
        return {{Provider, "provider"}, {Native, "identity"}, {Action, "kind"}, {Result, "outcome"}};
    }
    QVariant data(const QModelIndex &index, int role) const override;
    void replace(std::vector<Moment>);
};
}
