/*
 * Getting the screenshot out: saving to a file and copying to the clipboard.
 */

#ifndef OUTPUT_H
#define OUTPUT_H

#include <SDL3/SDL.h>

#include "capture/capture.h"

bool output_save(SDL_Surface *surface, const char *path);

/* Ask the user where to save. Returns a path to free with SDL_free, or NULL. */
char *output_ask_save_path(SDL_Window *parent);

bool output_copy_to_clipboard(SDL_Surface *surface, SessionType session);

#endif /* OUTPUT_H */
