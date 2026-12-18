/*
 * Getting the screenshot out: saving to a file and copying to the clipboard.
 */

#ifndef OUTPUT_H
#define OUTPUT_H

#include <SDL3/SDL.h>

#include "capture/capture.h"

/* Save as JPEG if the path ends in .jpg/.jpeg, otherwise as PNG. */
bool output_save(SDL_Surface *surface, const char *path);

/* screenshot_YYYY-MM-DD_HH-MM-SS.png */
void output_default_filename(char *buf, size_t size);

/* The default file name in the Pictures folder. Free with SDL_free. */
char *output_default_path(void);

/* path plus .png (or .jpg) if it has neither. Free with SDL_free. */
char *output_with_extension(const char *path, bool prefer_jpeg);

/* Ask the user where to save. Returns a path to free with SDL_free, or NULL. */
char *output_ask_save_path(SDL_Window *parent);

/* Whether the clipboard tool for the session is installed; sets its name. */
bool output_clipboard_available(SessionType session, const char **program);

/* Encode to PNG in memory. Free *data with SDL_free. */
bool output_encode_png(SDL_Surface *surface, void **data, size_t *size);

bool output_copy_png_to_clipboard(const void *png, size_t size, SessionType session);

#endif /* OUTPUT_H */
