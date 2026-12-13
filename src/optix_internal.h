#ifndef OPTIX_INTERNAL_H
#define OPTIX_INTERNAL_H

#ifdef _MSC_VER
#pragma warning(disable : 4996)
#endif

#include "optix/optix.h"

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct optix_string_array {
    char **items;
    size_t count;
    size_t capacity;
} optix_string_array;

struct optix_option {
    char short_name;
    char *long_name;
    optix_nargs nargs;
    optix_type type;
    optix_action action;
    char *help;
    char *dest;
    char *default_value;
    char *config_value;
    char *const_value;
    char *metavar;
    bool required;
    optix_string_array choices;
    optix_callback_fn callback;
    void *callback_data;
    optix_validate_fn validator;
    char *env_var;
    struct optix *owner;
    struct optix_group *group;

    int range_min_int;
    int range_max_int;
    float range_min_float;
    float range_max_float;
    char *pattern;

    optix_lazy_default_fn lazy_default_fn;
    void *lazy_default_data;
};

struct optix {
    char *prog;
    char *description;
    char *epilog;
    char *usage;
    char *prefix_chars;
    char *fromfile_prefix_chars;
    char *env_prefix;

    struct optix_option *options;
    size_t option_count;
    size_t option_capacity;

    struct optix_option *positionals;
    size_t positional_count;
    size_t positional_capacity;

    struct optix_group *groups;
    size_t group_count;
    size_t group_capacity;

    struct optix_mutex *mutexes;
    size_t mutex_count;
    size_t mutex_capacity;

    struct optix_command *commands;
    size_t command_count;
    size_t command_capacity;

    optix_allocator allocator_storage;
    const optix_allocator *allocator;

    bool frozen;

    /* Opaque C++-wrapper state owned by the parser. The C core never reads or
     * writes this pointer; it exists so the C++ wrapper can attach per-parser
     * data (e.g. validator std::function objects) without changing the public
     * C API/ABI. Initialized to NULL by optix_calloc() and never freed by the
     * C core. */
    void *cpp_state;
};

typedef struct optix_value {
    char *key;
    char *string_value;
    int int_value;
    unsigned int uint_value;
    float float_value;
    double double_value;
    bool bool_value;
    bool is_set;
    bool given;
    optix_type type;
    char **array_values;
    size_t array_count;
    size_t array_capacity;
} optix_value;

struct optix_result {
    optix_value *values;
    size_t value_count;
    size_t value_capacity;
    optix_error_code error_code;
    char *error_message;
    optix_allocator allocator_storage;
    const optix_allocator *allocator;
    struct optix *parser;
};

struct optix_group {
    char *title;
    char *description;
    struct optix *owner;
    struct optix_option **options;
    size_t option_count;
    size_t option_capacity;
};

struct optix_mutex {
    struct optix_group *display_group;
    struct optix *owner;
    struct optix_option **options;
    size_t option_count;
    size_t option_capacity;
};

struct optix_command {
    char *name;
    char *help;
    optix_callback_fn callback;
    void *callback_data;
    struct optix *parser;
};

static inline const optix_allocator *
optix_option_allocator(const struct optix_option *option) {
    return (option && option->owner) ? option->owner->allocator : NULL;
}

static inline bool optix_option_is_mutable(const struct optix_option *option) {
    return !option || !option->owner || !option->owner->frozen;
}

bool optix_starts_with(const char *str, const char *prefix);
bool optix_streq(const char *a, const char *b);
int optix_levenshtein_distance(const char *s1, const char *s2);

void *optix_malloc(size_t size, const optix_allocator *alloc);
void *optix_calloc(size_t count, size_t size, const optix_allocator *alloc);
void *optix_realloc(void *ptr, size_t old_size, size_t new_size,
                    const optix_allocator *alloc);
char *optix_strdup(const char *str, const optix_allocator *alloc);
char *optix_strndup(const char *str, size_t n, const optix_allocator *alloc);
void optix_free_internal(void *ptr, const optix_allocator *alloc);
const optix_allocator *optix_resolve_allocator(const optix_allocator *alloc);
bool optix_allocators_equal(const optix_allocator *a, const optix_allocator *b);

const char *optix_error_string(optix_error_code code);
void optix_set_error(struct optix_result *result, optix_error_code code,
                     const char *message, const optix_allocator *alloc);

struct optix *optix_new_with_allocator(const char *prog,
                                       const char *description,
                                       const optix_allocator *alloc);

struct optix_result *optix_result_new(struct optix *parser);
optix_value *optix_result_find(struct optix_result *result, const char *key);
optix_value *optix_result_get_or_create(struct optix_result *result,
                                        const char *key);
int optix_result_reserve(struct optix_result *result, size_t extra);
int optix_value_copy(optix_value *dst, const optix_value *src,
                     const optix_allocator *alloc);
void optix_free_result(struct optix_result *result);

struct optix_option *optix_find_option_short(struct optix *parser,
                                             char short_name);
struct optix_option *optix_find_option_long(struct optix *parser,
                                            const char *long_name);

int optix_action_perform(struct optix_option *opt, const char *value,
                         struct optix_result *result);

int optix_load_env(struct optix *parser, struct optix_result *result);
optix_error_code optix_load_response_file(struct optix *parser,
                                          const char *filename, int *out_argc,
                                          const char ***out_argv);
void optix_free_response_file(struct optix *parser, int argc,
                              const char **argv);

struct optix_command *optix_find_command(struct optix *parser,
                                         const char *name);

int optix_mutex_check(struct optix_mutex *mutex, struct optix_result *result,
                      const char **conflict_name);

void optix_set_validator_context(struct optix_option *opt);
struct optix_option *optix_get_validator_context(void);

#ifdef __cplusplus
}
#endif

#endif /* OPTIX_INTERNAL_H */
