/*
 * Color definitions for the program
 */

#ifndef COLORS_H
#define COLORS_H

#include <SDL3/SDL.h>

static const SDL_Color COLOR_SELECTION    = {0, 200, 255, 120};
static const SDL_Color COLOR_BUTTON_HOVER = {0, 200, 255, 120};
static const SDL_Color COLOR_BACKGROUND   = {30, 30, 30, 255};
static const SDL_Color COLOR_ANNOTATION   = {230, 40, 40, 255};
static const SDL_Color COLOR_HINT_BG      = {0, 0, 0, 180};
static const SDL_Color COLOR_HINT_TEXT    = {255, 255, 255, 255};

/* Set the renderer draw color from an SDL_Color */
static inline void set_draw_color(SDL_Renderer *renderer, SDL_Color c)
{
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
}

#endif /* COLORS_H */
