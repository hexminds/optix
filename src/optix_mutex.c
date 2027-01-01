// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix_internal.h"

#include <string.h>

struct optix_mutex *optix_add_mutex(struct optix *parser,
                                    struct optix_group *group) {
    if (!parser)
        return NULL;

    const optix_allocator *a = parser->allocator;

    if (parser->mutex_count >= parser->mutex_capacity) {
        size_t new_cap =
            parser->mutex_capacity == 0 ? 4 : parser->mutex_capacity * 2;
        struct optix_mutex *new_mutexes = (struct optix_mutex *)optix_realloc(
            parser->mutexes,
            parser->mutex_capacity * sizeof(struct optix_mutex),
            new_cap * sizeof(struct optix_mutex), a);
        if (!new_mutexes)
            return NULL;
        parser->mutexes = new_mutexes;
        parser->mutex_capacity = new_cap;
    }

    struct optix_mutex *mutex = &parser->mutexes[parser->mutex_count];
    memset(mutex, 0, sizeof(*mutex));
    mutex->owner = parser;

    mutex->display_group = group;
    mutex->option_capacity = 4;
    mutex->options = (struct optix_option **)optix_calloc(
        mutex->option_capacity, sizeof(struct optix_option *), a);

    if (!mutex->options)
        return NULL;

    parser->mutex_count++;
    return mutex;
}

void optix_mutex_add_option(struct optix_mutex *mutex,
                            struct optix_option *option) {
    if (!mutex || !option)
        return;

    const optix_allocator *a = mutex->owner ? mutex->owner->allocator : NULL;

    if (mutex->option_count >= mutex->option_capacity) {
        size_t new_cap = mutex->option_capacity * 2;
        struct optix_option **new_opts = (struct optix_option **)optix_realloc(
            mutex->options,
            mutex->option_capacity * sizeof(struct optix_option *),
            new_cap * sizeof(struct optix_option *), a);
        if (!new_opts)
            return;
        mutex->options = new_opts;
        mutex->option_capacity = new_cap;
    }

    mutex->options[mutex->option_count] = option;
    mutex->option_count++;
}

int optix_mutex_check(struct optix_mutex *mutex, struct optix_result *result,
                      const char **conflict_name) {
    if (!mutex)
        return 0;

    int set_count = 0;
    const char *first_name = NULL;

    for (size_t i = 0; i < mutex->option_count; i++) {
        struct optix_option *opt = mutex->options[i];
        if (!opt || !opt->dest)
            continue;

        bool given = false;
        if (result) {
            optix_value *val = optix_result_find(result, opt->dest);
            if (val && val->given) {
                given = true;
            }
        }

        if (given) {
            set_count++;
            if (set_count == 1) {
                first_name = opt->long_name ? opt->long_name : "";
            }
        }
    }

    if (set_count > 1) {
        if (conflict_name)
            *conflict_name = first_name;
        return -1;
    }
    return 0;
}
