/*
 * Finding the icons at run time.
 */

#ifndef ASSETS_H
#define ASSETS_H

#include <stddef.h>

/*
 * Pick the asset folder, first match wins:
 *   1. $SSHOT_ASSET_DIR
 *   2. <binary dir>/../share/sshot/  (installed with any PREFIX, AppImage)
 *   3. <binary dir>/src/assets/      (running ./sshot from the source tree)
 *   4. the folder set at build time   (default /usr/share/sshot/)
 */
void assets_init(void);

/* Full path of an asset file; points into a buffer reused per call site. */
const char *asset_path(char *buf, size_t size, const char *name);

#endif /* ASSETS_H */
