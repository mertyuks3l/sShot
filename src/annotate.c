#include "annotate.h"

#include <stdio.h>

#include "colors.h"
#include "undo.h"

/* A rectangle or arrow needs at least this many window pixels to be kept */
#define MIN_SHAPE_SIZE 3.0f
#define ARROW_HEAD_ANGLE 0.45f /* radians either side of the shaft */

const char *tool_name(Tool tool)
{
    switch (tool) {
    case TOOL_RECT:     return "Rectangle";
    case TOOL_ARROW:    return "Arrow";
    case TOOL_PIXELATE: return "Pixelate";
    default:            return "Select";
    }
}

void annotate_begin(Annotation *a, float x, float y)
{
    a->active = true;
    a->start = a->end = (SDL_FPoint){ x, y };
}

void annotate_update(Annotation *a, float x, float y)
{
    if (a->active)
        a->end = (SDL_FPoint){ x, y };
}

void annotate_cancel(Annotation *a)
{
    a->active = false;
}

/* ---- Drawing on either a surface or the renderer ------------------------ */

typedef struct {
    SDL_Surface *surface;   /* draw here if set ... */
    Uint32 pixel;
    SDL_Renderer *renderer; /* ... else here, with the current draw color */
} Canvas;

static void fill_rect(const Canvas *c, float x, float y, float w, float h)
{
    if (c->surface) {
        SDL_Rect r = { (int)SDL_floorf(x), (int)SDL_floorf(y),
                       (int)SDL_ceilf(w), (int)SDL_ceilf(h) };
        SDL_FillSurfaceRect(c->surface, &r, c->pixel); /* clips to the surface */
    } else {
        SDL_FRect r = { x, y, w, h };
        SDL_RenderFillRect(c->renderer, &r);
    }
}

/* A thick line: squares of side t stamped along it. */
static void draw_line(const Canvas *c, SDL_FPoint a, SDL_FPoint b, float t)
{
    const float dx = b.x - a.x, dy = b.y - a.y;
    const float len = SDL_sqrtf(dx * dx + dy * dy);
    const float step = SDL_max(1.0f, t / 3.0f);
    const int n = (int)SDL_ceilf(len / step);

    for (int i = 0; i <= n; i++) {
        const float f = n ? (float)i / (float)n : 0.0f;
        fill_rect(c, a.x + dx * f - t / 2, a.y + dy * f - t / 2, t, t);
    }
}

/* Rectangle outline, drawn inside the corners from and to. */
static void draw_rect_outline(const Canvas *c, SDL_FPoint from, SDL_FPoint to, float t)
{
    const float x = SDL_min(from.x, to.x), y = SDL_min(from.y, to.y);
    const float w = SDL_fabsf(to.x - from.x), h = SDL_fabsf(to.y - from.y);
    t = SDL_min(t, SDL_min(w, h) / 2);

    fill_rect(c, x, y, w, t);             /* top */
    fill_rect(c, x, y + h - t, w, t);     /* bottom */
    fill_rect(c, x, y, t, h);             /* left */
    fill_rect(c, x + w - t, y, t, h);     /* right */
}

static void draw_arrow(const Canvas *c, SDL_FPoint from, SDL_FPoint to, float t, float head)
{
    const float dx = to.x - from.x, dy = to.y - from.y;
    const float len = SDL_sqrtf(dx * dx + dy * dy);
    const float angle = SDL_atan2f(dy, dx);
    head = SDL_min(head, len * 0.6f);

    draw_line(c, from, to, t);
    for (int side = -1; side <= 1; side += 2) {
        const float a = angle + SDL_PI_F + side * ARROW_HEAD_ANGLE;
        SDL_FPoint tip = { to.x + SDL_cosf(a) * head, to.y + SDL_sinf(a) * head };
        draw_line(c, to, tip, t);
    }
}

/* Replace the area with large blocks of its own averaged colors. */
static bool pixelate(SDL_Surface *surface, SDL_FPoint from, SDL_FPoint to, float block)
{
    SDL_Rect area = {
        (int)SDL_roundf(SDL_min(from.x, to.x)), (int)SDL_roundf(SDL_min(from.y, to.y)),
        (int)SDL_roundf(SDL_fabsf(to.x - from.x)), (int)SDL_roundf(SDL_fabsf(to.y - from.y)),
    };
    const SDL_Rect bounds = { 0, 0, surface->w, surface->h };
    if (!SDL_GetRectIntersection(&area, &bounds, &area))
        return false;

    const int b = SDL_max(2, (int)SDL_roundf(block));
    const int small_w = SDL_max(1, (area.w + b - 1) / b);
    const int small_h = SDL_max(1, (area.h + b - 1) / b);

    SDL_Surface *part = surface_copy_region(surface, &area);
    if (!part)
        return false;
    SDL_Surface *small = SDL_ScaleSurface(part, small_w, small_h, SDL_SCALEMODE_LINEAR);
    SDL_DestroySurface(part);
    if (!small) {
        fprintf(stderr, "SDL_ScaleSurface failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetSurfaceBlendMode(small, SDL_BLENDMODE_NONE);
    const bool ok = SDL_BlitSurfaceScaled(small, NULL, surface, &area, SDL_SCALEMODE_NEAREST);
    if (!ok)
        fprintf(stderr, "SDL_BlitSurfaceScaled failed: %s\n", SDL_GetError());
    SDL_DestroySurface(small);
    return ok;
}

/* ---- Public ------------------------------------------------------------- */

bool annotate_apply(Tool tool, SDL_Surface *surface, SDL_FPoint from, SDL_FPoint to, float scale)
{
    const SDL_Color col = COLOR_ANNOTATION;
    const Canvas canvas = {
        .surface = surface,
        .pixel = SDL_MapSurfaceRGB(surface, col.r, col.g, col.b),
    };
    const float t = SDL_max(1.0f, SDL_roundf(ANNOTATE_THICKNESS * scale));

    switch (tool) {
    case TOOL_RECT:
        if (SDL_fabsf(to.x - from.x) < 1 || SDL_fabsf(to.y - from.y) < 1)
            return false;
        draw_rect_outline(&canvas, from, to, t);
        return true;
    case TOOL_ARROW:
        if (from.x == to.x && from.y == to.y)
            return false;
        draw_arrow(&canvas, from, to, t, ANNOTATE_ARROW_HEAD * scale);
        return true;
    case TOOL_PIXELATE:
        return pixelate(surface, from, to, ANNOTATE_PIXEL_BLOCK * scale);
    default:
        return false;
    }
}

static bool big_enough(const Annotation *a)
{
    const float w = SDL_fabsf(a->end.x - a->start.x);
    const float h = SDL_fabsf(a->end.y - a->start.y);
    if (a->tool == TOOL_ARROW)
        return w >= MIN_SHAPE_SIZE || h >= MIN_SHAPE_SIZE;
    return w >= MIN_SHAPE_SIZE && h >= MIN_SHAPE_SIZE;
}

bool annotate_finish(Annotation *a, Image *image, SDL_Renderer *renderer)
{
    if (!a->active)
        return false;
    a->active = false;
    if (!big_enough(a) || !image->surface)
        return false;

    float scale_x, scale_y;
    image_scale(image, &scale_x, &scale_y);
    const SDL_FPoint from = image_point_to_surface(image, a->start.x, a->start.y);
    const SDL_FPoint to = image_point_to_surface(image, a->end.x, a->end.y);

    SDL_Surface *edited = SDL_DuplicateSurface(image->surface);
    if (!edited) {
        fprintf(stderr, "SDL_DuplicateSurface failed: %s\n", SDL_GetError());
        return false;
    }
    if (!annotate_apply(a->tool, edited, from, to, scale_x)) {
        SDL_DestroySurface(edited);
        return false;
    }

    const SDL_FRect rect = image->rect;
    undo_push(image);
    if (!image_set_surface(image, renderer, edited)) {
        SDL_DestroySurface(edited);
        undo_drop(); /* the image is unchanged */
        return false;
    }
    image->rect = rect;
    return true;
}

void annotate_preview(const Annotation *a, SDL_Renderer *renderer)
{
    if (!a->active || a->tool == TOOL_SELECT)
        return;

    const Canvas canvas = { .renderer = renderer };

    if (a->tool == TOOL_PIXELATE) {
        /* A thin outline shows the area that will be pixelated */
        set_draw_color(renderer, COLOR_SELECTION);
        draw_rect_outline(&canvas, a->start, a->end, 1.0f);
        return;
    }

    set_draw_color(renderer, COLOR_ANNOTATION);
    if (a->tool == TOOL_RECT)
        draw_rect_outline(&canvas, a->start, a->end, ANNOTATE_THICKNESS);
    else
        draw_arrow(&canvas, a->start, a->end, ANNOTATE_THICKNESS, ANNOTATE_ARROW_HEAD);
}
