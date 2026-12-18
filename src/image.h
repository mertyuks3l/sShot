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

/* Shrink the image to fit the window if it is larger, then center it. */
void image_fit(Image *image, int win_w, int win_h);

/* Surface pixels per window pixel, horizontally and vertically. */
void image_scale(const Image *image, float *scale_x, float *scale_y);

/* Map a window-space rectangle onto surface pixels, clipped to the image.
 * Returns false if nothing of the image is inside the rectangle. */
bool image_rect_to_surface(const Image *image, const SDL_FRect *window_rect, SDL_Rect *out);

/* Map a window-space point onto surface pixel coordinates (not clipped). */
SDL_FPoint image_point_to_surface(const Image *image, float x, float y);

/* Exact copy of part of a surface (alpha is copied, not blended). */
SDL_Surface *surface_copy_region(SDL_Surface *src, const SDL_Rect *region);

#endif /* IMAGE_H */
