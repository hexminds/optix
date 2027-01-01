// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/enums.c - Enum choices
 *
 * Demonstrates using OPTIX_TYPE_ENUM with optix_option_set_choices()
 * to restrict option values to a predefined set.
 *
 * Run:
 *   ./enums --color red
 *   ./enums --color blue
 *   ./enums --color yellow  # Error: invalid choice
 *   ./enums                # Uses default "auto"
 */

#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("enums", "Enum choices demo");

    /* Color enum with choices */
    struct optix_option *color = optix_add_option(parser, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_ENUM,
                                                  "Color scheme (red, green, blue, auto)", "color");
    const char *colors[] = {"red", "green", "blue", "auto"};
    optix_option_set_choices(color, colors, 4);
    optix_option_set_default(color, "auto");

    /* Log level enum */
    struct optix_option *log = optix_add_option(parser, 'l', "log-level", OPTIX_NARGS_1, OPTIX_TYPE_ENUM,
                                                "Log level (debug, info, warn, error)", "log_level");
    const char *levels[] = {"debug", "info", "warn", "error"};
    optix_option_set_choices(log, levels, 4);
    optix_option_set_default(log, "info");

    /* Mode enum */
    struct optix_option *mode = optix_add_option(parser, 'm', "mode", OPTIX_NARGS_1, OPTIX_TYPE_ENUM,
                                                 "Operating mode (read, write, append)", "mode");
    const char *modes[] = {"read", "write", "append"};
    optix_option_set_choices(mode, modes, 3);

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("color:     %s\n", optix_get_enum(result, "color"));
    printf("log-level: %s\n", optix_get_enum(result, "log_level"));
    printf("mode:      %s\n", optix_get_enum(result, "mode"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
