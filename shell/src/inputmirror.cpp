#include "inputmirror.h"

#include <QHash>
#include <QVarLengthArray>
#include <QWaylandCompositor>

#include <cstring>
#include <wayland-server-core.h>
#include <wayland-server-protocol.h>

namespace {

bool sending = false;
// The surface that a keyboard was told it is on, so that none is told twice.
QHash<wl_resource *, void *> entered;

struct Search
{
    wl_resource *sent;
    const char *type;
    QVarLengthArray<wl_resource *, 4> others;
};

wl_iterator_result collect(wl_resource *resource, void *data)
{
    auto *search = static_cast<Search *>(data);
    if (resource != search->sent && std::strcmp(wl_resource_get_class(resource), search->type) == 0)
        search->others.append(resource);
    return WL_ITERATOR_CONTINUE;
}

void onMessage(void *, wl_protocol_logger_type direction, const wl_protocol_logger_message *message)
{
    if (sending || direction != WL_PROTOCOL_LOGGER_EVENT)
        return;
    const char *type = wl_resource_get_class(message->resource);
    const bool keyboard = std::strcmp(type, "wl_keyboard") == 0;
    if (!keyboard && std::strcmp(type, "wl_touch") != 0)
        return;

    const int opcode = message->message_opcode;
    if (keyboard) {
        if (opcode == WL_KEYBOARD_KEYMAP) {
            entered.remove(message->resource);     // a new one, perhaps where an old one was
            return;
        }
        if (opcode == WL_KEYBOARD_REPEAT_INFO)
            return;
        if (opcode == WL_KEYBOARD_ENTER)
            entered.insert(message->resource, message->arguments[1].o);
        else if (opcode == WL_KEYBOARD_LEAVE)
            entered.remove(message->resource);
    }

    Search search{message->resource, type, {}};
    wl_client_for_each_resource(wl_resource_get_client(message->resource), collect, &search);
    QVarLengthArray<wl_argument, 8> arguments;
    arguments.append(message->arguments, message->arguments_count);
    sending = true;
    for (wl_resource *other : std::as_const(search.others)) {
        if (keyboard && opcode == WL_KEYBOARD_ENTER) {
            if (entered.value(other) == arguments[1].o)
                continue;
            entered.insert(other, arguments[1].o);
        } else if (keyboard && opcode == WL_KEYBOARD_LEAVE) {
            if (!entered.remove(other))
                continue;
        }
        wl_resource_post_event_array(other, opcode, arguments.data());
    }
    sending = false;
}

} // namespace

void mirrorInputEvents(QObject *object)
{
    if (auto *compositor = qobject_cast<QWaylandCompositor *>(object))
        wl_display_add_protocol_logger(compositor->display(), onMessage, nullptr);
}
