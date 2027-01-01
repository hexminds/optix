// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix_internal.h"

#include <string.h>

struct optix *optix_new(const char *prog, const char *description);
void optix_free(struct optix *parser);

struct optix_command *optix_add_command(struct optix *parser, const char *name,
                                        const char *help,
                                        optix_callback_fn callback) {
    if (!parser || !name)
        return NULL;

    const optix_allocator *a = parser->allocator;

    if (parser->command_count >= parser->command_capacity) {
        size_t new_cap =
            parser->command_capacity == 0 ? 4 : parser->command_capacity * 2;
        struct optix_command *new_cmds = (struct optix_command *)optix_realloc(
            parser->commands,
            parser->command_capacity * sizeof(struct optix_command),
            new_cap * sizeof(struct optix_command), a);
        if (!new_cmds)
            return NULL;
        parser->commands = new_cmds;
        parser->command_capacity = new_cap;
    }

    struct optix_command *cmd = &parser->commands[parser->command_count];
    memset(cmd, 0, sizeof(*cmd));

    cmd->name = optix_strdup(name, a);
    cmd->help = optix_strdup(help, a);
    cmd->callback = callback;

    if (!cmd->name) {
        optix_free_internal(cmd->name, a);
        optix_free_internal(cmd->help, a);
        return NULL;
    }

    cmd->parser = optix_new_with_allocator(cmd->name, NULL, a);
    if (!cmd->parser) {
        optix_free_internal(cmd->name, a);
        optix_free_internal(cmd->help, a);
        memset(cmd, 0, sizeof(*cmd));
        return NULL;
    }

    parser->command_count++;
    return cmd;
}

struct optix *optix_command_get_parser(struct optix_command *command) {
    if (!command)
        return NULL;
    return command->parser;
}

struct optix_command *optix_find_command(struct optix *parser,
                                         const char *name) {
    if (!parser || !name)
        return NULL;

    for (size_t i = 0; i < parser->command_count; i++) {
        if (parser->commands[i].name &&
            optix_streq(parser->commands[i].name, name)) {
            return &parser->commands[i];
        }
    }
    return NULL;
}
