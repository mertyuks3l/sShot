/*
 * Keyboard and mouse handling.
 */

#include "app.h"

static void handle_key(App *app, const SDL_KeyboardEvent *key)
{
    const bool ctrl = (key->mod & SDL_KMOD_CTRL) != 0;

    switch (key->key) {
    case SDLK_ESCAPE:
    case SDLK_Q:
        app->running = false;
        break;
    case SDLK_Z:
        if (ctrl)
            app_undo(app);
        break;
    case SDLK_C:
        if (ctrl)
            app_copy(app);
        break;
    case SDLK_S:
        if (ctrl)
            app_save(app);
        break;
    default:
        break;
    }
}

static void click_button(App *app, ButtonType type)
{
    switch (type) {
    case BUTTON_SAVE:       app_save(app);       break;
    case BUTTON_COPY:       app_copy(app);       break;
    case BUTTON_FULLSCREEN: app_select_all(app); break;
    default:                                     break;
    }
}

static void handle_left_down(App *app, float x, float y)
{
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (button_contains(&app->buttons[i], x, y)) {
            app->selection.drawing = false;
            app->selection.dragging = false;
            click_button(app, app->buttons[i].type);
            return;
        }
    }
    selection_begin(&app->selection, x, y);
}

void app_handle_event(App *app, const SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_QUIT:
        app->running = false;
        break;

    case SDL_EVENT_KEY_DOWN:
        handle_key(app, &event->key);
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event->button.button == SDL_BUTTON_LEFT)
            handle_left_down(app, event->button.x, event->button.y);
        break;

    case SDL_EVENT_MOUSE_MOTION:
        selection_update(&app->selection, event->motion.x, event->motion.y);
        break;

    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event->button.button == SDL_BUTTON_LEFT)
            selection_end(&app->selection);
        else if (event->button.button == SDL_BUTTON_RIGHT)
            app_crop(app);
        break;

    case SDL_EVENT_WINDOW_RESIZED:
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        app_on_resize(app, event->window.data1, event->window.data2);
        break;

    case SDL_EVENT_MOUSE_WHEEL:
        image_zoom(&app->image, event->wheel.y, app->width, app->height);
        break;

    default:
        break;
    }
}
