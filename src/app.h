/*
 * Application state and the actions the UI can trigger.
 */

#ifndef APP_H
#define APP_H

#include <SDL3/SDL.h>

#include "annotate.h"
#include "buttons.h"
#include "capture/capture.h"
#include "image.h"
#include "options.h"
#include "selection.h"

/* Exit status of the program */
enum {
    APP_SUCCESS = 0,
    APP_FAILURE = 1,
    APP_ERROR_INIT = 2,
    APP_ERROR_ASSET_LOAD = 3,
    APP_ERROR_RENDER = 4,
};

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    int width, height;
    bool running;

    SessionType session;
    const char *output_path; /* -o: save here without asking */
    Image image;
    Selection selection;
    Annotation annotation;
    Button buttons[BUTTON_COUNT];

    /* PNG to put on the clipboard once the window has closed */
    void *clipboard_png;
    size_t clipboard_png_size;
} App;

/* Takes the screenshot and opens the editor window. */
int app_init(App *app, const Options *opts);
int app_run(App *app);
void app_quit(App *app);
/* After app_quit: finish a pending clipboard copy. */
void app_finish_clipboard(App *app);

/* Actions */
void app_crop(App *app);
void app_zoom(App *app, float direction);
void app_undo(App *app);
void app_select_all(App *app);
void app_save(App *app);
void app_copy(App *app);
void app_on_resize(App *app, int width, int height);
void app_set_tool(App *app, Tool tool);

/* input.c */
void app_handle_event(App *app, const SDL_Event *event);

/* render.c */
void app_render(App *app);

#endif /* APP_H */
