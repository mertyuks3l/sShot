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

/* While a drawing tool is on, a line at the top says which and lists the keys. */
static void render_tool_hint(App *app)
{
    if (app->annotation.tool == TOOL_SELECT)
        return;

    char text[160];
    SDL_snprintf(text, sizeof(text),
                 "%s tool: drag to draw.  R rectangle  A arrow  P pixelate  V select  Ctrl+Z undo",
                 tool_name(app->annotation.tool));

    const float pad = 6;
    const float w = (float)SDL_strlen(text) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 2 * pad;
    const float h = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE + 2 * pad;
    const SDL_FRect box = { (app->width - w) / 2, 10, w, h };

    set_draw_color(app->renderer, COLOR_HINT_BG);
    SDL_RenderFillRect(app->renderer, &box);
    set_draw_color(app->renderer, COLOR_HINT_TEXT);
    SDL_RenderDebugText(app->renderer, box.x + pad, box.y + pad, text);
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

    annotate_preview(&app->annotation, r);

    place_action_buttons(app);
    for (int i = 0; i < BUTTON_COUNT; i++)
        button_render(r, &app->buttons[i], COLOR_BUTTON_HOVER);

    render_tool_hint(app);

    SDL_RenderPresent(r);
}
