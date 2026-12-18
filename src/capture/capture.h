/*
 * Screen capture backends.
 *
 * Each backend returns a new SDL_Surface holding the whole screen, or NULL
 * on failure. The caller owns the surface.
 */

#ifndef CAPTURE_H
#define CAPTURE_H

#include <SDL3/SDL.h>

typedef enum {
    SESSION_X11,
    SESSION_WAYLAND,
} SessionType;

SessionType capture_detect_session(void);
SDL_Surface *capture_screen(SessionType session);

SDL_Surface *capture_x11(void);
SDL_Surface *capture_wayland(void);

#endif /* CAPTURE_H */
