#include "optix/optix_batch.h"
#include "optix_internal.h"

#include <string.h>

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

static void init_option(struct optix_option *opt) {
    memset(opt, 0, sizeof(*opt));
    opt->nargs = OPTIX_NARGS_1;
    opt->type = OPTIX_TYPE_STRING;
    opt->action = OPTIX_STORE;
}

int optix_add_options_batch(struct optix *parser, const optix_option_def *defs,
                            size_t count) {
    if (!parser || !defs || count == 0 || parser->frozen)
        return -1;

    const optix_allocator *a = parser->allocator;

    for (size_t i = 0; i < count; i++) {
        const optix_option_def *def = &defs[i];

        if (!def->long_name && !def->short_name)
            return -1;

        if (ensure_capacity((void **)&parser->options, &parser->option_count,
                            &parser->option_capacity,
                            sizeof(struct optix_option), a) != 0) {
            return -1;
        }

        struct optix_option *opt = &parser->options[parser->option_count];
        init_option(opt);
        opt->owner = parser;

        opt->short_name = def->short_name;
        opt->long_name = optix_strdup(def->long_name, a);
        opt->nargs = def->nargs;
        opt->type = def->type;
        opt->action = def->action;
        opt->required = def->required;
        opt->help = optix_strdup(def->help, a);
        opt->dest = optix_strdup(def->dest, a);
        opt->metavar = optix_strdup(def->metavar, a);
        opt->default_value = optix_strdup(def->default_value, a);

        if (!opt->dest) {
            opt->dest = auto_dest_name(def->long_name, def->short_name, a);
        }

        parser->option_count++;
    }

    return 0;
}
