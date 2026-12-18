#include "buttons.h"

#include <stdio.h>

#include <SDL3_image/SDL_image.h>

/* Rasterize an SVG at the given size so the icon stays sharp. */
SDL_Texture *load_svg(SDL_Renderer *renderer, const char *file, int width, int height)
{
    SDL_IOStream *io = SDL_IOFromFile(file, "rb");
    if (!io) {
        fprintf(stderr, "Failed to open SVG file: %s\n", SDL_GetError());
        return NULL;
    }

    SDL_Surface *surface = IMG_LoadSizedSVG_IO(io, width, height);
    SDL_CloseIO(io);
    if (!surface) {
        fprintf(stderr, "Failed to load SVG %s: %s\n", file, SDL_GetError());
        return NULL;
    }

    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    if (!tex) {
        fprintf(stderr, "Failed to create texture from SVG surface: %s\n", SDL_GetError());
        return NULL;
    }

    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    return tex;
}

void button_init(Button *button, SDL_Renderer *renderer, ButtonType type,
                 const char *svg_path, float size)
{
    button->type = type;
    button->rect = (SDL_FRect){ 0, 0, size, size };
    button->texture = load_svg(renderer, svg_path, (int)size, (int)size);
    button->hovered = false;
}

void button_destroy(Button *button)
{
    if (button->texture) {
        SDL_DestroyTexture(button->texture);
        button->texture = NULL;
    }
}

void button_render(SDL_Renderer *renderer, const Button *button, SDL_Color hover_color)
{
    if (!button->texture)
        return;

    /* Hover effect: tint the white icon */
    if (button->hovered)
        SDL_SetTextureColorMod(button->texture, hover_color.r, hover_color.g, hover_color.b);
    else
        SDL_SetTextureColorMod(button->texture, 255, 255, 255);

    SDL_RenderTexture(renderer, button->texture, NULL, &button->rect);
}

bool button_contains(const Button *button, float x, float y)
{
    SDL_FPoint p = { x, y };
    return SDL_PointInRectFloat(&p, &button->rect);
}
