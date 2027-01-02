#include "vigil.hpp"
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <IOKit/IOMessage.h>
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <dispatch/dispatch.h>
#include <mutex>
namespace live {
struct Vigil::Watch {
    Vigil *owner;
    io_connect_t root = 0;
    io_object_t notifier = 0;
    IONotificationPortRef port = nullptr;
    dispatch_queue_t queue = nullptr;
    std::mutex guard;
    long owed = 0;
    void answer() {
        const std::scoped_lock lock(guard);
        if (owed)
            IOAllowPowerChange(root, owed);
        owed = 0;
    }
    static void heard(void *context, io_service_t, natural_t message, void *argument) {
        auto *self = static_cast<Watch *>(context);
        const auto ticket = reinterpret_cast<long>(argument);
        if (message == kIOMessageCanSystemSleep) {
            IOAllowPowerChange(self->root, ticket);
        } else if (message == kIOMessageSystemWillSleep) {
            {
                const std::scoped_lock lock(self->guard);
                self->owed = ticket;
            }
            emit self->owner->warned();
        } else if (message == kIOMessageSystemHasPoweredOn) {
            emit self->owner->stirred();
        }
    }
};
Vigil::Vigil() : watch(std::make_unique<Watch>()) {
    watch->owner = this;
    connect(
        this, &Vigil::warned, this,
        [this] {
            dawn.stop();
            emit sleeping();
            watch->answer();
        },
        Qt::QueuedConnection);
    dawn.setInterval(1000);
    connect(&dawn, &QTimer::timeout, this, [this] {
        if (CGDisplayIsAsleep(CGMainDisplayID()))
            return;
        dawn.stop();
        emit woken();
    });
    connect(this, &Vigil::stirred, this, [this] { dawn.start(); }, Qt::QueuedConnection);
    watch->root = IORegisterForSystemPower(watch.get(), &watch->port, &Watch::heard, &watch->notifier);
    if (!watch->root)
        return;
    watch->queue = dispatch_queue_create("dev.archiips.SoftwareFactory.sleep", nullptr);
    IONotificationPortSetDispatchQueue(watch->port, watch->queue);
}
Vigil::~Vigil() {
    keep(false);
    if (!watch->root)
        return;
    IODeregisterForSystemPower(&watch->notifier);
    IONotificationPortSetDispatchQueue(watch->port, nullptr);
    dispatch_sync_f(watch->queue, nullptr, [](void *) {});
    watch->answer();
    IONotificationPortDestroy(watch->port);
    IOServiceClose(watch->root);
    dispatch_release(watch->queue);
}
bool Vigil::still() {
    return CFPreferencesGetAppBooleanValue(CFSTR("reduceMotion"), CFSTR("com.apple.universalaccess"),
                                           nullptr);
}
void Vigil::keep(bool busy) {
    if (busy == keeping())
        return;
    if (busy) {
        if (IOPMAssertionCreateWithName(kIOPMAssertPreventUserIdleSystemSleep, kIOPMAssertionLevelOn,
                                        CFSTR("Software Factory bots are working"),
                                        &hold) != kIOReturnSuccess)
            hold = 0;
        return;
    }
    IOPMAssertionRelease(hold);
    hold = 0;
}
}
