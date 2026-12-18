/*
 * The selection rectangle drawn with the left mouse button.
 */

#ifndef SELECTION_H
#define SELECTION_H

#include <SDL3/SDL.h>

typedef struct {
    SDL_FRect rect;
    bool drawing;   /* a new rectangle is being drawn */
    bool dragging;  /* the existing rectangle is being moved */
    float start_x, start_y;
    float drag_dx, drag_dy;
} Selection;

bool selection_is_empty(const Selection *sel);

/* Left button pressed: move the selection if clicked inside it, else start a new one. */
void selection_begin(Selection *sel, float x, float y);
void selection_update(Selection *sel, float x, float y);
/* Left button released: stop and normalize a rectangle drawn up or left. */
void selection_end(Selection *sel);

#endif /* SELECTION_H */
