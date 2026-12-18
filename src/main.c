#include "app.h"

int main(void)
{
    App app = { 0 };

    if (app_init(&app) != APP_SUCCESS)
        return 1;

    int status = app_run(&app);
    app_quit(&app);
    return status;
}
