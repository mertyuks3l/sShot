#include "image.h"

#include <stdio.h>

#define ZOOM_SPEED_MIN 0.10f
#define ZOOM_SPEED_MAX 0.30f
#define ZOOM_SPEED_STEP 0.02f
#define ZOOM_MIN_SIZE 16.0f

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
        /* Stop before the image gets too small to see or click */
        if (image->rect.w > ZOOM_MIN_SIZE && image->rect.h > ZOOM_MIN_SIZE) {
            image->rect.w -= image->rect.w * zoom_speed;
            image->rect.h -= image->rect.h * zoom_speed;
            zoom_speed = SDL_max(zoom_speed - ZOOM_SPEED_STEP, ZOOM_SPEED_MIN);
        }
    }
    image_center(image, win_w, win_h);
}

void image_fit(Image *image, int win_w, int win_h)
{
    const float w = (float)image->surface->w;
    const float h = (float)image->surface->h;
    const float fit = SDL_min(1.0f, SDL_min(win_w / w, win_h / h));

    image->rect.w = w * fit;
    image->rect.h = h * fit;
    image_center(image, win_w, win_h);
}

void image_scale(const Image *image, float *scale_x, float *scale_y)
{
    *scale_x = (float)image->surface->w / image->rect.w;
    *scale_y = (float)image->surface->h / image->rect.h;
}

bool image_rect_to_surface(const Image *image, const SDL_FRect *window_rect, SDL_Rect *out)
{
    SDL_FRect clipped;
    if (!SDL_GetRectIntersectionFloat(window_rect, &image->rect, &clipped))
        return false;

    float sx, sy;
    image_scale(image, &sx, &sy);

    const int x0 = SDL_clamp((int)SDL_roundf((clipped.x - image->rect.x) * sx), 0, image->surface->w);
    const int y0 = SDL_clamp((int)SDL_roundf((clipped.y - image->rect.y) * sy), 0, image->surface->h);
    const int x1 = SDL_clamp((int)SDL_roundf((clipped.x + clipped.w - image->rect.x) * sx), 0, image->surface->w);
    const int y1 = SDL_clamp((int)SDL_roundf((clipped.y + clipped.h - image->rect.y) * sy), 0, image->surface->h);

    *out = (SDL_Rect){ x0, y0, x1 - x0, y1 - y0 };
    return out->w > 0 && out->h > 0;
}

SDL_FPoint image_point_to_surface(const Image *image, float x, float y)
{
    float sx, sy;
    image_scale(image, &sx, &sy);
    return (SDL_FPoint){ (x - image->rect.x) * sx, (y - image->rect.y) * sy };
}

SDL_Surface *surface_copy_region(SDL_Surface *src, const SDL_Rect *region)
{
    SDL_Surface *dst = SDL_CreateSurface(region->w, region->h, src->format);
    if (!dst) {
        fprintf(stderr, "SDL_CreateSurface failed: %s\n", SDL_GetError());
        return NULL;
    }

    SDL_BlendMode old_mode;
    SDL_GetSurfaceBlendMode(src, &old_mode);
    SDL_SetSurfaceBlendMode(src, SDL_BLENDMODE_NONE);
    const bool ok = SDL_BlitSurface(src, region, dst, NULL);
    SDL_SetSurfaceBlendMode(src, old_mode);

    if (!ok) {
        fprintf(stderr, "SDL_BlitSurface failed: %s\n", SDL_GetError());
        SDL_DestroySurface(dst);
        return NULL;
    }
    return dst;
}
