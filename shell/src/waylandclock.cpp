#include "waylandclock.h"

#include <QElapsedTimer>
#include <QWaylandCompositor>
#include <QtWaylandCompositor/private/qwaylandcompositor_p.h>

#include <cstring>
#include <type_traits>

namespace {
struct Access : QWaylandCompositorPrivate
{
    static QElapsedTimer &timerOf(QWaylandCompositorPrivate *d) { return d->*(&Access::timer); }
};
}

void useMonotonicEventTimes(QObject *object)
{
    auto *compositor = qobject_cast<QWaylandCompositor *>(object);
    if (!compositor)
        return;
    // A timer started at zero of the steady clock: elapsed() is the monotonic time.
    static_assert(std::is_trivially_copyable_v<QElapsedTimer>);
    std::memset(static_cast<void *>(&Access::timerOf(QWaylandCompositorPrivate::get(compositor))), 0,
                sizeof(QElapsedTimer));
}
