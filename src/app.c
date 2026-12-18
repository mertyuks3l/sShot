#include "app.h"

#include <stdio.h>

#include "assets.h"
#include "config.h"
#include "notify.h"
#include "output.h"
#include "undo.h"

#define BUTTON_SIZE 20
#define FULLSCREEN_BUTTON_MARGIN 20

static bool create_window(App *app)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "Error initializing SDL: %s\n", SDL_GetError());
        return false;
    }

    if (!SDL_CreateWindowAndRenderer(APP_NAME, 1920, 1080, SDL_WINDOW_FULLSCREEN,
                                     &app->window, &app->renderer)) {
        fprintf(stderr, "Error creating window or renderer: %s\n", SDL_GetError());
        return false;
    }

    if (!SDL_SetRenderVSync(app->renderer, 1)) {
        fprintf(stderr, "Error enabling VSync: %s\n", SDL_GetError());
        return false;
    }
    return true;
}

static void create_buttons(App *app)
{
    static const char *icons[BUTTON_COUNT] = {
        [BUTTON_SAVE] = "save_icon.svg",
        [BUTTON_COPY] = "copy_icon.svg",
        [BUTTON_FULLSCREEN] = "fullscreen_icon.svg",
    };

    char path[1100];
    for (int i = 0; i < BUTTON_COUNT; i++)
        button_init(&app->buttons[i], app->renderer, (ButtonType)i,
                    asset_path(path, sizeof(path), icons[i]), BUTTON_SIZE);
}

/* The fullscreen button sits in the top right corner. */
static void place_fullscreen_button(App *app)
{
    Button *b = &app->buttons[BUTTON_FULLSCREEN];
    b->rect.x = app->width - BUTTON_SIZE - FULLSCREEN_BUTTON_MARGIN;
    b->rect.y = FULLSCREEN_BUTTON_MARGIN;
}

int app_init(App *app, const Options *opts)
{
    app->session = capture_detect_session();
    app->output_path = opts->output;

    SDL_Surface *shot = capture_screen(app->session);
    if (shot == NULL) {
        notification_send("sShot Error", "Failed to take screenshot. Please try again.");
        return APP_ERROR_INIT;
    }

    if (!create_window(app)) {
        SDL_DestroySurface(shot);
        notification_send("sShot Error", "Failed to initialize window.");
        return APP_ERROR_INIT;
    }

    SDL_PumpEvents();
    SDL_SyncWindow(app->window); /* wait for the Wayland compositor to configure the window */
    SDL_GetWindowSizeInPixels(app->window, &app->width, &app->height);

    if (!image_set_surface(&app->image, app->renderer, shot)) {
        SDL_DestroySurface(shot);
        notification_send("sShot Error", "Failed to take screenshot. Please try again.");
        return APP_ERROR_INIT;
    }
    /* With display scaling the capture can be larger than the window */
    image_fit(&app->image, app->width, app->height);

    create_buttons(app);
    place_fullscreen_button(app);

    app->running = true;
    return APP_SUCCESS;
}

int app_run(App *app)
{
    SDL_Event event;

    while (app->running) {
        while (SDL_PollEvent(&event))
            app_handle_event(app, &event);
        app_render(app);
    }
    return APP_SUCCESS;
}

/* Safe to call after a failed app_init. */
void app_quit(App *app)
{
    for (int i = 0; i < BUTTON_COUNT; i++)
        button_destroy(&app->buttons[i]);

    image_destroy(&app->image);
    undo_clear();

    if (app->renderer)
        SDL_DestroyRenderer(app->renderer);
    if (app->window)
        SDL_DestroyWindow(app->window);
    app->renderer = NULL;
    app->window = NULL;
    SDL_Quit();
}

void app_on_resize(App *app, int width, int height)
{
    app->width = width;
    app->height = height;
    place_fullscreen_button(app);
    image_center(&app->image, width, height);
}

void app_select_all(App *app)
{
    app->selection.rect = app->image.rect;
}

void app_undo(App *app)
{
    Image *img = &app->image;
    const SDL_FRect rect = img->rect;
    const int w = img->surface->w, h = img->surface->h;

    if (!undo_pop(img, app->renderer))
        return;

    /* Undoing a drawing keeps the current zoom; undoing a crop restores it */
    if (img->surface->w == w && img->surface->h == h)
        img->rect = rect;
    else
        app->selection.rect = img->rect;
}

void app_set_tool(App *app, Tool tool)
{
    annotate_cancel(&app->annotation);
    app->annotation.tool = tool;
}

/* Zoom the image and keep the selection on the same part of it. */
void app_zoom(App *app, float direction)
{
    const SDL_FRect old = app->image.rect;
    image_zoom(&app->image, direction, app->width, app->height);

    SDL_FRect *sel = &app->selection.rect;
    if (selection_is_empty(&app->selection) || old.w <= 0 || old.h <= 0)
        return;

    const SDL_FRect now = app->image.rect;
    const float fx = now.w / old.w, fy = now.h / old.h;
    sel->x = now.x + (sel->x - old.x) * fx;
    sel->y = now.y + (sel->y - old.y) * fy;
    sel->w *= fx;
    sel->h *= fy;
}

/* Cut the image down to the part of it inside the selection rectangle. */
void app_crop(App *app)
{
    Image *img = &app->image;

    if (selection_is_empty(&app->selection))
        return;

    SDL_Rect crop;
    if (!image_rect_to_surface(img, &app->selection.rect, &crop))
        return; /* the selection is outside the image */
    if (crop.w == img->surface->w && crop.h == img->surface->h)
        return; /* nothing to cut */

    float scale_x, scale_y;
    image_scale(img, &scale_x, &scale_y);

    SDL_Surface *cropped = surface_copy_region(img->surface, &crop);
    if (!cropped)
        return;

    undo_push(img);
    if (!image_set_surface(img, app->renderer, cropped)) {
        SDL_DestroySurface(cropped);
        return;
    }

    /* Keep the same zoom level */
    img->rect.w = (float)cropped->w / scale_x;
    img->rect.h = (float)cropped->h / scale_y;
    image_center(img, app->width, app->height);

    app->selection.rect = img->rect;
}

void app_save(App *app)
{
    char *path = app->output_path ? output_with_extension(app->output_path, false)
                                  : output_ask_save_path(app->window);
    if (path == NULL) {
        fprintf(stderr, "Save cancelled by user.\n");
        return;
    }

    app_crop(app);

    if (!output_save(app->image.surface, path)) {
        notification_send("sShot Error", "Failed to save screenshot.");
        SDL_free(path);
        return;
    }

    printf("Image saved successfully to %s\n", path);
    notification_send("sShot", "Screenshot saved successfully!");
    SDL_free(path);
    app->running = false;
}

/* Copy the selection and close. The clipboard tool runs after the window
 * has closed, see output_copy_png_to_clipboard(). */
void app_copy(App *app)
{
    const char *program;
    if (!output_clipboard_available(app->session, &program)) {
        char msg[160];
        SDL_snprintf(msg, sizeof(msg), "Can't copy: %s is not installed (package %s).",
                     program, app->session == SESSION_WAYLAND ? "wl-clipboard" : "xclip");
        fprintf(stderr, "%s\n", msg);
        notification_send("sShot Error", msg);
        return;
    }

    app_crop(app);

    if (!output_encode_png(app->image.surface, &app->clipboard_png, &app->clipboard_png_size)) {
        notification_send("sShot Error", "Failed to copy screenshot to clipboard.");
        return;
    }
    app->running = false;
}

void app_finish_clipboard(App *app)
{
    if (!app->clipboard_png)
        return;

    if (output_copy_png_to_clipboard(app->clipboard_png, app->clipboard_png_size, app->session)) {
        printf("Image copied to clipboard successfully\n");
        notification_send("sShot", "Screenshot copied to clipboard successfully!");
    } else {
        notification_send("sShot Error", "Failed to copy screenshot to clipboard.");
    }

    SDL_free(app->clipboard_png);
    app->clipboard_png = NULL;
}
