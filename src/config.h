/*
 * Build-time settings. The Makefile passes SSHOT_VERSION and SSHOT_ASSET_DIR.
 */

#ifndef CONFIG_H
#define CONFIG_H

#define APP_NAME "sShot"

#ifdef SSHOT_VERSION
#define APP_VERSION SSHOT_VERSION
#else
#define APP_VERSION "unknown"
#endif

#ifdef SSHOT_ASSET_DIR
#define ASSET_DIR SSHOT_ASSET_DIR
#else
#define ASSET_DIR "/usr/share/sshot/"
#endif

#endif /* CONFIG_H */
