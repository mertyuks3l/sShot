/*
 * Desktop notifications (libnotify).
 */

#ifndef SSHOT_NOTIFY_H
#define SSHOT_NOTIFY_H

void notification_init(void);
void notification_quit(void);
void notification_send(const char *title, const char *message);

#endif /* SSHOT_NOTIFY_H */
