// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/flags.c - Flags and boolean options
 *
 * Demonstrates store_true, store_false, count actions, and combined flags.
 *
 * Build:
 *   gcc -o flags flags.c -I../include -L../build -loptix
 *
 * Run:
 *   ./flags -v          # verbose = true
 *   ./flags -vvv        # verbose count = 3
 *   ./flags -q          # quiet = true
 *   ./flags -v -d       # verbose + debug
 */

#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("flags", "Flag options demo");

    /* store_true: sets dest to true when flag is present */
    struct optix_option *verbose =
        optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Enable verbose output", "verbose");
    optix_option_set_action(verbose, OPTIX_STORE_TRUE);

    /* store_false: sets dest to false when flag is present */
    struct optix_option *quiet =
        optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Suppress output", "quiet");
    optix_option_set_action(quiet, OPTIX_STORE_FALSE);

    /* count: increments counter for each occurrence */
    struct optix_option *debug =
        optix_add_option(parser, 'd', "debug", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Debug level (repeat for more)", "debug");
    optix_option_set_action(debug, OPTIX_COUNT);

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("verbose: %s\n",
           optix_get_bool(result, "verbose") ? "true" : "false");
    printf("quiet:   %s\n", optix_get_bool(result, "quiet") ? "true" : "false");
    printf("debug:   %d\n", optix_get_int(result, "debug"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
