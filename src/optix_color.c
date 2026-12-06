/* `fileno` is POSIX, and a strict C99 build (the default when `-std=c99`
 * disables GNU extensions) hides it behind a feature-test macro. Declare the
 * POSIX 2008 surface before the first system header so `fileno` is visible. */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "optix/optix_color.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#ifndef isatty
#define isatty _isatty
#endif
#ifndef fileno
#define fileno _fileno
#endif
#else
#include <unistd.h>
#endif

static bool color_enabled = false;
static bool color_initialized = false;

static bool detect_tty(void) { return (isatty(fileno(stdout)) != 0); }

static void ensure_initialized(void) {
    if (!color_initialized) {
        color_enabled = detect_tty();
        color_initialized = true;
    }
}

void optix_color_enable(bool enable) {
    color_enabled = enable;
    color_initialized = true;
}

bool optix_color_enabled(void) {
    ensure_initialized();
    return color_enabled;
}

const char *optix_color_code(optix_color color) {
    ensure_initialized();
    if (!color_enabled)
        return "";

    switch (color) {
    case OPTIX_COLOR_RED:
        return "\033[31m";
    case OPTIX_COLOR_GREEN:
        return "\033[32m";
    case OPTIX_COLOR_YELLOW:
        return "\033[33m";
    case OPTIX_COLOR_BLUE:
        return "\033[34m";
    case OPTIX_COLOR_MAGENTA:
        return "\033[35m";
    case OPTIX_COLOR_CYAN:
        return "\033[36m";
    case OPTIX_COLOR_BOLD:
        return "\033[1m";
    default:
        return "";
    }
}

void optix_print_colored(FILE *fp, const char *text, optix_color color) {
    if (!fp || !text)
        return;

    ensure_initialized();

    if (!color_enabled || color == OPTIX_COLOR_DEFAULT) {
        fputs(text, fp);
        return;
    }

    const char *code = optix_color_code(color);
    if (*code == '\0') {
        fputs(text, fp);
        return;
    }

    fputs(code, fp);
    fputs(text, fp);
    fputs("\033[0m", fp);
}
