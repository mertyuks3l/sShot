/*
 * Drawing one frame: the screenshot, the selection and the buttons.
 */

#include "app.h"
#include "colors.h"

#define BUTTON_GAP 5

/* Save and copy sit under the selection, or in the bottom right corner. */
static void place_action_buttons(App *app)
{
    const SDL_FRect sel = app->selection.rect;
    SDL_FRect *save = &app->buttons[BUTTON_SAVE].rect;
    SDL_FRect *copy = &app->buttons[BUTTON_COPY].rect;

    const bool covers_window = sel.w >= app->width || sel.h >= app->height;

    if (!selection_is_empty(&app->selection) && !covers_window) {
        copy->x = sel.x + sel.w / 2 - copy->w;
        copy->y = sel.y + sel.h + BUTTON_GAP;
        save->x = copy->x - save->w - BUTTON_GAP;
        save->y = copy->y;

        /* Keep them on screen when the selection touches an edge */
        const float max_y = app->height - copy->h - BUTTON_GAP;
        if (copy->y > max_y)
            copy->y = save->y = SDL_max(sel.y + sel.h - copy->h - BUTTON_GAP, 0.0f);
        if (save->x < 0) {
            save->x = 0;
            copy->x = save->w + BUTTON_GAP;
        }
        if (copy->x + copy->w > app->width) {
            copy->x = app->width - copy->w;
            save->x = copy->x - save->w - BUTTON_GAP;
        }
    } else {
        copy->x = app->width - copy->w;
        copy->y = app->height - copy->h - BUTTON_GAP;
        save->x = copy->x - save->w - BUTTON_GAP;
        save->y = copy->y;
    }
}

static void update_hover(App *app)
{
    float mx, my;
    SDL_GetMouseState(&mx, &my);
    for (int i = 0; i < BUTTON_COUNT; i++)
        app->buttons[i].hovered = button_contains(&app->buttons[i], mx, my);
}

void app_render(App *app)
{
    SDL_Renderer *r = app->renderer;

    update_hover(app);

    set_draw_color(r, COLOR_BACKGROUND);
    SDL_RenderClear(r);

    if (app->image.texture)
        SDL_RenderTexture(r, app->image.texture, NULL, &app->image.rect);

    const Selection *sel = &app->selection;
    if (sel->drawing || sel->dragging || !selection_is_empty(sel)) {
        set_draw_color(r, COLOR_SELECTION);
        SDL_RenderRect(r, &sel->rect);
    }

    place_action_buttons(app);
    for (int i = 0; i < BUTTON_COUNT; i++)
        button_render(r, &app->buttons[i], COLOR_BUTTON_HOVER);

    SDL_RenderPresent(r);
}
