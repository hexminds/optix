#include "optix_internal.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#pragma warning(disable : 4996)
#endif

static char *trim_whitespace(char *str) {
    if (!str)
        return NULL;
    while (*str && isspace((unsigned char)*str))
        str++;
    char *end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end))
        *end-- = '\0';
    return str;
}

void optix_set_env_prefix(struct optix *parser, const char *prefix) {
    if (!parser || parser->frozen)
        return;
    const optix_allocator *a = parser->allocator;
    optix_free_internal(parser->env_prefix, a);
    parser->env_prefix = optix_strdup(prefix ? prefix : "", a);
}

void optix_option_set_env(struct optix_option *option, const char *env_var) {
    if (!optix_option_is_mutable(option))
        return;
    const optix_allocator *a = optix_option_allocator(option);
    optix_free_internal(option->env_var, a);
    option->env_var = optix_strdup(env_var, a);
}

int optix_load_env(struct optix *parser, struct optix_result *result) {
    if (!parser || !result)
        return -1;

    const bool has_prefix = parser->env_prefix && parser->env_prefix[0] != '\0';
    const optix_allocator *a = parser->allocator;

    for (size_t i = 0; i < parser->option_count; i++) {
        struct optix_option *opt = &parser->options[i];
        if (!opt->dest)
            continue;

        const char *env_name = opt->env_var;
        char generated_name[256];
        if (!env_name) {
            if (!has_prefix)
                continue;
            snprintf(generated_name, sizeof(generated_name), "%s_%s",
                     parser->env_prefix, opt->dest);
            for (char *p = generated_name; *p; p++) {
                if (*p == '-')
                    *p = '_';
                *p = (char)toupper((unsigned char)*p);
            }
            env_name = generated_name;
        }

        const char *env_val = getenv(env_name);
        if (!env_val)
            continue;

        optix_value *val = optix_result_get_or_create(result, opt->dest);
        if (!val)
            return -1;
        if (val->is_set)
            continue;

        char *copy = optix_strdup(env_val, a);
        if (!copy)
            return -1;
        optix_free_internal(val->string_value, a);
        val->string_value = copy;
        val->is_set = false;
    }

    return 0;
}

static int config_read_line(FILE *fp, char **buffer, size_t *capacity,
                            const optix_allocator *a) {
    size_t length = 0;
    int c;

    while ((c = fgetc(fp)) != EOF && c != '\n') {
        if (length + 1 >= *capacity) {
            size_t new_capacity = *capacity == 0 ? 256 : *capacity * 2;
            char *new_buffer =
                (char *)optix_realloc(*buffer, *capacity, new_capacity, a);
            if (!new_buffer)
                return -1;
            *buffer = new_buffer;
            *capacity = new_capacity;
        }
        (*buffer)[length++] = (char)c;
    }

    if (c == EOF && length == 0)
        return 0;

    if (length + 1 > *capacity) {
        size_t new_capacity = *capacity == 0 ? 256 : *capacity * 2;
        char *new_buffer =
            (char *)optix_realloc(*buffer, *capacity, new_capacity, a);
        if (!new_buffer)
            return -1;
        *buffer = new_buffer;
        *capacity = new_capacity;
    }

    (*buffer)[length] = '\0';
    return 1;
}

optix_error_code optix_load_config(struct optix *parser, const char *filename) {
    if (!parser || !filename || parser->frozen) {
        return OPTIX_ERROR_INVALID_CONFIG;
    }

    const optix_allocator *a = parser->allocator;
    FILE *fp = fopen(filename, "r");
    if (!fp)
        return OPTIX_ERROR_INVALID_CONFIG;

    char *line = NULL;
    size_t line_capacity = 0;
    optix_error_code code = OPTIX_OK;
    int status;

    while ((status = config_read_line(fp, &line, &line_capacity, a)) > 0) {
        char *trimmed = trim_whitespace(line);
        if (*trimmed == '\0' || *trimmed == '#' || *trimmed == '[')
            continue;

        char *eq = strchr(trimmed, '=');
        if (!eq)
            continue;

        *eq = '\0';
        char *key = trim_whitespace(trimmed);
        char *value = trim_whitespace(eq + 1);
        size_t value_len = strlen(value);

        if (value_len >= 2 &&
            ((*value == '"' && value[value_len - 1] == '"') ||
             (*value == '\'' && value[value_len - 1] == '\''))) {
            value++;
            value[value_len - 2] = '\0';
        }

        for (size_t i = 0; i < parser->option_count; i++) {
            struct optix_option *opt = &parser->options[i];
            if ((opt->dest && optix_streq(opt->dest, key)) ||
                (opt->long_name && optix_streq(opt->long_name, key))) {
                optix_free_internal(opt->config_value, a);
                opt->config_value = optix_strdup(value, a);
                break;
            }
        }
    }

    if (status < 0) {
        code = OPTIX_ERROR_OUT_OF_MEMORY;
    }

    optix_free_internal(line, a);
    fclose(fp);
    return code;
}

static int response_add_token(struct optix *parser, char ***argv, size_t *count,
                              size_t *capacity, const char *token,
                              size_t length) {
    const optix_allocator *a = parser->allocator;

    if (*count >= *capacity) {
        size_t new_capacity = *capacity == 0 ? 16 : *capacity * 2;
        char **new_argv =
            (char **)optix_realloc(*argv, *capacity * sizeof(char *),
                                   new_capacity * sizeof(char *), a);
        if (!new_argv)
            return -1;
        *argv = new_argv;
        *capacity = new_capacity;
    }

    char *copy = optix_strndup(token, length, a);
    if (!copy)
        return -1;

    (*argv)[(*count)++] = copy;
    return 0;
}

optix_error_code optix_load_response_file(struct optix *parser,
                                          const char *filename, int *out_argc,
                                          const char ***out_argv) {
    if (!parser || !filename || !out_argc || !out_argv)
        return OPTIX_ERROR_INVALID_CONFIG;

    FILE *fp = fopen(filename, "r");
    if (!fp)
        return OPTIX_ERROR_INVALID_CONFIG;

    const optix_allocator *a = parser->allocator;
    size_t capacity = 16;
    size_t count = 0;
    char **argv = (char **)optix_calloc(capacity, sizeof(char *), a);
    size_t token_capacity = 64;
    size_t token_length = 0;
    char *token = (char *)optix_malloc(token_capacity, a);

    if (!argv || !token) {
        optix_free_internal(token, a);
        optix_free_internal(argv, a);
        fclose(fp);
        return OPTIX_ERROR_OUT_OF_MEMORY;
    }

    bool in_token = false;
    bool in_comment = false;
    int c;

    while ((c = fgetc(fp)) != EOF) {
        if (in_comment) {
            if (c == '\n')
                in_comment = false;
            continue;
        }

        if (isspace((unsigned char)c)) {
            if (in_token) {
                if (response_add_token(parser, &argv, &count, &capacity, token,
                                       token_length) != 0) {
                    goto fail;
                }
                token_length = 0;
                in_token = false;
            }
            continue;
        }

        if (c == '#' && !in_token) {
            in_comment = true;
            continue;
        }

        if (token_length + 1 >= token_capacity) {
            size_t new_capacity = token_capacity * 2;
            char *new_token =
                (char *)optix_realloc(token, token_capacity, new_capacity, a);
            if (!new_token)
                goto fail;
            token = new_token;
            token_capacity = new_capacity;
        }

        token[token_length++] = (char)c;
        in_token = true;
    }

    if (in_token && response_add_token(parser, &argv, &count, &capacity, token,
                                       token_length) != 0) {
        goto fail;
    }

    optix_free_internal(token, a);
    fclose(fp);

    *out_argc = (int)count;
    *out_argv = (const char **)argv;
    return OPTIX_OK;

fail:
    fclose(fp);
    optix_free_internal(token, a);
    for (size_t i = 0; i < count; i++) {
        optix_free_internal(argv[i], a);
    }
    optix_free_internal(argv, a);
    return OPTIX_ERROR_OUT_OF_MEMORY;
}

void optix_free_response_file(struct optix *parser, int argc,
                              const char **argv) {
    if (!argv)
        return;

    const optix_allocator *a = parser ? parser->allocator : NULL;
    for (int i = 0; i < argc; i++) {
        optix_free_internal((void *)argv[i], a);
    }
    optix_free_internal((void *)argv, a);
}
