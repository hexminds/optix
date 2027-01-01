// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix_internal.h"

#include <string.h>

struct optix_group *optix_add_group(struct optix *parser, const char *title,
                                    const char *description) {
    if (!parser)
        return NULL;

    const optix_allocator *a = parser->allocator;

    if (parser->group_count >= parser->group_capacity) {
        size_t new_cap =
            parser->group_capacity == 0 ? 4 : parser->group_capacity * 2;
        struct optix_group *new_groups = (struct optix_group *)optix_realloc(
            parser->groups, parser->group_capacity * sizeof(struct optix_group),
            new_cap * sizeof(struct optix_group), a);
        if (!new_groups)
            return NULL;
        parser->groups = new_groups;
        parser->group_capacity = new_cap;
    }

    struct optix_group *group = &parser->groups[parser->group_count];
    memset(group, 0, sizeof(*group));
    group->owner = parser;

    group->title = optix_strdup(title, a);
    group->description = optix_strdup(description, a);
    group->option_capacity = 4;
    group->options = (struct optix_option **)optix_calloc(
        group->option_capacity, sizeof(struct optix_option *), a);

    if (!group->title || !group->options) {
        optix_free_internal(group->title, a);
        optix_free_internal(group->description, a);
        optix_free_internal(group->options, a);
        return NULL;
    }

    parser->group_count++;
    return group;
}

void optix_group_add_option(struct optix_group *group,
                            struct optix_option *option) {
    if (!group || !option)
        return;

    const optix_allocator *a = group->owner ? group->owner->allocator : NULL;

    if (group->option_count >= group->option_capacity) {
        size_t new_cap = group->option_capacity * 2;
        struct optix_option **new_opts = (struct optix_option **)optix_realloc(
            group->options,
            group->option_capacity * sizeof(struct optix_option *),
            new_cap * sizeof(struct optix_option *), a);
        if (!new_opts)
            return;
        group->options = new_opts;
        group->option_capacity = new_cap;
    }

    group->options[group->option_count] = option;
    group->option_count++;
    option->group = group;
}
