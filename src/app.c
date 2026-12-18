#include "app.h"

#include <stdio.h>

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
        [BUTTON_SAVE] = ASSET_DIR "save_icon.svg",
        [BUTTON_COPY] = ASSET_DIR "copy_icon.svg",
        [BUTTON_FULLSCREEN] = ASSET_DIR "fullscreen_icon.svg",
    };

    for (int i = 0; i < BUTTON_COUNT; i++)
        button_init(&app->buttons[i], app->renderer, (ButtonType)i, icons[i], BUTTON_SIZE);
}

/* The fullscreen button sits in the top right corner. */
static void place_fullscreen_button(App *app)
{
    Button *b = &app->buttons[BUTTON_FULLSCREEN];
    b->rect.x = app->width - BUTTON_SIZE - FULLSCREEN_BUTTON_MARGIN;
    b->rect.y = FULLSCREEN_BUTTON_MARGIN;
}

int app_init(App *app)
{
    app->session = capture_detect_session();

    SDL_Surface *shot = capture_screen(app->session);
    if (shot == NULL) {
        notification_send("sShot Error", "Failed to take screenshot. Please try again.");
        return APP_ERROR_INIT;
    }

    if (!create_window(app)) {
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
    app->image.rect.w = (float)shot->w;
    app->image.rect.h = (float)shot->h;

    create_buttons(app);
    place_fullscreen_button(app);

    notification_init();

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

void app_quit(App *app)
{
    notification_quit();

    for (int i = 0; i < BUTTON_COUNT; i++)
        button_destroy(&app->buttons[i]);

    image_destroy(&app->image);
    undo_clear();

    SDL_DestroyRenderer(app->renderer);
    SDL_DestroyWindow(app->window);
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
    undo_pop(&app->image, app->renderer);
    app->selection.rect = app->image.rect;
}

/* Cut the image down to the selection rectangle. */
void app_crop(App *app)
{
    Image *img = &app->image;
    const SDL_FRect sel = app->selection.rect;

    if (SDL_memcmp(&sel, &img->rect, sizeof(sel)) == 0)
        return;
    if (sel.w <= 0 || sel.h <= 0)
        return;

    float scale_x, scale_y;
    image_scale(img, &scale_x, &scale_y);

    /* The selection is in window coordinates; map it into surface pixels */
    SDL_Rect crop = {
        .x = (int)((sel.x - img->rect.x) * scale_x),
        .y = (int)((sel.y - img->rect.y) * scale_y),
        .w = (int)(sel.w * scale_x),
        .h = (int)(sel.h * scale_y),
    };

    if (crop.x < 0) crop.x = 0;
    if (crop.y < 0) crop.y = 0;
    if (crop.x + crop.w > img->surface->w) crop.w = img->surface->w - crop.x;
    if (crop.y + crop.h > img->surface->h) crop.h = img->surface->h - crop.y;

    SDL_Surface *cropped = SDL_CreateSurface(crop.w, crop.h, img->surface->format);
    SDL_BlitSurface(img->surface, &crop, cropped, NULL);

    undo_push(img);
    image_set_surface(img, app->renderer, cropped);

    img->rect.w = (float)cropped->w / scale_x;
    img->rect.h = (float)cropped->h / scale_y;
    image_center(img, app->width, app->height);

    app->selection.rect = img->rect;
}

void app_save(App *app)
{
    const char *path = output_ask_save_path();
    if (path == NULL) {
        fprintf(stderr, "Save cancelled by user.\n");
        return;
    }

    app_crop(app);

    if (!output_save(app->image.surface, path)) {
        notification_send("sShot Error", "Failed to save screenshot.");
        return;
    }

    printf("Image saved successfully to %s\n", path);
    notification_send("sShot", "Screenshot saved successfully!");
    app->running = false;
}

void app_copy(App *app)
{
    app_crop(app);

    if (!output_copy_to_clipboard(app->image.surface, app->session)) {
        notification_send("sShot Error", "Failed to copy screenshot to clipboard.");
        return;
    }

    printf("Image copied to clipboard successfully\n");
    notification_send("sShot", "Screenshot copied to clipboard successfully!");
    app->running = false;
}
