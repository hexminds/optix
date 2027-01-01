// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/**
 * @file optix_namespace.h
 * @brief Parse result and value access.
 *
 * Provides the parsing entry point and functions to retrieve parsed
 * values from the result namespace by destination name.
 */

#ifndef OPTIX_NAMESPACE_H
#define OPTIX_NAMESPACE_H

#include "optix_export.h"

#include "optix_types.h"

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup parsing Parsing
 * @{
 */

/**
 * @brief Parse command-line arguments.
 *
 * This is the main entry point for parsing. It processes the given argument
 * array according to the parser's configured options, positionals, and
 * constraints.
 *
 * @param[in] parser The parser to use for parsing. Must not be NULL.
 * @param[in] argc   The argument count (typically from main).
 * @param[in] argv   The argument vector (typically from main). Must not be
 * NULL.
 *
 * @return A newly allocated parse result, or NULL on allocation failure.
 *         Check optix_result_error_code() for the parse outcome.
 *
 * @note The caller is responsible for freeing the result with
 *       optix_result_free().
 * @note The parser is NOT consumed or freed by this call and can be reused.
 * @thread_safety Not thread-safe. The parser must not be accessed by
 *                other threads during this call.
 */
OPTIX_API struct optix_result *optix_parse(struct optix *parser, int argc,
                                           const char **argv);

/**
 * @brief Free a parse result and all associated resources.
 *
 * @param[in] result The parse result to free. May be NULL (no-op).
 *
 * @thread_safety The result must not be accessed by other threads during
 *                or after this call.
 */
OPTIX_API void optix_result_free(struct optix_result *result);

/** @} */ /* end of parsing group */

/**
 * @defgroup value_access Value Access
 * @{
 */

/**
 * @brief Report whether a token supplied the given destination.
 *
 * Distinguishes the three observable states of a destination:
 * "never supplied" (`false`), "supplied without a value" (`true`, and the
 * typed getter returns NULL or its zero value), and "supplied with a value"
 * (`true`, and a getter returns that value, including the empty string).
 * Defaults, lazy defaults, environment variables, and config-file values
 * supply a value but never make a destination *given*.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return true if a command-line token supplied the destination, false
 *         otherwise or when the destination uses a callback.
 *
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API bool optix_was_given(const struct optix_result *result,
                               const char *dest);

/**
 * @brief Get a string value from the parse result.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return Pointer to the string value, or NULL if not set.
 *
 * @note The returned string is owned by the result and valid for its lifetime.
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API const char *optix_get_string(const struct optix_result *result,
                                       const char *dest);

/**
 * @brief Get an integer value from the parse result.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return The integer value, or 0 if not set.
 *
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API int optix_get_int(const struct optix_result *result,
                            const char *dest);

/**
 * @brief Get an unsigned integer value from the parse result.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return The unsigned integer value, or 0 if not set.
 *
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API unsigned int optix_get_uint(const struct optix_result *result,
                                      const char *dest);

/**
 * @brief Get a float value from the parse result.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return The float value, or 0.0f if not set.
 *
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API float optix_get_float(const struct optix_result *result,
                                const char *dest);

/**
 * @brief Get a double value from the parse result.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return The double value, or 0.0 if not set.
 *
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API double optix_get_double(const struct optix_result *result,
                                  const char *dest);

/**
 * @brief Get a boolean value from the parse result.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return The boolean value, or false if not set.
 *
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API bool optix_get_bool(const struct optix_result *result,
                              const char *dest);

/**
 * @brief Get an enum string value from the parse result.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return Pointer to the selected choice string, or NULL if not set.
 *
 * @note The returned string is owned by the result and valid for its lifetime.
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API const char *optix_get_enum(const struct optix_result *result,
                                     const char *dest);

/** @} */ /* end of value_access group */

/**
 * @defgroup array_access Array Access (nargs=* / nargs=+)
 * @{
 */

/**
 * @brief Get the number of values stored for a multi-value destination.
 *
 * Useful for options with nargs=OPTIX_NARGS_STAR or nargs=OPTIX_NARGS_PLUS.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 *
 * @return The number of values stored, or 0 if none.
 *
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API size_t optix_get_count(const struct optix_result *result,
                                 const char *dest);

/**
 * @brief Get a string value at a specific index for a multi-value destination.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 * @param[in] index  The zero-based index into the value array.
 *
 * @return Pointer to the string value at the given index, or NULL if the
 *         index is out of bounds or the value is not a string.
 *
 * @note The returned string is owned by the result and valid for its lifetime.
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API const char *optix_get_string_at(const struct optix_result *result,
                                          const char *dest, size_t index);

/**
 * @brief Get an integer value at a specific index for a multi-value
 * destination.
 *
 * @param[in] result The parse result. Must not be NULL.
 * @param[in] dest   The destination name. Must not be NULL.
 * @param[in] index  The zero-based index into the value array.
 *
 * @return The integer value at the given index, or 0 if the index is out
 *         of bounds.
 *
 * @thread_safety Safe to read concurrently, provided the result is not
 *                being modified.
 */
OPTIX_API int optix_get_int_at(const struct optix_result *result,
                               const char *dest, size_t index);

/** @} */ /* end of array_access group */

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_NAMESPACE_H */
