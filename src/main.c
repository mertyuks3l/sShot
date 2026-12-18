#include "app.h"
#include "notify.h"

int main(void)
{
    App app = { 0 };

    /* First, so that errors during start-up can be shown */
    notification_init();

    int status = app_init(&app);
    if (status == APP_SUCCESS)
        status = app_run(&app);

    app_quit(&app);
    app_finish_clipboard(&app);
    notification_quit();
    return status;
}
