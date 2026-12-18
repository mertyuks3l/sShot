#include "output.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <SDL3_image/SDL_image.h>

#define JPEG_QUALITY 92

static const SDL_DialogFileFilter save_filters[] = {
    { "PNG image", "png" },
    { "JPEG image", "jpg;jpeg" },
};

static bool has_extension(const char *path, const char *ext)
{
    const char *dot = SDL_strrchr(path, '.');
    const char *slash = SDL_strrchr(path, '/');
    return dot && (!slash || dot > slash) && SDL_strcasecmp(dot + 1, ext) == 0;
}

static bool is_jpeg_path(const char *path)
{
    return has_extension(path, "jpg") || has_extension(path, "jpeg");
}

char *output_with_extension(const char *path, bool prefer_jpeg)
{
    char *result = NULL;
    if (has_extension(path, "png") || is_jpeg_path(path))
        return SDL_strdup(path);
    SDL_asprintf(&result, "%s.%s", path, prefer_jpeg ? "jpg" : "png");
    return result;
}

bool output_save(SDL_Surface *surface, const char *path)
{
    const bool ok = is_jpeg_path(path) ? IMG_SaveJPG(surface, path, JPEG_QUALITY)
                                       : IMG_SavePNG(surface, path);
    if (!ok)
        fprintf(stderr, "Error saving image to %s: %s\n", path, SDL_GetError());
    return ok;
}

void output_default_filename(char *buf, size_t size)
{
    time_t now = time(NULL);
    strftime(buf, size, "screenshot_%Y-%m-%d_%H-%M-%S.png", localtime(&now));
}

char *output_default_path(void)
{
    char name[128];
    char *path = NULL;
    output_default_filename(name, sizeof(name));

    /* XDG Pictures folder (ends in '/'); SDL returns NULL when
     * ~/.config/user-dirs.dirs is missing, so fall back to ~/Pictures */
    char fallback[1024] = "";
    const char *pictures = SDL_GetUserFolder(SDL_FOLDER_PICTURES);
    const char *home = getenv("HOME");
    if (!pictures && home) {
        SDL_snprintf(fallback, sizeof(fallback), "%s/Pictures/", home);
        pictures = fallback;
    }

    if (pictures && access(pictures, W_OK) == 0)
        SDL_asprintf(&path, "%s%s", pictures, name);
    else
        path = SDL_strdup(name);
    return path;
}

typedef struct {
    char *path;          /* copy of the chosen path, or NULL on cancel/error */
    int filter;          /* index of the file type picked in the dialog, or -1 */
    SDL_AtomicInt done;  /* the callback may run on another thread */
} SaveDialogResult;

static void save_dialog_callback(void *userdata, const char *const *filelist, int filter)
{
    SaveDialogResult *res = userdata;

    if (!filelist)
        fprintf(stderr, "Save dialog failed: %s\n", SDL_GetError());
    res->path = (filelist && filelist[0]) ? SDL_strdup(filelist[0]) : NULL;
    res->filter = filter;
    SDL_SetAtomicInt(&res->done, 1);
}

char *output_ask_save_path(SDL_Window *parent)
{
    /* Start in the Pictures folder: with only a file name, the portal
     * opened its own default folder (often the last one used or home). */
    char *default_path = output_default_path();

    SaveDialogResult res = { NULL, -1, { 0 } };
    SDL_ShowSaveFileDialog(save_dialog_callback, &res, parent,
                           save_filters, SDL_arraysize(save_filters), default_path);

    /* Keep the window responsive until the dialog answers. Wait with a
     * timeout: the callback doesn't post an event, so a plain
     * SDL_WaitEvent() could sleep until the mouse moved. */
    SDL_Event event;
    while (!SDL_GetAtomicInt(&res.done))
        SDL_WaitEventTimeout(&event, 50);
    SDL_free(default_path);

    if (!res.path)
        return NULL;

    /* A name typed without an extension gets the one of the chosen type */
    char *path = output_with_extension(res.path, res.filter == 1);
    SDL_free(res.path);
    return path;
}

/* The clipboard tool for the session: wl-copy (wl-clipboard) or xclip.
 * Its output goes to /dev/null: the tool keeps running in the background to
 * serve the clipboard and would otherwise hold open the pipe of a caller such
 * as `sshot -c | ...`. */
static const char *clipboard_command(SessionType session, const char **program)
{
    if (session == SESSION_WAYLAND) {
        *program = "wl-copy";
        return "wl-copy --type image/png >/dev/null 2>&1";
    }
    *program = "xclip";
    return "xclip -selection clipboard -t image/png -i >/dev/null 2>&1";
}

static bool in_path(const char *program)
{
    const char *path = getenv("PATH");
    if (!path)
        return false;

    char *dirs = SDL_strdup(path);
    bool found = false;
    char *save = NULL;
    for (char *dir = SDL_strtok_r(dirs, ":", &save); dir && !found;
         dir = SDL_strtok_r(NULL, ":", &save)) {
        char *candidate = NULL;
        if (SDL_asprintf(&candidate, "%s/%s", dir, program) > 0) {
            found = access(candidate, X_OK) == 0;
            SDL_free(candidate);
        }
    }
    SDL_free(dirs);
    return found;
}

bool output_clipboard_available(SessionType session, const char **program)
{
    clipboard_command(session, program);
    return in_path(*program);
}

bool output_encode_png(SDL_Surface *surface, void **data, size_t *size)
{
    SDL_IOStream *io = SDL_IOFromDynamicMem();
    if (!io)
        return false;

    if (!IMG_SavePNG_IO(surface, io, false)) {
        fprintf(stderr, "Error encoding PNG: %s\n", SDL_GetError());
        SDL_CloseIO(io);
        return false;
    }

    SDL_PropertiesID props = SDL_GetIOProperties(io);
    *size = (size_t)SDL_GetIOSize(io);
    *data = SDL_GetPointerProperty(props, SDL_PROP_IOSTREAM_DYNAMIC_MEMORY_POINTER, NULL);
    /* Take ownership of the buffer; free it with SDL_free() */
    SDL_SetPointerProperty(props, SDL_PROP_IOSTREAM_DYNAMIC_MEMORY_POINTER, NULL);
    SDL_CloseIO(io);
    return *data != NULL;
}

/*
 * Pipe the PNG to wl-copy or xclip. Both keep running in the background
 * to serve the clipboard after sShot exits. Call this after the sShot
 * window is gone: on X11, a window that reads the clipboard while closing
 * can make xclip fail with BadWindow and drop the image.
 */
bool output_copy_png_to_clipboard(const void *png, size_t size, SessionType session)
{
    const char *program;
    const char *cmd = clipboard_command(session, &program);

    void (*old_handler)(int) = signal(SIGPIPE, SIG_IGN);
    FILE *pipe = popen(cmd, "w");
    bool ok = false;
    if (pipe) {
        ok = fwrite(png, 1, size, pipe) == size;
        ok = (pclose(pipe) == 0) && ok;
    }
    signal(SIGPIPE, old_handler);

    if (!ok)
        fprintf(stderr, "Error copying image to clipboard with %s\n", program);
    return ok;
}
