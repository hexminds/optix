// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/groups.c - Argument groups and mutex groups
 *
 * Demonstrates organizing options into logical groups for help output,
 * and using mutually exclusive options.
 *
 * Run:
 *   ./groups --input in.txt --output out.txt
 *   ./groups --verbose --output out.txt
 *   ./groups --quiet --output out.txt
 *   ./groups --verbose --quiet  # Error: mutually exclusive
 */

#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("groups", "Argument groups demo");

    /* Create display groups */
    struct optix_group *input_group =
        optix_add_group(parser, "Input Options", "Options controlling input");
    struct optix_group *output_group =
        optix_add_group(parser, "Output Options", "Options controlling output");
    struct optix_group *verbosity_group =
        optix_add_group(parser, "Verbosity", "Control output verbosity");

    /* Input group options */
    struct optix_option *input =
        optix_add_option(parser, 'i', "input", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Input file", "input");
    optix_group_add_option(input_group, input);

    struct optix_option *recursive = optix_add_option(
        parser, 'r', "recursive", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Recurse into directories", "recursive");
    optix_group_add_option(input_group, recursive);

    /* Output group options */
    struct optix_option *output =
        optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output file", "output");
    optix_group_add_option(output_group, output);

    struct optix_option *format =
        optix_add_option(parser, 'f', "format", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output format", "format");
    optix_group_add_option(output_group, format);

    /* Verbosity group with mutex */
    struct optix_mutex *verb_mutex = optix_add_mutex(parser, verbosity_group);
    struct optix_option *verbose =
        optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose output", "verbose");
    struct optix_option *quiet =
        optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Quiet output", "quiet");
    optix_mutex_add_option(verb_mutex, verbose);
    optix_mutex_add_option(verb_mutex, quiet);

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("input:     %s\n", optix_get_string(result, "input"));
    printf("output:    %s\n", optix_get_string(result, "output"));
    printf("recursive: %s\n",
           optix_get_bool(result, "recursive") ? "yes" : "no");
    printf("format:    %s\n", optix_get_string(result, "format"));
    printf("verbose:   %s\n", optix_get_bool(result, "verbose") ? "yes" : "no");
    printf("quiet:     %s\n", optix_get_bool(result, "quiet") ? "yes" : "no");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
