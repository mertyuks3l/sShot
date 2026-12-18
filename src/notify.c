#include "notify.h"

#include <libnotify/notify.h>

#include "assets.h"
#include "config.h"

void notification_init(void)
{
    assets_init();
    notify_init(APP_NAME);
}

void notification_quit(void)
{
    notify_uninit();
}

void notification_send(const char *title, const char *message)
{
    char icon[1100];
    NotifyNotification *n = notify_notification_new(title, message,
                                                    asset_path(icon, sizeof(icon), "icon.png"));
    notify_notification_show(n, NULL);
    g_object_unref(G_OBJECT(n));
}
