#include "selection.h"

bool selection_is_empty(const Selection *sel)
{
    return sel->rect.w == 0 || sel->rect.h == 0;
}

void selection_begin(Selection *sel, float x, float y)
{
    SDL_FPoint p = { x, y };

    sel->start_x = x;
    sel->start_y = y;

    if (!selection_is_empty(sel) && SDL_PointInRectFloat(&p, &sel->rect)) {
        sel->drawing = false;
        sel->dragging = true;
        sel->drag_dx = sel->rect.x - x;
        sel->drag_dy = sel->rect.y - y;
        return;
    }

    sel->drawing = true;
    sel->dragging = false;
    sel->rect = (SDL_FRect){ x, y, 0, 0 };
}

void selection_update(Selection *sel, float x, float y)
{
    if (sel->drawing) {
        sel->rect.w = x - sel->start_x;
        sel->rect.h = y - sel->start_y;
    } else if (sel->dragging) {
        sel->rect.x = x + sel->drag_dx;
        sel->rect.y = y + sel->drag_dy;
    }
}

void selection_end(Selection *sel)
{
    sel->drawing = false;
    sel->dragging = false;

    if (sel->rect.w < 0) {
        sel->rect.x += sel->rect.w;
        sel->rect.w = -sel->rect.w;
    }
    if (sel->rect.h < 0) {
        sel->rect.y += sel->rect.h;
        sel->rect.h = -sel->rect.h;
    }
}
