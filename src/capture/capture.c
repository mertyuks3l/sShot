#include "capture.h"

#include <stdlib.h>

SessionType capture_detect_session(void)
{
    return getenv("WAYLAND_DISPLAY") != NULL ? SESSION_WAYLAND : SESSION_X11;
}

SDL_Surface *capture_screen(SessionType session)
{
    if (session == SESSION_WAYLAND)
        return capture_wayland();
    return capture_x11();
}
