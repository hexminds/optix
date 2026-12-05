/**
 * @file optix_thread.h
 * @brief Thread-safe parsing support for the optix library.
 *
 * Provides functions to freeze a parser configuration and perform
 * thread-safe parsing by documenting that frozen parsers can be used
 * concurrently by multiple threads for read-only parsing operations.
 */

#ifndef OPTIX_THREAD_H
#define OPTIX_THREAD_H

#include "optix_export.h"

#include "optix_types.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Mark a parser as frozen (read-only).
 *
 * Once frozen, the parser configuration must not be modified. Mutating
 * parser and option setters become no-ops, and add functions return
 * NULL (or an error), so the configuration stays immutable. This
 * enables safe concurrent use of the parser across multiple threads
 * for parsing operations.
 *
 * @param[in,out] parser The parser to freeze. Must not be NULL.
 *
 * @thread_safety This function is not thread-safe. It should be called
 *                before any concurrent parsing begins.
 */
OPTIX_API void optix_freeze(struct optix *parser);

/**
 * @brief Check if a parser is frozen (read-only).
 *
 * @param[in] parser The parser to query. Must not be NULL.
 *
 * @return true if the parser is frozen, false otherwise.
 *
 * @thread_safety Safe to call concurrently on the same parser.
 */
OPTIX_API bool optix_is_frozen(const struct optix *parser);

/**
 * @brief Thread-safe parse: parse arguments using a frozen parser.
 *
 * Creates a parse result from the given arguments using the parser's
 * configuration. The parser must be frozen (via optix_freeze()) before
 * calling this function. Multiple threads may call this function
 * concurrently on the same frozen parser, each receiving independent
 * results.
 *
 * @param[in] parser The frozen parser to use. Must not be NULL and must
 *                   be frozen.
 * @param[in] argc   The argument count (typically from main).
 * @param[in] argv   The argument vector (typically from main). Must not
 *                   be NULL.
 *
 * @return A newly allocated parse result, or NULL on allocation failure.
 *         Check optix_result_error_code() for the parse outcome.
 *
 * @note The caller is responsible for freeing the result with
 *       optix_result_free().
 * @note This function behaves identically to optix_parse() but
 *       documents the requirement that the parser be frozen for safe
 *       concurrent use.
 * @thread_safety Safe to call concurrently on the same frozen parser.
 *                Each call produces an independent result.
 */
OPTIX_API struct optix_result *
optix_parse_threadsafe(struct optix *parser, int argc, const char **argv);

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_THREAD_H */
