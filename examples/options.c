// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/options.c - All option types with defaults
 *
 * Demonstrates STRING, INT, UINT, FLOAT, DOUBLE, BOOL, and ENUM types
 * with custom default values.
 *
 * Run:
 *   ./options --name Alice --port 8080 --rate 3.14 --color blue
 */

#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("options", "All option types demo");

    /* String option with default */
    struct optix_option *name =
        optix_add_option(parser, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Your name", "name");
    optix_option_set_default(name, "World");

    /* Integer option with default */
    struct optix_option *port =
        optix_add_option(parser, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                         "Port number", "port");
    optix_option_set_default(port, "80");

    /* Unsigned integer option */
    optix_add_option(parser, 's', "size", OPTIX_NARGS_1, OPTIX_TYPE_UINT,
                     "Buffer size", "size");

    /* Float option */
    optix_add_option(parser, 'r', "rate", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT,
                     "Processing rate", "rate");

    /* Double option */
    optix_add_option(parser, 'P', "precision", OPTIX_NARGS_1, OPTIX_TYPE_DOUBLE,
                     "Precision level", "precision");

    /* Boolean option */
    optix_add_option(parser, 'f', "force", OPTIX_NARGS_1, OPTIX_TYPE_BOOL,
                     "Force operation", "force");

    /* Enum option */
    struct optix_option *color =
        optix_add_option(parser, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_ENUM,
                         "Color scheme", "color");
    const char *colors[] = {"red", "green", "blue", "auto"};
    optix_option_set_choices(color, colors, 4);
    optix_option_set_default(color, "auto");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("name:      %s\n", optix_get_string(result, "name"));
    printf("port:      %d\n", optix_get_int(result, "port"));
    printf("size:      %u\n", optix_get_uint(result, "size"));
    printf("rate:      %.2f\n", optix_get_float(result, "rate"));
    printf("precision: %.6f\n", optix_get_double(result, "precision"));
    printf("force:     %s\n",
           optix_get_bool(result, "force") ? "true" : "false");
    printf("color:     %s\n", optix_get_enum(result, "color"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
