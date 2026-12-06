#include "optix_internal.h"

#include <stdlib.h>
#include <string.h>

void optix_free(struct optix *parser);

static void init_option(struct optix_option *opt) {
    memset(opt, 0, sizeof(*opt));
    opt->nargs = OPTIX_NARGS_1;
    opt->type = OPTIX_TYPE_STRING;
    opt->action = OPTIX_STORE;
}

struct optix *optix_new_with_allocator(const char *prog,
                                       const char *description,
                                       const optix_allocator *alloc) {
    const optix_allocator *a = optix_resolve_allocator(alloc);
    struct optix *parser = (struct optix *)optix_calloc(1, sizeof(*parser), a);
    if (!parser)
        return NULL;

    parser->prog = optix_strdup(prog ? prog : "program", a);
    parser->description = optix_strdup(description, a);
    parser->prefix_chars = optix_strdup("-", a);
    parser->fromfile_prefix_chars = NULL;
    parser->env_prefix = NULL;
    parser->allocator_storage = *a;
    parser->allocator = &parser->allocator_storage;

    if (!parser->prog) {
        optix_free(parser);
        return NULL;
    }

    return parser;
}

struct optix *optix_new(const char *prog, const char *description) {
    return optix_new_with_allocator(prog, description, NULL);
}

void optix_free(struct optix *parser) {
    if (!parser || parser->frozen)
        return;
    const optix_allocator *a = parser->allocator;

    optix_free_internal(parser->prog, a);
    optix_free_internal(parser->description, a);
    optix_free_internal(parser->epilog, a);
    optix_free_internal(parser->usage, a);
    optix_free_internal(parser->prefix_chars, a);
    optix_free_internal(parser->fromfile_prefix_chars, a);
    optix_free_internal(parser->env_prefix, a);

    for (size_t i = 0; i < parser->option_count; i++) {
        struct optix_option *opt = &parser->options[i];
        optix_free_internal(opt->long_name, a);
        optix_free_internal(opt->help, a);
        optix_free_internal(opt->dest, a);
        optix_free_internal(opt->metavar, a);
        optix_free_internal(opt->default_value, a);
        optix_free_internal(opt->config_value, a);
        optix_free_internal(opt->const_value, a);
        optix_free_internal(opt->env_var, a);
        optix_free_internal(opt->pattern, a);
        for (size_t j = 0; j < opt->choices.count; j++) {
            optix_free_internal(opt->choices.items[j], a);
        }
        optix_free_internal(opt->choices.items, a);
    }
    optix_free_internal(parser->options, a);

    for (size_t i = 0; i < parser->positional_count; i++) {
        struct optix_option *opt = &parser->positionals[i];
        optix_free_internal(opt->long_name, a);
        optix_free_internal(opt->help, a);
        optix_free_internal(opt->dest, a);
        optix_free_internal(opt->metavar, a);
        optix_free_internal(opt->default_value, a);
        optix_free_internal(opt->config_value, a);
        optix_free_internal(opt->const_value, a);
        optix_free_internal(opt->env_var, a);
        optix_free_internal(opt->pattern, a);
        for (size_t j = 0; j < opt->choices.count; j++) {
            optix_free_internal(opt->choices.items[j], a);
        }
        optix_free_internal(opt->choices.items, a);
    }
    optix_free_internal(parser->positionals, a);

    for (size_t i = 0; i < parser->group_count; i++) {
        optix_free_internal(parser->groups[i].title, a);
        optix_free_internal(parser->groups[i].description, a);
        optix_free_internal(parser->groups[i].options, a);
    }
    optix_free_internal(parser->groups, a);

    for (size_t i = 0; i < parser->mutex_count; i++) {
        optix_free_internal(parser->mutexes[i].options, a);
    }
    optix_free_internal(parser->mutexes, a);

    for (size_t i = 0; i < parser->command_count; i++) {
        optix_free_internal(parser->commands[i].name, a);
        optix_free_internal(parser->commands[i].help, a);
        optix_free(parser->commands[i].parser);
    }
    optix_free_internal(parser->commands, a);

    optix_free_internal(parser, a);
}

static int ensure_capacity(void **array, size_t *count, size_t *capacity,
                           size_t item_size, const optix_allocator *alloc) {
    if (*count < *capacity)
        return 0;
    size_t new_cap = *capacity == 0 ? 8 : *capacity * 2;
    void *new_arr = optix_realloc(*array, *capacity * item_size,
                                  new_cap * item_size, alloc);
    if (!new_arr)
        return -1;
    *array = new_arr;
    *capacity = new_cap;
    return 0;
}

static char *auto_dest_name(const char *long_name, char short_name,
                            const optix_allocator *alloc) {
    if (long_name) {
        return optix_strdup(long_name, alloc);
    }
    if (short_name) {
        char buf[2] = {short_name, '\0'};
        return optix_strdup(buf, alloc);
    }
    return NULL;
}

static struct optix_option *
add_option_common(struct optix *parser, char short_name, const char *long_name,
                  optix_nargs nargs, optix_type type, const char *help,
                  const char *dest) {
    if (!parser || parser->frozen)
        return NULL;
    if (!long_name && !short_name)
        return NULL;

    const optix_allocator *a = parser->allocator;

    if (ensure_capacity((void **)&parser->options, &parser->option_count,
                        &parser->option_capacity, sizeof(struct optix_option),
                        a) != 0) {
        return NULL;
    }

    struct optix_option *opt = &parser->options[parser->option_count];
    init_option(opt);
    opt->owner = parser;

    opt->short_name = short_name;
    opt->long_name = optix_strdup(long_name, a);
    opt->nargs = nargs;
    opt->type = type;
    opt->help = optix_strdup(help, a);
    opt->dest = optix_strdup(dest, a);

    if (!opt->dest) {
        opt->dest = auto_dest_name(long_name, short_name, a);
    }

    parser->option_count++;
    return opt;
}

struct optix_option *optix_add_option(struct optix *parser, char short_name,
                                      const char *long_name, optix_nargs nargs,
                                      optix_type type, const char *help,
                                      const char *dest) {
    return add_option_common(parser, short_name, long_name, nargs, type, help,
                             dest);
}

struct optix_option *optix_add_positional(struct optix *parser,
                                          optix_nargs nargs, optix_type type,
                                          const char *help, const char *dest) {
    if (!parser || parser->frozen)
        return NULL;

    const optix_allocator *a = parser->allocator;

    if (ensure_capacity((void **)&parser->positionals,
                        &parser->positional_count, &parser->positional_capacity,
                        sizeof(struct optix_option), a) != 0) {
        return NULL;
    }

    struct optix_option *opt = &parser->positionals[parser->positional_count];
    init_option(opt);
    opt->owner = parser;

    opt->nargs = nargs;
    opt->type = type;
    opt->help = optix_strdup(help, a);
    opt->dest = optix_strdup(dest, a);
    opt->required =
        (nargs != OPTIX_NARGS_QUESTION && nargs != OPTIX_NARGS_STAR);

    if (nargs == OPTIX_NARGS_STAR || nargs == OPTIX_NARGS_PLUS) {
        opt->action = OPTIX_APPEND;
    }

    parser->positional_count++;
    return opt;
}

void optix_set_prog(struct optix *parser, const char *prog) {
    if (!parser || parser->frozen)
        return;
    const optix_allocator *a = parser->allocator;
    optix_free_internal(parser->prog, a);
    parser->prog = optix_strdup(prog ? prog : "program", a);
}

void optix_set_description(struct optix *parser, const char *description) {
    if (!parser || parser->frozen)
        return;
    const optix_allocator *a = parser->allocator;
    optix_free_internal(parser->description, a);
    parser->description = optix_strdup(description, a);
}

void optix_set_epilog(struct optix *parser, const char *epilog) {
    if (!parser || parser->frozen)
        return;
    const optix_allocator *a = parser->allocator;
    optix_free_internal(parser->epilog, a);
    parser->epilog = optix_strdup(epilog, a);
}

void optix_set_usage(struct optix *parser, const char *usage) {
    if (!parser || parser->frozen)
        return;
    const optix_allocator *a = parser->allocator;
    optix_free_internal(parser->usage, a);
    parser->usage = optix_strdup(usage, a);
}

void optix_set_prefix_chars(struct optix *parser, const char *chars) {
    if (!parser || parser->frozen)
        return;
    const optix_allocator *a = parser->allocator;
    optix_free_internal(parser->prefix_chars, a);
    parser->prefix_chars = optix_strdup(chars ? chars : "-", a);
}

void optix_set_fromfile_prefix_chars(struct optix *parser, const char *chars) {
    if (!parser || parser->frozen)
        return;
    const optix_allocator *a = parser->allocator;
    optix_free_internal(parser->fromfile_prefix_chars, a);
    parser->fromfile_prefix_chars = optix_strdup(chars, a);
}

void optix_option_set_default(struct optix_option *option,
                              const char *default_value) {
    if (!optix_option_is_mutable(option))
        return;
    const optix_allocator *a = optix_option_allocator(option);
    optix_free_internal(option->default_value, a);
    option->default_value = optix_strdup(default_value, a);
}

void optix_option_set_const(struct optix_option *option,
                            const char *const_value) {
    if (!optix_option_is_mutable(option))
        return;
    const optix_allocator *a = optix_option_allocator(option);
    optix_free_internal(option->const_value, a);
    option->const_value = optix_strdup(const_value, a);
}

void optix_option_set_choices(struct optix_option *option, const char **choices,
                              size_t count) {
    if (!optix_option_is_mutable(option))
        return;
    const optix_allocator *alloc = optix_option_allocator(option);

    for (size_t i = 0; i < option->choices.count; i++) {
        optix_free_internal(option->choices.items[i], alloc);
    }
    optix_free_internal(option->choices.items, alloc);
    option->choices.items = NULL;
    option->choices.count = 0;
    option->choices.capacity = 0;

    if (!choices || count == 0)
        return;

    option->choices.items = (char **)optix_calloc(count, sizeof(char *), alloc);
    if (!option->choices.items)
        return;

    for (size_t i = 0; i < count; i++) {
        option->choices.items[i] = optix_strdup(choices[i], alloc);
    }
    option->choices.count = count;
    option->choices.capacity = count;
    option->type = OPTIX_TYPE_ENUM;
}

void optix_option_set_required(struct optix_option *option, bool required) {
    if (!optix_option_is_mutable(option))
        return;
    option->required = required;
}

void optix_option_set_metavar(struct optix_option *option,
                              const char *metavar) {
    if (!optix_option_is_mutable(option))
        return;
    const optix_allocator *a = optix_option_allocator(option);
    optix_free_internal(option->metavar, a);
    option->metavar = optix_strdup(metavar, a);
}

void optix_option_set_action(struct optix_option *option, optix_action action) {
    if (!optix_option_is_mutable(option))
        return;
    option->action = action;
}

void optix_option_set_callback(struct optix_option *option,
                               optix_callback_fn callback, void *data) {
    if (!optix_option_is_mutable(option))
        return;
    option->callback = callback;
    option->callback_data = data;
}

void optix_option_set_validator(struct optix_option *option,
                                optix_validate_fn validator) {
    if (!optix_option_is_mutable(option))
        return;
    option->validator = validator;
}

struct optix_option *optix_find_option_short(struct optix *parser,
                                             char short_name) {
    if (!parser)
        return NULL;
    for (size_t i = 0; i < parser->option_count; i++) {
        if (parser->options[i].short_name == short_name) {
            return &parser->options[i];
        }
    }
    return NULL;
}

struct optix_option *optix_find_option_long(struct optix *parser,
                                            const char *long_name) {
    if (!parser || !long_name)
        return NULL;
    for (size_t i = 0; i < parser->option_count; i++) {
        if (parser->options[i].long_name &&
            optix_streq(parser->options[i].long_name, long_name)) {
            return &parser->options[i];
        }
    }
    return NULL;
}
