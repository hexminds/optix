#include "optix/optix_plugin.h"
#include "optix_internal.h"

#include <string.h>

#define optix_MAX_CUSTOM_TYPES 32

typedef struct optix_custom_type_entry {
    char *type_name;
    optix_type_parse_fn parse_fn;
    optix_allocator allocator;
    bool in_use;
} optix_custom_type_entry;

static optix_custom_type_entry custom_types[optix_MAX_CUSTOM_TYPES];

int optix_register_type(const char *type_name, optix_type_parse_fn parse_fn) {
    if (!type_name || !parse_fn)
        return -1;

    for (int i = 0; i < optix_MAX_CUSTOM_TYPES; i++) {
        if (custom_types[i].in_use &&
            strcmp(custom_types[i].type_name, type_name) == 0) {
            custom_types[i].parse_fn = parse_fn;
            return 0;
        }
    }

    for (int i = 0; i < optix_MAX_CUSTOM_TYPES; i++) {
        if (!custom_types[i].in_use) {
            custom_types[i].allocator = *optix_resolve_allocator(NULL);
            custom_types[i].type_name =
                optix_strdup(type_name, &custom_types[i].allocator);
            if (!custom_types[i].type_name) {
                memset(&custom_types[i].allocator, 0,
                       sizeof(custom_types[i].allocator));
                return -1;
            }
            custom_types[i].parse_fn = parse_fn;
            custom_types[i].in_use = true;
            return 0;
        }
    }

    return -1;
}

void optix_unregister_type(const char *type_name) {
    if (!type_name)
        return;

    for (int i = 0; i < optix_MAX_CUSTOM_TYPES; i++) {
        if (custom_types[i].in_use &&
            strcmp(custom_types[i].type_name, type_name) == 0) {
            optix_free_internal(custom_types[i].type_name,
                                &custom_types[i].allocator);
            custom_types[i].type_name = NULL;
            custom_types[i].parse_fn = NULL;
            memset(&custom_types[i].allocator, 0,
                   sizeof(custom_types[i].allocator));
            custom_types[i].in_use = false;
            return;
        }
    }
}
