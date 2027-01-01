// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/error_handling.c - Error diagnostics
 *
 * Demonstrates comprehensive error handling with detailed
 * diagnostics for various error conditions.
 *
 * Run:
 *   ./error_handling --port abc        # Invalid value
 *   ./error_handling --port 80 --port 443  # Too many values
 *   ./error_handling                  # Missing required option
 *   ./error_handling --unknown-flag   # Unknown option
 */

#include <optix/optix.h>
#include <stdio.h>

static const char *error_code_name(optix_error_code code) {
    switch (code) {
    case OPTIX_OK:
        return "OK";
    case OPTIX_ERROR_UNKNOWN:
        return "UNKNOWN_ERROR";
    case OPTIX_ERROR_MISSING_ARGUMENT:
        return "MISSING_ARGUMENT";
    case OPTIX_ERROR_UNEXPECTED_ARGUMENT:
        return "UNEXPECTED_ARGUMENT";
    case OPTIX_ERROR_INVALID_VALUE:
        return "INVALID_VALUE";
    case OPTIX_ERROR_TOO_MANY_ARGUMENTS:
        return "TOO_MANY_ARGUMENTS";
    case OPTIX_ERROR_AMBIGUOUS_OPTION:
        return "AMBIGUOUS_OPTION";
    case OPTIX_ERROR_CONFLICT:
        return "CONFLICT";
    case OPTIX_ERROR_OUT_OF_MEMORY:
        return "OUT_OF_MEMORY";
    case OPTIX_ERROR_INVALID_CONFIG:
        return "INVALID_CONFIG";
    }
    return "UNRECOGNIZED";
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("error_handling", "Error handling demo");

    /* Required option */
    struct optix_option *name =
        optix_add_option(parser, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Your name (required)", "name");
    optix_option_set_required(name, true);

    /* Int option for type error demo */
    optix_add_option(parser, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                     "Port number", "port");

    /* Enum option for choice error demo */
    struct optix_option *level =
        optix_add_option(parser, 'l', "level", OPTIX_NARGS_1, OPTIX_TYPE_ENUM,
                         "Log level", "level");
    const char *levels[] = {"debug", "info", "warn", "error"};
    optix_option_set_choices(level, levels, 4);

    struct optix_result *result = optix_parse(parser, argc, argv);
    optix_error_code errcode = optix_result_error_code(result);

    if (errcode != OPTIX_OK) {
        fprintf(stderr, "Parse failed!\n");
        fprintf(stderr, "  Error code: %s (%d)\n", error_code_name(errcode),
                errcode);
        fprintf(stderr, "  Message:    %s\n", optix_result_error(result));
        fprintf(stderr, "\nHint: Run with --help for usage information.\n");
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("Success!\n");
    printf("  name:  %s\n", optix_get_string(result, "name"));
    printf("  port:  %d\n", optix_get_int(result, "port"));
    printf("  level: %s\n", optix_get_enum(result, "level"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
