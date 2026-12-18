#include "assets.h"

#include <stdlib.h>
#include <unistd.h>

#include <SDL3/SDL.h>

#include "config.h"

static char asset_dir[1024] = ASSET_DIR;

static bool try_dir(const char *dir)
{
    char probe[1100];
    SDL_snprintf(probe, sizeof(probe), "%s/icon.png", dir);
    if (access(probe, R_OK) != 0)
        return false;
    SDL_snprintf(asset_dir, sizeof(asset_dir), "%s/", dir);
    return true;
}

void assets_init(void)
{
    const char *env = getenv("SSHOT_ASSET_DIR");
    if (env && *env && try_dir(env))
        return;

    const char *base = SDL_GetBasePath(); /* folder of the binary, ends in '/' */
    if (base) {
        char dir[1024];
        SDL_snprintf(dir, sizeof(dir), "%s../share/sshot", base);
        if (try_dir(dir))
            return;
        SDL_snprintf(dir, sizeof(dir), "%ssrc/assets", base);
        if (try_dir(dir))
            return;
    }
    /* keep the build-time default */
}

const char *asset_path(char *buf, size_t size, const char *name)
{
    SDL_snprintf(buf, size, "%s%s", asset_dir, name);
    return buf;
}
