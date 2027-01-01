// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

﻿#include "optix/optix.h"
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("test", "A test program");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Enable verbose output", "verbose");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Output file", "output");
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file",
                         "input");

    const char *argv[] = {"test", "-v", "-o", "out.txt", "in.txt"};
    int argc = 5;

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        printf("Error: %s\n", optix_result_error(result));
    } else {
        printf("verbose=%s\n",
               optix_get_bool(result, "verbose") ? "true" : "false");
        printf("output=%s\n", optix_get_string(result, "output"));
        printf("input=%s\n", optix_get_string(result, "input"));
    }

    optix_result_free(result);
    optix_free(parser);

    printf("Version: %s\n", optix_version_string());
    printf("Library test passed!\n");
    return 0;
}
