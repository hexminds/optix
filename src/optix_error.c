// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix_internal.h"

static const char *error_strings[] = {"success",
                                      "unknown error",
                                      "missing required argument",
                                      "unexpected argument",
                                      "invalid value",
                                      "too many arguments",
                                      "ambiguous option",
                                      "conflicting options",
                                      "out of memory",
                                      "invalid configuration",
                                      "abbreviated option",
                                      "option must be the first letter of its word"};

#define ERROR_COUNT (sizeof(error_strings) / sizeof(error_strings[0]))

const char *optix_error_string(optix_error_code code) {
    if ((size_t)code < ERROR_COUNT) {
        return error_strings[code];
    }
    return "unknown error";
}

void optix_set_error(struct optix_result *result, optix_error_code code, const char *message,
                     const optix_allocator *alloc) {
    if (!result)
        return;
    optix_free_internal(result->error_message, alloc);
    result->error_code = code;
    if (message) {
        result->error_message = optix_strdup(message, alloc);
    } else {
        result->error_message = optix_strdup(optix_error_string(code), alloc);
    }
}

const char *optix_result_error(const struct optix_result *result) {
    if (!result) {
        return NULL;
    }
    return result->error_message;
}

optix_error_code optix_result_error_code(const struct optix_result *result) {
    if (!result) {
        return OPTIX_ERROR_UNKNOWN;
    }
    return result->error_code;
}
