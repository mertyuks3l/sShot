#include "notify.h"

#include <libnotify/notify.h>

#include "config.h"

void notification_init(void)
{
    notify_init(APP_NAME);
}

void notification_quit(void)
{
    notify_uninit();
}

void notification_send(const char *title, const char *message)
{
    NotifyNotification *n = notify_notification_new(title, message, ASSET_DIR "icon.png");
    notify_notification_show(n, NULL);
    g_object_unref(G_OBJECT(n));
}
