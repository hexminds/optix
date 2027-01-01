// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/**
 * @file optix_unicode.h
 * @brief Unicode/UTF-8 support utilities.
 *
 * Provides helper functions for working with UTF-8 encoded strings,
 * which are used throughout the library for help text and display.
 */

#ifndef OPTIX_UNICODE_H
#define OPTIX_UNICODE_H

#include "optix_export.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Count the Unicode codepoints in a UTF-8 string.
 *
 * Counts well-formed UTF-8 codepoints. Wide characters (CJK), combining
 * marks, and zero-width characters are each counted once; no East Asian
 * display-width semantics are applied. This is used for help-text sizing.
 *
 * @param[in] str The UTF-8 string to measure. NULL yields zero.
 *
 * @return The number of well-formed codepoints.
 *
 * @note Malformed sequences and stray bytes are skipped and do not
 *       contribute to the count.
 * @thread_safety Safe to call from multiple threads concurrently.
 */
OPTIX_API size_t optix_utf8_strlen(const char *str);

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_UNICODE_H */
