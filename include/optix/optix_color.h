/**
 * @file optix_color.h
 * @brief Colored terminal output support for help and error messages.
 *
 * Provides ANSI escape code support for printing colored text to the
 * terminal. Automatically detects TTY support and can be enabled/disabled
 * globally.
 */

#ifndef OPTIX_COLOR_H
#define OPTIX_COLOR_H

#include "optix_export.h"

#include <stdbool.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Available color codes for terminal output.
 */
typedef enum optix_color {
    /** Reset to default terminal color. */
    OPTIX_COLOR_DEFAULT = 0,
    /** Red text. */
    OPTIX_COLOR_RED,
    /** Green text. */
    OPTIX_COLOR_GREEN,
    /** Yellow text. */
    OPTIX_COLOR_YELLOW,
    /** Blue text. */
    OPTIX_COLOR_BLUE,
    /** Magenta text. */
    OPTIX_COLOR_MAGENTA,
    /** Cyan text. */
    OPTIX_COLOR_CYAN,
    /** Bold text (may appear as default color with bold attribute). */
    OPTIX_COLOR_BOLD
} optix_color;

/**
 * @brief Enable or disable colored output globally.
 *
 * When disabled, optix_print_colored() outputs plain text without
 * escape sequences.
 *
 * @param[in] enable  true to enable color output, false to disable.
 */
OPTIX_API void optix_color_enable(bool enable);

/**
 * @brief Check if colored output is currently enabled.
 *
 * @return true if color output is enabled, false otherwise.
 */
OPTIX_API bool optix_color_enabled(void);

/**
 * @brief Get the ANSI escape sequence for a color.
 *
 * Returns the escape code string (e.g., "\\033[31m" for red) or an
 * empty string if color is disabled or the color is OPTIX_COLOR_DEFAULT.
 *
 * @param[in] color  The color to get the code for.
 *
 * @return Pointer to a static string containing the ANSI escape sequence,
 *         or an empty string for DEFAULT or when color is disabled.
 */
OPTIX_API const char *optix_color_code(optix_color color);

/**
 * @brief Print colored text to a FILE stream.
 *
 * Outputs the text wrapped in the appropriate ANSI escape sequences.
 * If color is disabled or fp is not a TTY, outputs plain text.
 *
 * @param[in] fp     The output stream (e.g., stdout, stderr).
 * @param[in] text   The text to print. Must not be NULL.
 * @param[in] color  The color to use for the text.
 */
OPTIX_API void optix_print_colored(FILE *fp, const char *text,
                                   optix_color color);

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_COLOR_H */
