// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix_internal.h"

#include <stdlib.h>
#include <string.h>

struct optix_result *optix_result_new(struct optix *parser) {
    if (!parser)
        return NULL;

    const optix_allocator *a = parser->allocator;
    struct optix_result *result =
        (struct optix_result *)optix_calloc(1, sizeof(*result), a);
    if (!result)
        return NULL;

    result->parser = parser;
    result->allocator_storage = *a;
    result->allocator = &result->allocator_storage;
    result->error_code = OPTIX_OK;
    /* Reserve only as many slots as the parser can produce, capped at the
     * previous 16-slot ceiling so large parsers keep the old growth path. */
    size_t capacity = parser->option_count;
    if (capacity > 16) {
        capacity = 16;
    } else {
        size_t remaining = 16 - capacity;
        size_t positional = parser->positional_count;
        capacity += positional < remaining ? positional : remaining;
    }
    if (capacity == 0) {
        capacity = 1;
    }

    result->value_capacity = capacity;
    result->values = (optix_value *)optix_calloc(result->value_capacity,
                                                 sizeof(optix_value), a);

    if (!result->values) {
        optix_free_internal(result, a);
        return NULL;
    }

    return result;
}

optix_value *optix_result_find(struct optix_result *result, const char *key) {
    if (!result || !key)
        return NULL;

    for (size_t i = 0; i < result->value_count; i++) {
        if (result->values[i].key && optix_streq(result->values[i].key, key)) {
            return &result->values[i];
        }
    }
    return NULL;
}

int optix_result_reserve(struct optix_result *result, size_t extra) {
    if (!result)
        return -1;

    const size_t max_size = (size_t)-1;
    if (extra > max_size - result->value_count) {
        return -1;
    }

    size_t needed = result->value_count + extra;
    if (needed <= result->value_capacity) {
        return 0;
    }

    size_t new_cap = result->value_capacity ? result->value_capacity : 1;
    while (new_cap < needed) {
        if (new_cap > max_size / 2) {
            return -1;
        }
        new_cap *= 2;
    }
    if (new_cap > max_size / sizeof(optix_value)) {
        return -1;
    }

    const optix_allocator *a = result->allocator;
    size_t old_size = result->value_capacity * sizeof(optix_value);
    size_t new_size = new_cap * sizeof(optix_value);
    optix_value *new_vals =
        (optix_value *)optix_realloc(result->values, old_size, new_size, a);
    if (!new_vals) {
        return -1;
    }

    memset(new_vals + result->value_capacity, 0,
           (new_cap - result->value_capacity) * sizeof(optix_value));
    result->values = new_vals;
    result->value_capacity = new_cap;
    return 0;
}

optix_value *optix_result_get_or_create(struct optix_result *result,
                                        const char *key) {
    if (!result || !key)
        return NULL;

    optix_value *val = optix_result_find(result, key);
    if (val)
        return val;

    if (optix_result_reserve(result, 1) != 0) {
        return NULL;
    }

    const optix_allocator *a = result->allocator;
    val = &result->values[result->value_count];
    memset(val, 0, sizeof(*val));
    val->key = optix_strdup(key, a);
    if (!val->key)
        return NULL;

    result->value_count++;
    return val;
}

int optix_value_copy(optix_value *dst, const optix_value *src,
                     const optix_allocator *alloc) {
    if (!dst || !src)
        return -1;

    char *new_string = NULL;
    char **new_array = NULL;
    size_t i = 0;

    if (src->string_value) {
        new_string = optix_strdup(src->string_value, alloc);
        if (!new_string)
            return -1;
    }

    if (src->array_count > 0) {
        new_array =
            (char **)optix_calloc(src->array_count, sizeof(char *), alloc);
        if (!new_array) {
            optix_free_internal(new_string, alloc);
            return -1;
        }
        for (i = 0; i < src->array_count; i++) {
            new_array[i] = optix_strdup(src->array_values[i], alloc);
            if (!new_array[i]) {
                for (size_t j = 0; j < i; j++) {
                    optix_free_internal(new_array[j], alloc);
                }
                optix_free_internal(new_array, alloc);
                optix_free_internal(new_string, alloc);
                return -1;
            }
        }
    }

    optix_free_internal(dst->string_value, alloc);
    if (dst->array_values) {
        for (i = 0; i < dst->array_count; i++) {
            optix_free_internal(dst->array_values[i], alloc);
        }
        optix_free_internal(dst->array_values, alloc);
    }

    dst->string_value = new_string;
    dst->int_value = src->int_value;
    dst->uint_value = src->uint_value;
    dst->float_value = src->float_value;
    dst->double_value = src->double_value;
    dst->bool_value = src->bool_value;
    dst->is_set = src->is_set;
    dst->given = src->given;
    dst->array_values = new_array;
    dst->array_count = new_array ? src->array_count : 0;
    dst->array_capacity = dst->array_count;
    return 0;
}

void optix_result_free(struct optix_result *result) {
    optix_free_result(result);
}

bool optix_was_given(const struct optix_result *result, const char *dest) {
    if (!result || !dest)
        return false;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    return val != NULL && val->given;
}

const char *optix_get_string(const struct optix_result *result,
                             const char *dest) {
    if (!result || !dest)
        return NULL;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    if (!val || !val->is_set)
        return NULL;
    return val->string_value;
}

int optix_get_int(const struct optix_result *result, const char *dest) {
    if (!result || !dest)
        return 0;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    if (!val || !val->is_set)
        return 0;
    return val->int_value;
}

unsigned int optix_get_uint(const struct optix_result *result,
                            const char *dest) {
    if (!result || !dest)
        return 0;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    if (!val || !val->is_set)
        return 0;
    return val->uint_value;
}

float optix_get_float(const struct optix_result *result, const char *dest) {
    if (!result || !dest)
        return 0.0f;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    if (!val || !val->is_set)
        return 0.0f;
    return val->float_value;
}

double optix_get_double(const struct optix_result *result, const char *dest) {
    if (!result || !dest)
        return 0.0;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    if (!val || !val->is_set)
        return 0.0;
    return val->double_value;
}

bool optix_get_bool(const struct optix_result *result, const char *dest) {
    if (!result || !dest)
        return false;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    if (!val || !val->is_set)
        return false;
    return val->bool_value;
}

const char *optix_get_enum(const struct optix_result *result,
                           const char *dest) {
    return optix_get_string(result, dest);
}

size_t optix_get_count(const struct optix_result *result, const char *dest) {
    if (!result || !dest)
        return 0;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    if (!val || !val->is_set)
        return 0;
    if (val->array_values)
        return val->array_count;
    return val->string_value ? 1 : 0;
}

const char *optix_get_string_at(const struct optix_result *result,
                                const char *dest, size_t index) {
    if (!result || !dest)
        return NULL;
    const optix_value *val =
        optix_result_find((struct optix_result *)result, dest);
    if (!val || !val->is_set)
        return NULL;
    if (val->array_values && index < val->array_count) {
        return val->array_values[index];
    }
    if (index == 0 && val->string_value) {
        return val->string_value;
    }
    return NULL;
}

int optix_get_int_at(const struct optix_result *result, const char *dest,
                     size_t index) {
    const char *str = optix_get_string_at(result, dest, index);
    if (!str)
        return 0;
    return atoi(str);
}
