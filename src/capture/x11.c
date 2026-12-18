/*
 * X11 capture: read the root window with XGetImage.
 * On multi-monitor setups this is the whole virtual screen.
 */

#include "capture.h"

#include <string.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

static XImage *grab_root_window(int *out_w, int *out_h)
{
    Display *display = XOpenDisplay(NULL);
    Window root = DefaultRootWindow(display);

    XWindowAttributes attrs;
    XGetWindowAttributes(display, root, &attrs);
    *out_w = attrs.width;
    *out_h = attrs.height;

    XImage *img = XGetImage(display, root, 0, 0, attrs.width, attrs.height,
                            AllPlanes, ZPixmap);
    XCloseDisplay(display);
    return img;
}

/* Map the XImage color masks to the matching SDL pixel format. */
static bool ximage_format(const XImage *ximage, SDL_PixelFormat *fmt)
{
    if (ximage->bits_per_pixel == 32) {
        if (ximage->red_mask == 0x000000FF)
            *fmt = SDL_PIXELFORMAT_XBGR8888;
        else
            *fmt = SDL_PIXELFORMAT_XRGB8888; /* the usual BGRx layout */
        return true;
    }
    if (ximage->bits_per_pixel == 24) {
        *fmt = (ximage->red_mask == 0xFF0000) ? SDL_PIXELFORMAT_RGB24
                                              : SDL_PIXELFORMAT_BGR24;
        return true;
    }
    return false;
}

SDL_Surface *capture_x11(void)
{
    int width, height;
    XImage *ximage = grab_root_window(&width, &height);
    if (!ximage)
        return NULL;

    SDL_PixelFormat fmt;
    if (!ximage_format(ximage, &fmt)) {
        SDL_Log("capture_x11: unsupported bpp %d", ximage->bits_per_pixel);
        return NULL;
    }

    SDL_Surface *surface = SDL_CreateSurface(width, height, fmt);
    if (!surface) {
        SDL_Log("SDL_CreateSurface failed: %s", SDL_GetError());
        return NULL;
    }

    if (!SDL_LockSurface(surface)) {
        SDL_Log("SDL_LockSurface failed: %s", SDL_GetError());
        SDL_DestroySurface(surface);
        return NULL;
    }

    const int row_bytes = (ximage->bits_per_pixel / 8) * width;
    for (int y = 0; y < height; y++) {
        const Uint8 *src = (const Uint8 *)ximage->data + (size_t)y * ximage->bytes_per_line;
        Uint8 *dst = (Uint8 *)surface->pixels + (size_t)y * surface->pitch;
        memcpy(dst, src, row_bytes);
    }

    SDL_UnlockSurface(surface);
    return surface;
}
