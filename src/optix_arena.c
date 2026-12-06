#include "optix/optix_arena.h"

#include <stdint.h>
#include <stdlib.h>

#define OPTIX_ARENA_ALIGNMENT                                                  \
    (sizeof(void *) > sizeof(double) ? sizeof(void *) : sizeof(double))
#define OPTIX_ARENA_DEFAULT_BLOCK ((size_t)64 * 1024)

typedef union optix_arena_slot {
    void *pointer;
    double real;
    long long integer;
} optix_arena_slot;

struct optix_arena_block {
    struct optix_arena_block *next;
    size_t capacity;
    size_t used;
    optix_arena_slot alignment;
    unsigned char data[];
};

struct optix_arena {
    struct optix_arena_block *blocks;
    size_t block_size;
    size_t bytes_used;
    optix_allocator allocator;
};

static int optix_arena_align(size_t size, size_t *aligned) {
    const size_t alignment = OPTIX_ARENA_ALIGNMENT;
    if (size > SIZE_MAX - (alignment - 1)) {
        return -1;
    }
    *aligned = ((size + alignment - 1) / alignment) * alignment;
    return 0;
}

static void *optix_arena_alloc_cb(size_t size, void *user_data) {
    optix_arena *arena = (optix_arena *)user_data;
    if (!arena) {
        return NULL;
    }
    if (size == 0) {
        size = 1;
    }

    size_t aligned_size = 0;
    if (optix_arena_align(size, &aligned_size) != 0 ||
        arena->bytes_used > SIZE_MAX - aligned_size) {
        return NULL;
    }

    struct optix_arena_block *block = arena->blocks;
    if (!block || block->capacity - block->used < aligned_size) {
        size_t capacity =
            aligned_size > arena->block_size ? aligned_size : arena->block_size;
        size_t aligned_capacity = 0;
        if (optix_arena_align(capacity, &aligned_capacity) != 0 ||
            aligned_capacity > SIZE_MAX - sizeof(*block)) {
            return NULL;
        }

        block = (struct optix_arena_block *)malloc(sizeof(*block) +
                                                   aligned_capacity);
        if (!block) {
            return NULL;
        }
        block->next = arena->blocks;
        block->capacity = aligned_capacity;
        block->used = 0;
        arena->blocks = block;
    }

    void *ptr = block->data + block->used;
    block->used += aligned_size;
    arena->bytes_used += aligned_size;
    return ptr;
}

static void optix_arena_free_cb(void *ptr, void *user_data) {
    (void)ptr;
    (void)user_data;
}

optix_arena *optix_arena_create(size_t block_size) {
    if (block_size == 0) {
        block_size = OPTIX_ARENA_DEFAULT_BLOCK;
    }

    size_t aligned = 0;
    if (optix_arena_align(block_size, &aligned) != 0) {
        return NULL;
    }

    optix_arena *arena = (optix_arena *)malloc(sizeof(*arena));
    if (!arena) {
        return NULL;
    }

    arena->blocks = NULL;
    arena->block_size = aligned;
    arena->bytes_used = 0;
    arena->allocator.alloc = optix_arena_alloc_cb;
    arena->allocator.free = optix_arena_free_cb;
    arena->allocator.user_data = arena;
    return arena;
}

void optix_arena_destroy(optix_arena *arena) {
    if (!arena) {
        return;
    }

    struct optix_arena_block *block = arena->blocks;
    while (block) {
        struct optix_arena_block *next = block->next;
        free(block);
        block = next;
    }
    free(arena);
}

void optix_arena_reset(optix_arena *arena) {
    if (!arena) {
        return;
    }

    struct optix_arena_block *keep = arena->blocks;
    if (keep) {
        struct optix_arena_block *block = keep->next;
        while (block) {
            struct optix_arena_block *next = block->next;
            free(block);
            block = next;
        }
        keep->next = NULL;
        keep->used = 0;
        arena->blocks = keep;
    }
    arena->bytes_used = 0;
}

size_t optix_arena_bytes_used(const optix_arena *arena) {
    return arena ? arena->bytes_used : 0;
}

const optix_allocator *optix_arena_allocator(optix_arena *arena) {
    return arena ? &arena->allocator : NULL;
}
