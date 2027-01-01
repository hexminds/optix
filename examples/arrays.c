// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/arrays.c - nargs=+ and nargs=* for multi-value arguments
 *
 * Demonstrates collecting multiple values into arrays using
 * OPTIX_NARGS_STAR (zero or more) and OPTIX_NARGS_PLUS (one or more).
 *
 * Run:
 *   ./arrays file1.txt file2.txt file3.txt
 *   ./arrays -I /usr/include -I /usr/local/include
 *   ./arrays --include a.h --include b.h
 *   ./arrays                      # nargs=* allows empty
 */

#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("arrays", "Multi-value arguments demo");

    /* Positional: zero or more files */
    optix_add_positional(parser, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                         "Input files", "files");

    /* -I: append each occurrence */
    struct optix_option *includes =
        optix_add_option(parser, 'I', "include", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Include path", "includes");
    optix_option_set_action(includes, OPTIX_APPEND);

    /* --tag: nargs=? (zero or one) */
    optix_add_option(parser, 't', "tag", OPTIX_NARGS_QUESTION,
                     OPTIX_TYPE_STRING, "Optional tag", "tag");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    /* Print collected files */
    size_t file_count = optix_get_count(result, "files");
    printf("Files (%zu):\n", file_count);
    for (size_t i = 0; i < file_count; i++) {
        printf("  [%zu] %s\n", i, optix_get_string_at(result, "files", i));
    }

    /* Print collected includes */
    size_t inc_count = optix_get_count(result, "includes");
    printf("Includes (%zu):\n", inc_count);
    for (size_t i = 0; i < inc_count; i++) {
        printf("  [%zu] %s\n", i, optix_get_string_at(result, "includes", i));
    }

    /* Print tag */
    const char *tag = optix_get_string(result, "tag");
    printf("Tag: %s\n", tag ? tag : "(none)");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
