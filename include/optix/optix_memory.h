// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/**
 * @file optix_memory.h
 * @brief Custom allocator support for the optix library.
 *
 * Provides a mechanism to replace the default memory allocator with a
 * custom implementation. This is useful for embedded systems, debugging,
 * or integrating with application-specific memory pools.
 */

#ifndef OPTIX_MEMORY_H
#define OPTIX_MEMORY_H

#include "optix_export.h"

#include "optix_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Memory allocator interface.
 *
 * Holds function pointers for custom allocation and deallocation,
 * along with an opaque user data pointer that is passed through
 * to the functions on each call.
 */
typedef struct optix_allocator {
    /** @brief Allocation function. Must not be NULL. */
    optix_alloc_fn alloc;

    /** @brief Deallocation function. Must not be NULL. */
    optix_free_fn free;

    /** @brief Opaque pointer passed to alloc and free functions. */
    void *user_data;
} optix_allocator;

/**
 * @brief Get the current default allocator.
 *
 * Returns a pointer to the default allocator configuration. If no custom
 * allocator has been set, this returns the built-in standard library
 * allocator (malloc/free).
 *
 * @return Pointer to the current default allocator. Never NULL.
 *
 * @note The returned pointer is valid until optix_set_default_allocator()
 *       is called. It must not be freed by the caller.
 * @thread_safety Not thread-safe. The default allocator is global state.
 */
OPTIX_API const optix_allocator *optix_default_allocator(void);

/**
 * @brief Set the default allocator for all subsequent parser operations.
 *
 * Replaces the global default allocator. All parsers created after this
 * call will use the new allocator. Existing parsers are not affected.
 *
 * @param[in] allocator Pointer to the new allocator configuration. The
 *                      struct is copied internally, so the caller retains
 *                      ownership of the original. Pass NULL to restore the
 *                      built-in malloc/free allocator.
 *
 * @note Each parser and parse result keeps its own copy, so changing the
 *       default does not affect objects that already exist.
 * @thread_safety Not thread-safe. Set the default before creating parsers
 *                when multiple threads may create parsers concurrently.
 */
OPTIX_API void optix_set_default_allocator(const optix_allocator *allocator);

/**
 * @brief Allocate memory using the current default allocator.
 *
 * This is an internal convenience function. Most users do not need to call
 * this directly.
 *
 * @param[in] size Number of bytes to allocate.
 * @return Pointer to allocated memory, or NULL on allocation failure.
 *
 * @note Uses the current global default allocator. Do not change the default
 *       between an optix_alloc() call and the matching optix_mem_free().
 * @thread_safety Thread-safe if the underlying allocator is thread-safe.
 */
OPTIX_API void *optix_alloc(size_t size);

/**
 * @brief Free memory using the current default allocator.
 *
 * This is an internal convenience function. Most users do not need to call
 * this directly.
 *
 * @param[in] ptr Pointer to memory to free. May be NULL (no-op).
 *
 * @note Uses the current global default allocator; see optix_alloc().
 * @thread_safety Thread-safe if the underlying allocator is thread-safe.
 */
OPTIX_API void optix_mem_free(void *ptr);

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_MEMORY_H */
