// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/basic.c - Simplest argument parser
 *
 * Demonstrates creating a minimal parser with a single option
 * and a positional argument.
 *
 * Build:
 *   gcc -o basic basic.c -I../include -L../build -loptix
 *
 * Run:
 *   ./basic -o output.txt input.txt
 */

#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    /* Create a parser with program name and description */
    struct optix *parser =
        optix_new("basic", "A minimal argument parser example");

    /* Add a short option: -o / --output */
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file path", "output");

    /* Add a positional argument */
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");

    /* Parse command-line arguments */
    struct optix_result *result = optix_parse(parser, argc, argv);

    /* Check for errors */
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    /* Access parsed values */
    const char *input = optix_get_string(result, "input");
    const char *output = optix_get_string(result, "output");

    printf("Input:  %s\n", input ? input : "(none)");
    printf("Output: %s\n", output ? output : "(default)");

    /* Cleanup */
    optix_result_free(result);
    optix_free(parser);
    return 0;
}
