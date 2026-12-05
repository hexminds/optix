/**
 * @file optix_arena.h
 * @brief Opt-in bump allocator backed by a small number of large blocks.
 *
 * An arena groups many short-lived allocations into one ownership domain.
 * It is never installed as the default automatically; callers obtain an
 * `optix_allocator` view and pass it to the library explicitly.
 */

#ifndef OPTIX_ARENA_H
#define OPTIX_ARENA_H

#include "optix_export.h"
#include "optix_memory.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Opaque arena instance. */
typedef struct optix_arena optix_arena;

/**
 * @brief Create an arena.
 *
 * @param[in] block_size Minimum bytes requested from the C runtime per block.
 *                       Zero selects the library default.
 * @return The new arena, or NULL on allocation failure.
 *
 * @note Backing blocks are allocated lazily on the first allocation.
 * @thread_safety Not thread-safe. Callers must serialize concurrent access.
 */
OPTIX_API optix_arena *optix_arena_create(size_t block_size);

/**
 * @brief Release all blocks owned by an arena.
 *
 * @param[in,out] arena Arena to destroy. NULL is ignored.
 *
 * @note Every parser and result created with an allocator view of this arena
 *       must be freed before the arena is destroyed.
 */
OPTIX_API void optix_arena_destroy(optix_arena *arena);

/**
 * @brief Reclaim all allocations made since creation or the previous reset.
 *
 * @param[in,out] arena Arena to reset. NULL is ignored.
 *
 * @note One backing block is retained for reuse. Resetting while a parser or
 *       result created from this arena is still alive invalidates it.
 */
OPTIX_API void optix_arena_reset(optix_arena *arena);

/**
 * @brief Report bytes handed out since creation or the previous reset.
 *
 * @param[in] arena Arena to query.
 * @return Allocated bytes, or zero for NULL.
 */
OPTIX_API size_t optix_arena_bytes_used(const optix_arena *arena);

/**
 * @brief Borrow the allocator view of an arena.
 *
 * @param[in,out] arena Arena to query.
 * @return A stable view owned by the arena, or NULL for NULL.
 *
 * @note The returned pointer remains valid until `optix_arena_destroy()`.
 *       The arena's `free` callback is a no-op; memory is reclaimed by
 *       `optix_arena_reset()` or `optix_arena_destroy()`.
 */
OPTIX_API const optix_allocator *optix_arena_allocator(optix_arena *arena);

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_ARENA_H */
