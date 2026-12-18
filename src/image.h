/*
 * The screenshot being edited: its pixels (surface), the GPU copy used for
 * drawing (texture) and where it is drawn in the window (rect).
 */

#ifndef IMAGE_H
#define IMAGE_H

#include <SDL3/SDL.h>

typedef struct {
    SDL_Surface *surface;
    SDL_Texture *texture;
    SDL_FRect rect;
} Image;

/* Take ownership of surface, replacing the old one, and rebuild the texture. */
bool image_set_surface(Image *image, SDL_Renderer *renderer, SDL_Surface *surface);
void image_destroy(Image *image);

/* Center the image in a window of the given size. */
void image_center(Image *image, int win_w, int win_h);

/* Zoom in (direction > 0) or out (direction < 0), keeping the image centered. */
void image_zoom(Image *image, float direction, int win_w, int win_h);

/* Surface pixels per window pixel, horizontally and vertically. */
void image_scale(const Image *image, float *scale_x, float *scale_y);

#endif /* IMAGE_H */
