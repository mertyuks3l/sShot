/*
 * Command-line options.
 */

#ifndef OPTIONS_H
#define OPTIONS_H

#include <stdbool.h>

typedef struct {
    int delay_seconds;   /* wait before taking the screenshot */
    const char *output;  /* save here instead of asking (editor) or by default (--save) */
    bool save;           /* no editor: save the whole screen and exit */
    bool clipboard;      /* no editor: copy the whole screen and exit */
} Options;

typedef enum {
    OPTIONS_RUN,         /* go on */
    OPTIONS_EXIT_OK,     /* --help or --version was printed */
    OPTIONS_EXIT_ERROR,  /* bad arguments, usage was printed */
} OptionsResult;

OptionsResult options_parse(int argc, char **argv, Options *opts);

#endif /* OPTIONS_H */
