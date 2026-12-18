#include "output.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <SDL3_image/SDL_image.h>

bool output_save(SDL_Surface *surface, const char *path)
{
    if (!IMG_SavePNG(surface, path)) {
        fprintf(stderr, "Error saving image: %s\n", SDL_GetError());
        return false;
    }
    return true;
}

typedef struct {
    char *path;          /* copy of the chosen path, or NULL on cancel/error */
    SDL_AtomicInt done;  /* the callback may run on another thread */
} SaveDialogResult;

static void save_dialog_callback(void *userdata, const char *const *filelist, int filter)
{
    (void)filter;
    SaveDialogResult *res = userdata;

    if (!filelist)
        fprintf(stderr, "Save dialog failed: %s\n", SDL_GetError());
    res->path = (filelist && filelist[0]) ? SDL_strdup(filelist[0]) : NULL;
    SDL_SetAtomicInt(&res->done, 1);
}

char *output_ask_save_path(SDL_Window *parent)
{
    char default_name[128];
    time_t now = time(NULL);
    strftime(default_name, sizeof(default_name),
             "screenshot_%Y-%m-%d_%H-%M-%S.png", localtime(&now));

    SaveDialogResult res = { NULL, { 0 } };
    SDL_ShowSaveFileDialog(save_dialog_callback, &res, parent, NULL, 0, default_name);

    /* Keep the window responsive until the dialog answers. Wait with a
     * timeout: the callback doesn't post an event, so a plain
     * SDL_WaitEvent() could sleep until the mouse moved. */
    SDL_Event event;
    while (!SDL_GetAtomicInt(&res.done))
        SDL_WaitEventTimeout(&event, 50);

    return res.path;
}

/* The clipboard tool for the session: wl-copy (wl-clipboard) or xclip. */
static const char *clipboard_command(SessionType session, const char **program)
{
    if (session == SESSION_WAYLAND) {
        *program = "wl-copy";
        return "wl-copy --type image/png";
    }
    *program = "xclip";
    return "xclip -selection clipboard -t image/png -i";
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
