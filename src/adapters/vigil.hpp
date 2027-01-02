#pragma once
#include <QObject>
#include <QTimer>
#include <memory>
namespace live {
class Vigil final : public QObject {
    Q_OBJECT
    struct Watch;
    std::unique_ptr<Watch> watch;
    quint32 hold = 0;
    QTimer dawn;

  public:
    Vigil();
    ~Vigil() override;
    Q_DISABLE_COPY_MOVE(Vigil)
    static bool still();
    void keep(bool busy);
    bool keeping() const {
        return hold != 0;
    }
  signals:
    void sleeping();
    void warned();
    void stirred();
    void woken();
};
}
