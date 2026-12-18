#include <stdio.h>

#include "app.h"
#include "notify.h"
#include "options.h"
#include "output.h"

/* --save / --clipboard: capture the whole screen without opening the editor. */
static int run_without_editor(const Options *opts)
{
    const SessionType session = capture_detect_session();
    const char *program;

    if (opts->clipboard && !output_clipboard_available(session, &program)) {
        fprintf(stderr, "Can't copy: %s is not installed.\n", program);
        return APP_FAILURE;
    }

    SDL_Surface *shot = capture_screen(session);
    if (!shot) {
        notification_send("sShot Error", "Failed to take screenshot. Please try again.");
        return APP_ERROR_INIT;
    }

    int status = APP_SUCCESS;

    if (opts->save) {
        char *path = opts->output ? output_with_extension(opts->output, false)
                                  : output_default_path();
        if (path && output_save(shot, path)) {
            printf("%s\n", path);
            notification_send("sShot", "Screenshot saved successfully!");
        } else {
            notification_send("sShot Error", "Failed to save screenshot.");
            status = APP_FAILURE;
        }
        SDL_free(path);
    }

    if (opts->clipboard) {
        void *png = NULL;
        size_t size = 0;
        if (output_encode_png(shot, &png, &size) &&
            output_copy_png_to_clipboard(png, size, session)) {
            notification_send("sShot", "Screenshot copied to clipboard successfully!");
        } else {
            notification_send("sShot Error", "Failed to copy screenshot to clipboard.");
            status = APP_FAILURE;
        }
        SDL_free(png);
    }

    SDL_DestroySurface(shot);
    return status;
}

int main(int argc, char **argv)
{
    Options opts;
    switch (options_parse(argc, argv, &opts)) {
    case OPTIONS_EXIT_OK:    return APP_SUCCESS;
    case OPTIONS_EXIT_ERROR: return APP_FAILURE;
    case OPTIONS_RUN:        break;
    }

    /* First, so that errors during start-up can be shown */
    notification_init();

    /* No countdown notification: it would end up in the screenshot */
    if (opts.delay_seconds > 0)
        SDL_Delay((Uint32)opts.delay_seconds * 1000);

    int status;
    if (opts.save || opts.clipboard) {
        status = run_without_editor(&opts);
    } else {
        App app = { 0 };
        status = app_init(&app, &opts);
        if (status == APP_SUCCESS)
            status = app_run(&app);
        app_quit(&app);
        app_finish_clipboard(&app);
    }

    notification_quit();
    return status;
}
