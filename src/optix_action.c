#include "optix/optix_version.h"
#include "optix_internal.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int action_store(struct optix_option *opt, const char *value,
                        struct optix_result *result);
static int action_store_const(struct optix_option *opt,
                              struct optix_result *result);
static int action_store_true(struct optix_option *opt,
                             struct optix_result *result);
static int action_store_false(struct optix_option *opt,
                              struct optix_result *result);
static int action_append(struct optix_option *opt, const char *value,
                         struct optix_result *result);
static int action_count(struct optix_option *opt, struct optix_result *result);
static int action_help(struct optix_option *opt, struct optix_result *result);
static int action_version(struct optix_option *opt,
                          struct optix_result *result);
static int action_extend(struct optix_option *opt, const char *value,
                         struct optix_result *result);

int optix_action_perform(struct optix_option *opt, const char *value,
                         struct optix_result *result) {
    if (!opt || !result)
        return -1;

    switch (opt->action) {
    case OPTIX_STORE:
        return action_store(opt, value, result);
    case OPTIX_STORE_CONST:
        return action_store_const(opt, result);
    case OPTIX_STORE_TRUE:
        return action_store_true(opt, result);
    case OPTIX_STORE_FALSE:
        return action_store_false(opt, result);
    case OPTIX_APPEND:
        return action_append(opt, value, result);
    case OPTIX_COUNT:
        return action_count(opt, result);
    case OPTIX_HELP:
        return action_help(opt, result);
    case OPTIX_VERSION:
        return action_version(opt, result);
    case OPTIX_EXTEND:
        return action_extend(opt, value, result);
    default:
        return -1;
    }
}

static const char *opt_dest(const struct optix_option *opt) {
    if (opt->dest)
        return opt->dest;
    if (opt->long_name)
        return opt->long_name;
    return "";
}

static int validate_value(struct optix_option *opt, const char *value,
                          struct optix_result *result) {
    const optix_allocator *alloc = result->allocator;

    if (!value)
        return 0;

    if (opt->choices.count > 0) {
        bool found = false;
        for (size_t i = 0; i < opt->choices.count; i++) {
            if (optix_streq(opt->choices.items[i], value)) {
                found = true;
                break;
            }
        }
        if (!found) {
            /* Size the message from the actual choice count and lengths so it
             * is never truncated regardless of how many choices exist. */
            size_t cap = strlen(value) + 64;
            for (size_t i = 0; i < opt->choices.count; i++)
                cap += strlen(opt->choices.items[i]) + 2;
            cap += 2; /* closing ")" plus NUL */

            char *msg = optix_malloc(cap, alloc);
            if (!msg) {
                optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL, alloc);
                return -1;
            }

            size_t pos = (size_t)snprintf(
                msg, cap, "invalid choice '%s' (choose from", value);
            for (size_t i = 0; i < opt->choices.count; i++) {
                pos +=
                    (size_t)snprintf(msg + pos, cap - pos, "%s%s",
                                     i > 0 ? ", " : "", opt->choices.items[i]);
            }
            snprintf(msg + pos, cap - pos, ")");

            optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
            optix_free_internal(msg, alloc);
            return -1;
        }
    }

    if (opt->validator) {
        char error_buf[256] = {0};
        optix_set_validator_context(opt);
        if (!opt->validator(value, error_buf, sizeof(error_buf))) {
            optix_set_validator_context(NULL);
            optix_set_error(result, OPTIX_ERROR_INVALID_VALUE,
                            error_buf[0] ? error_buf : "validation failed",
                            alloc);
            return -1;
        }
        optix_set_validator_context(NULL);
    }

    return 0;
}

static int action_store(struct optix_option *opt, const char *value,
                        struct optix_result *result) {
    if (!opt || !result)
        return -1;
    const optix_allocator *alloc = result->allocator;

    if (validate_value(opt, value, result) != 0) {
        return -1;
    }

    optix_value *sv = optix_result_get_or_create(result, opt_dest(opt));
    if (!sv)
        return -1;

    switch (opt->type) {
    case OPTIX_TYPE_STRING:
    case OPTIX_TYPE_ENUM: {
        char *copy = optix_strdup(value, alloc);
        if (!copy && value) {
            optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL, alloc);
            return -1;
        }
        optix_free_internal(sv->string_value, alloc);
        sv->string_value = copy;
        break;
    }
    case OPTIX_TYPE_INT: {
        if (value) {
            char *end = NULL;
            errno = 0;
            long lv = strtol(value, &end, 10);
            if (errno != 0 || end == value || *end != '\0') {
                char msg[256];
                snprintf(msg, sizeof(msg), "invalid integer value '%s'", value);
                optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
                return -1;
            }
            if (lv < INT_MIN || lv > INT_MAX) {
                char msg[256];
                snprintf(msg, sizeof(msg), "integer value '%s' out of range",
                         value);
                optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
                return -1;
            }
            sv->int_value = (int)lv;
        }
        break;
    }
    case OPTIX_TYPE_UINT: {
        if (value) {
            if (value[0] == '-') {
                char msg[256];
                snprintf(msg, sizeof(msg),
                         "invalid unsigned integer value '%s'", value);
                optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
                return -1;
            }
            char *end = NULL;
            errno = 0;
            unsigned long uv = strtoul(value, &end, 10);
            if (errno != 0 || end == value || *end != '\0') {
                char msg[256];
                snprintf(msg, sizeof(msg),
                         "invalid unsigned integer value '%s'", value);
                optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
                return -1;
            }
            if (uv > UINT_MAX) {
                char msg[256];
                snprintf(msg, sizeof(msg),
                         "unsigned integer value '%s' out of range", value);
                optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
                return -1;
            }
            sv->uint_value = (unsigned int)uv;
        }
        break;
    }
    case OPTIX_TYPE_FLOAT: {
        if (value) {
            char *end = NULL;
            errno = 0;
            double dv = strtod(value, &end);
            if (errno != 0 || end == value || *end != '\0') {
                char msg[256];
                snprintf(msg, sizeof(msg), "invalid float value '%s'", value);
                optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
                return -1;
            }
            sv->float_value = (float)dv;
        }
        break;
    }
    case OPTIX_TYPE_DOUBLE: {
        if (value) {
            char *end = NULL;
            errno = 0;
            double dv = strtod(value, &end);
            if (errno != 0 || end == value || *end != '\0') {
                char msg[256];
                snprintf(msg, sizeof(msg), "invalid double value '%s'", value);
                optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
                return -1;
            }
            sv->double_value = dv;
        }
        break;
    }
    case OPTIX_TYPE_BOOL: {
        bool parsed = true;
        if (value) {
            if (optix_streq(value, "true") || optix_streq(value, "1") ||
                optix_streq(value, "yes") || optix_streq(value, "on")) {
                parsed = true;
            } else if (optix_streq(value, "false") || optix_streq(value, "0") ||
                       optix_streq(value, "no") || optix_streq(value, "off")) {
                parsed = false;
            } else {
                char msg[256];
                snprintf(msg, sizeof(msg), "invalid boolean value '%s'", value);
                optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg, alloc);
                return -1;
            }
        }
        char *copy = optix_strdup(value, alloc);
        if (!copy && value) {
            optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL, alloc);
            return -1;
        }
        sv->bool_value = parsed;
        optix_free_internal(sv->string_value, alloc);
        sv->string_value = copy;
        break;
    }
    default: {
        char *copy = optix_strdup(value, alloc);
        if (!copy && value) {
            optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL, alloc);
            return -1;
        }
        optix_free_internal(sv->string_value, alloc);
        sv->string_value = copy;
        break;
    }
    }

    if (value &&
        (opt->type == OPTIX_TYPE_INT || opt->type == OPTIX_TYPE_UINT ||
         opt->type == OPTIX_TYPE_FLOAT || opt->type == OPTIX_TYPE_DOUBLE ||
         opt->type == OPTIX_TYPE_BOOL)) {
        char *copy = optix_strdup(value, alloc);
        if (!copy) {
            optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL, alloc);
            return -1;
        }
        optix_free_internal(sv->string_value, alloc);
        sv->string_value = copy;
    }

    sv->type = (opt->type == OPTIX_TYPE_NONE) ? OPTIX_TYPE_STRING : opt->type;
    sv->is_set = true;

    if (opt->callback) {
        opt->callback(result->parser, opt->callback_data);
    }

    return 0;
}

static int action_store_const(struct optix_option *opt,
                              struct optix_result *result) {
    return action_store(opt, opt->const_value, result);
}

static int action_store_true(struct optix_option *opt,
                             struct optix_result *result) {
    if (!opt || !result)
        return -1;
    const optix_allocator *alloc = result->allocator;

    optix_value *sv = optix_result_get_or_create(result, opt_dest(opt));
    if (!sv)
        return -1;

    sv->bool_value = true;
    sv->int_value = 1;
    optix_free_internal(sv->string_value, alloc);
    sv->string_value = optix_strdup("true", alloc);
    sv->type = OPTIX_TYPE_BOOL;
    sv->is_set = true;

    if (opt->callback) {
        opt->callback(result->parser, opt->callback_data);
    }
    return 0;
}

static int action_store_false(struct optix_option *opt,
                              struct optix_result *result) {
    if (!opt || !result)
        return -1;
    const optix_allocator *alloc = result->allocator;

    optix_value *sv = optix_result_get_or_create(result, opt_dest(opt));
    if (!sv)
        return -1;

    sv->bool_value = false;
    sv->int_value = 0;
    optix_free_internal(sv->string_value, alloc);
    sv->string_value = optix_strdup("false", alloc);
    sv->type = OPTIX_TYPE_BOOL;
    sv->is_set = true;

    if (opt->callback) {
        opt->callback(result->parser, opt->callback_data);
    }
    return 0;
}

static int action_append(struct optix_option *opt, const char *value,
                         struct optix_result *result) {
    if (!opt || !result)
        return -1;
    const optix_allocator *alloc = result->allocator;

    if (validate_value(opt, value, result) != 0) {
        return -1;
    }

    optix_value *sv = optix_result_get_or_create(result, opt_dest(opt));
    if (!sv)
        return -1;

    if (!value)
        return 0;

    if (!sv->array_values) {
        sv->array_capacity = 4;
        sv->array_values =
            (char **)optix_calloc(sv->array_capacity, sizeof(char *), alloc);
        if (!sv->array_values)
            return -1;
    }

    if (sv->array_count >= sv->array_capacity) {
        size_t new_cap = sv->array_capacity * 2;
        char **new_arr = (char **)optix_realloc(
            sv->array_values, sv->array_capacity * sizeof(char *),
            new_cap * sizeof(char *), alloc);
        if (!new_arr)
            return -1;
        sv->array_values = new_arr;
        sv->array_capacity = new_cap;
    }

    sv->array_values[sv->array_count] = optix_strdup(value, alloc);
    sv->array_count++;
    sv->type = OPTIX_TYPE_STRING;
    sv->is_set = true;

    if (opt->callback) {
        opt->callback(result->parser, opt->callback_data);
    }

    return 0;
}

static int action_count(struct optix_option *opt, struct optix_result *result) {
    if (!opt || !result)
        return -1;

    optix_value *sv = optix_result_get_or_create(result, opt_dest(opt));
    if (!sv)
        return -1;

    sv->int_value++;
    sv->type = OPTIX_TYPE_INT;
    sv->is_set = true;

    if (opt->callback) {
        opt->callback(result->parser, opt->callback_data);
    }

    return 0;
}

/* ADR-0002: an action must never clear an earlier parser diagnostic. */
static int action_help(struct optix_option *opt, struct optix_result *result) {
    (void)opt;
    if (!result || !result->parser)
        return -1;
    return 1;
}

static int action_version(struct optix_option *opt,
                          struct optix_result *result) {
    (void)opt;
    if (!result || !result->parser)
        return -1;
    printf("%s\n", optix_version_string());
    return 2;
}

static int action_extend(struct optix_option *opt, const char *value,
                         struct optix_result *result) {
    return action_append(opt, value, result);
}
