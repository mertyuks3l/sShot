/*
 * Icon buttons drawn over the screenshot.
 */

#ifndef BUTTONS_H
#define BUTTONS_H

#include <SDL3/SDL.h>

typedef enum {
    BUTTON_SAVE,
    BUTTON_COPY,
    BUTTON_FULLSCREEN,
    BUTTON_COUNT
} ButtonType;

typedef struct {
    ButtonType type;
    SDL_FRect rect;
    SDL_Texture *texture;
    bool hovered;
} Button;

SDL_Texture *load_svg(SDL_Renderer *renderer, const char *file, int width, int height);

void button_init(Button *button, SDL_Renderer *renderer, ButtonType type,
                 const char *svg_path, float size);
void button_destroy(Button *button);
void button_render(SDL_Renderer *renderer, const Button *button, SDL_Color hover_color);
bool button_contains(const Button *button, float x, float y);

#endif /* BUTTONS_H */
