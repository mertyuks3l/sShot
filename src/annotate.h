/*
 * Annotation tools: rectangles, arrows and pixelated (blurred) areas drawn
 * onto the screenshot with the mouse.
 */

#ifndef ANNOTATE_H
#define ANNOTATE_H

#include <SDL3/SDL.h>

#include "image.h"

typedef enum {
    TOOL_SELECT,   /* the default: draw and move the selection */
    TOOL_RECT,
    TOOL_ARROW,
    TOOL_PIXELATE,
} Tool;

typedef struct {
    Tool tool;
    bool active;          /* the mouse button is down, a shape is being drawn */
    SDL_FPoint start, end; /* window coordinates */
} Annotation;

/* Line thickness and pixelate block size, in window pixels */
#define ANNOTATE_THICKNESS 3.0f
#define ANNOTATE_ARROW_HEAD 16.0f
#define ANNOTATE_PIXEL_BLOCK 10.0f

const char *tool_name(Tool tool);

void annotate_begin(Annotation *a, float x, float y);
void annotate_update(Annotation *a, float x, float y);
void annotate_cancel(Annotation *a);

/* Mouse released: draw the shape onto the image (with an undo step).
 * Returns true if the image changed. */
bool annotate_finish(Annotation *a, Image *image, SDL_Renderer *renderer);

/* Draw the shape being dragged, in window coordinates. */
void annotate_preview(const Annotation *a, SDL_Renderer *renderer);

/* Draw a shape straight onto a surface. from and to are in surface pixels,
 * scale is surface pixels per window pixel (sets line width and block size).
 * Returns false if the shape is too small or drawing failed. */
bool annotate_apply(Tool tool, SDL_Surface *surface, SDL_FPoint from, SDL_FPoint to, float scale);

#endif /* ANNOTATE_H */
