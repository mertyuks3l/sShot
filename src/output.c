#include "output.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include <SDL3_image/SDL_image.h>

#define CLIPBOARD_TMP_FILE "/tmp/sshot_clipboard.png"

bool output_save(SDL_Surface *surface, const char *path)
{
    if (!IMG_SavePNG(surface, path)) {
        fprintf(stderr, "Error saving image: %s\n", SDL_GetError());
        return false;
    }
    return true;
}

typedef struct {
    char *path; /* copy of the chosen path, or NULL on cancel/error */
    bool done;
} SaveDialogResult;

static void save_dialog_callback(void *userdata, const char *const *filelist, int filter)
{
    (void)filter;
    SaveDialogResult *res = userdata;

    res->path = (filelist && filelist[0]) ? SDL_strdup(filelist[0]) : NULL;
    res->done = true;
}

char *output_ask_save_path(void)
{
    char default_name[128];
    time_t now = time(NULL);
    strftime(default_name, sizeof(default_name),
             "screenshot_%Y-%m-%d_%H-%M-%S.png", localtime(&now));

    SaveDialogResult res = { NULL, false };
    SDL_ShowSaveFileDialog(save_dialog_callback, &res, NULL, NULL, 0, default_name);

    /* Keep events flowing until the dialog answers */
    SDL_Event event;
    while (!res.done) {
        SDL_WaitEvent(&event);
        SDL_PumpEvents();
    }
    return res.path;
}

bool output_copy_to_clipboard(SDL_Surface *surface, SessionType session)
{
    if (!output_save(surface, CLIPBOARD_TMP_FILE))
        return false;

    const char *cmd = (session == SESSION_WAYLAND)
        ? "wl-copy --type image/png < " CLIPBOARD_TMP_FILE
        : "xclip -selection clipboard -t image/png -i " CLIPBOARD_TMP_FILE;

    if (system(cmd) != 0) {
        fprintf(stderr, "Error copying image to clipboard\n");
        return false;
    }
    return true;
}
