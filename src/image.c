#include "image.h"

#include <stdio.h>

#define ZOOM_SPEED_MIN 0.10f
#define ZOOM_SPEED_MAX 0.30f
#define ZOOM_SPEED_STEP 0.02f

/* Zoom accelerates while zooming in and slows down while zooming out. */
static float zoom_speed = 0.05f;

bool image_set_surface(Image *image, SDL_Renderer *renderer, SDL_Surface *surface)
{
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        fprintf(stderr, "Error creating texture from surface: %s\n", SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);

    if (image->texture)
        SDL_DestroyTexture(image->texture);
    if (image->surface && image->surface != surface)
        SDL_DestroySurface(image->surface);

    image->surface = surface;
    image->texture = texture;
    return true;
}

void image_destroy(Image *image)
{
    if (image->texture) {
        SDL_DestroyTexture(image->texture);
        image->texture = NULL;
    }
    if (image->surface) {
        SDL_DestroySurface(image->surface);
        image->surface = NULL;
    }
}

void image_center(Image *image, int win_w, int win_h)
{
    image->rect.x = (win_w - image->rect.w) / 2;
    image->rect.y = (win_h - image->rect.h) / 2;
}

void image_zoom(Image *image, float direction, int win_w, int win_h)
{
    if (direction > 0) {
        image->rect.w += image->rect.w * zoom_speed;
        image->rect.h += image->rect.h * zoom_speed;
        zoom_speed = SDL_min(zoom_speed + ZOOM_SPEED_STEP, ZOOM_SPEED_MAX);
    } else if (direction < 0) {
        if (image->rect.w > zoom_speed && image->rect.h > zoom_speed) {
            image->rect.w -= image->rect.w * zoom_speed;
            image->rect.h -= image->rect.h * zoom_speed;
            zoom_speed = SDL_max(zoom_speed - ZOOM_SPEED_STEP, ZOOM_SPEED_MIN);
        }
    }
    image_center(image, win_w, win_h);
}

void image_scale(const Image *image, float *scale_x, float *scale_y)
{
    *scale_x = (float)image->surface->w / image->rect.w;
    *scale_y = (float)image->surface->h / image->rect.h;
}
