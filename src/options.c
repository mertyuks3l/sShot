#include "options.h"

#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include "config.h"

#define MAX_DELAY_SECONDS 3600

static void print_usage(FILE *out, const char *prog)
{
    fprintf(out,
        "Usage: %s [OPTION]...\n"
        "Take a screenshot, then crop, annotate, save or copy it.\n"
        "\n"
        "  -d, --delay SECONDS   wait before taking the screenshot\n"
        "  -o, --output FILE     save to FILE (.png or .jpg) instead of asking\n"
        "  -s, --save            don't open the editor: save the whole screen\n"
        "                        to FILE, or to ~/Pictures/screenshot_<time>.png\n"
        "  -c, --clipboard       don't open the editor: copy the whole screen\n"
        "  -h, --help            show this help and exit\n"
        "  -V, --version         show the version and exit\n"
        "\n"
        "Examples:\n"
        "  %s -d 5               open the editor after 5 seconds\n"
        "  %s -s -o shot.png     save the whole screen to shot.png\n"
        "  %s -c                 copy the whole screen to the clipboard\n",
        prog, prog, prog, prog);
}

static bool parse_delay(const char *text, int *out)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno || end == text || *end != '\0' || value < 0 || value > MAX_DELAY_SECONDS)
        return false;
    *out = (int)value;
    return true;
}

OptionsResult options_parse(int argc, char **argv, Options *opts)
{
    static const struct option long_options[] = {
        { "delay",     required_argument, NULL, 'd' },
        { "output",    required_argument, NULL, 'o' },
        { "save",      no_argument,       NULL, 's' },
        { "clipboard", no_argument,       NULL, 'c' },
        { "help",      no_argument,       NULL, 'h' },
        { "version",   no_argument,       NULL, 'V' },
        { NULL, 0, NULL, 0 },
    };
    const char *prog = argc > 0 ? argv[0] : "sshot";
    int c;

    *opts = (Options){ 0 };

    while ((c = getopt_long(argc, argv, "d:o:schV", long_options, NULL)) != -1) {
        switch (c) {
        case 'd':
            if (!parse_delay(optarg, &opts->delay_seconds)) {
                fprintf(stderr, "%s: invalid delay '%s' (0 to %d seconds)\n",
                        prog, optarg, MAX_DELAY_SECONDS);
                return OPTIONS_EXIT_ERROR;
            }
            break;
        case 'o':
            opts->output = optarg;
            break;
        case 's':
            opts->save = true;
            break;
        case 'c':
            opts->clipboard = true;
            break;
        case 'h':
            print_usage(stdout, prog);
            return OPTIONS_EXIT_OK;
        case 'V':
            printf("%s %s\n", APP_NAME, APP_VERSION);
            return OPTIONS_EXIT_OK;
        default:
            fprintf(stderr, "Try '%s --help' for more information.\n", prog);
            return OPTIONS_EXIT_ERROR;
        }
    }

    if (optind < argc) {
        fprintf(stderr, "%s: unexpected argument '%s'\n", prog, argv[optind]);
        fprintf(stderr, "Try '%s --help' for more information.\n", prog);
        return OPTIONS_EXIT_ERROR;
    }
    return OPTIONS_RUN;
}
