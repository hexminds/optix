// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix_internal.h"

#include <stdlib.h>
#include <string.h>

static void *optix_default_alloc(size_t size, void *user_data) {
    (void)user_data;
    return malloc(size);
}

static void optix_default_free(void *ptr, void *user_data) {
    (void)user_data;
    free(ptr);
}

static optix_allocator global_default_allocator = {optix_default_alloc,
                                                   optix_default_free, NULL};

const optix_allocator *optix_default_allocator(void) {
    return &global_default_allocator;
}

void optix_set_default_allocator(const optix_allocator *allocator) {
    if (allocator) {
        global_default_allocator = *allocator;
    } else {
        global_default_allocator.alloc = optix_default_alloc;
        global_default_allocator.free = optix_default_free;
        global_default_allocator.user_data = NULL;
    }
}

const optix_allocator *optix_resolve_allocator(const optix_allocator *alloc) {
    if (alloc) {
        return alloc;
    }
    return &global_default_allocator;
}

bool optix_allocators_equal(const optix_allocator *a,
                            const optix_allocator *b) {
    const optix_allocator *left = optix_resolve_allocator(a);
    const optix_allocator *right = optix_resolve_allocator(b);
    return left->alloc == right->alloc && left->free == right->free &&
           left->user_data == right->user_data;
}

void *optix_alloc(size_t size) {
    const optix_allocator *a = optix_resolve_allocator(NULL);
    if (!a || !a->alloc) {
        return NULL;
    }
    return a->alloc(size, a->user_data);
}

void optix_mem_free(void *ptr) {
    if (!ptr) {
        return;
    }
    const optix_allocator *a = optix_resolve_allocator(NULL);
    if (!a || !a->free) {
        return;
    }
    a->free(ptr, a->user_data);
}

void *optix_malloc(size_t size, const optix_allocator *alloc) {
    const optix_allocator *a = optix_resolve_allocator(alloc);
    if (!a || !a->alloc) {
        return NULL;
    }
    return a->alloc(size, a->user_data);
}

void *optix_calloc(size_t count, size_t size, const optix_allocator *alloc) {
    size_t total = count * size;
    if (count != 0 && total / count != size) {
        return NULL;
    }
    void *ptr = optix_malloc(total, alloc);
    if (!ptr) {
        return NULL;
    }
    memset(ptr, 0, total);
    return ptr;
}

void *optix_realloc(void *ptr, size_t old_size, size_t new_size,
                    const optix_allocator *alloc) {
    const optix_allocator *a = optix_resolve_allocator(alloc);

    if (!ptr) {
        return a->alloc(new_size, a->user_data);
    }

    if (new_size == 0) {
        a->free(ptr, a->user_data);
        return NULL;
    }

    void *new_ptr = a->alloc(new_size, a->user_data);
    if (!new_ptr) {
        return NULL;
    }

    size_t copy_size = old_size < new_size ? old_size : new_size;
    memcpy(new_ptr, ptr, copy_size);
    a->free(ptr, a->user_data);
    return new_ptr;
}

char *optix_strdup(const char *str, const optix_allocator *alloc) {
    if (!str) {
        return NULL;
    }
    size_t len = strlen(str);
    return optix_strndup(str, len, alloc);
}

char *optix_strndup(const char *str, size_t n, const optix_allocator *alloc) {
    if (!str) {
        return NULL;
    }
    char *result = (char *)optix_malloc(n + 1, alloc);
    if (!result) {
        return NULL;
    }
    memcpy(result, str, n);
    result[n] = '\0';
    return result;
}

void optix_free_internal(void *ptr, const optix_allocator *alloc) {
    if (!ptr) {
        return;
    }
    const optix_allocator *a = optix_resolve_allocator(alloc);
    if (!a || !a->free) {
        return;
    }
    a->free(ptr, a->user_data);
}

static void free_value(optix_value *val, const optix_allocator *alloc) {
    if (!val)
        return;
    optix_free_internal(val->key, alloc);
    optix_free_internal(val->string_value, alloc);
    if (val->array_values) {
        for (size_t i = 0; i < val->array_count; i++) {
            optix_free_internal(val->array_values[i], alloc);
        }
        optix_free_internal(val->array_values, alloc);
    }
    memset(val, 0, sizeof(*val));
}

void optix_free_result(struct optix_result *result) {
    if (!result)
        return;
    const optix_allocator *alloc = result->allocator;
    for (size_t i = 0; i < result->value_count; i++) {
        free_value(&result->values[i], alloc);
    }
    optix_free_internal(result->values, alloc);
    optix_free_internal(result->error_message, alloc);
    optix_free_internal(result, alloc);
}
