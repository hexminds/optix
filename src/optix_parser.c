// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

#include "optix_internal.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *opt_dest_name(const struct optix_option *opt) {
    if (opt->dest)
        return opt->dest;
    if (opt->long_name)
        return opt->long_name;
    return "";
}

/* Record that a token supplied the option. Defaults, environment values and
 * config-file values do not come through here, so they leave the flag false
 * even though they set a value. */
static void mark_given(struct optix_result *result,
                       const struct optix_option *opt) {
    const char *name = opt_dest_name(opt);
    if (!result || name[0] == '\0')
        return;
    optix_value *val = optix_result_find(result, name);
    if (val)
        val->given = true;
}

static bool option_name_matches(const char *candidate, const char *name,
                                size_t name_len, bool exact) {
    if (!candidate)
        return false;
    size_t candidate_len = strlen(candidate);
    if (exact) {
        return candidate_len == name_len &&
               strncmp(candidate, name, name_len) == 0;
    }
    return candidate_len > name_len && strncmp(candidate, name, name_len) == 0;
}

static int parse_long_option(struct optix *parser, struct optix_result *result,
                             int argc, const char **argv, int *index);
static int parse_short_option(struct optix *parser, struct optix_result *result,
                              int argc, const char **argv, int *index);
static int parse_positional(struct optix *parser, struct optix_result *result,
                            int argc, const char **argv, int *index,
                            size_t *pos, bool positional_only);
static int apply_defaults(struct optix *parser, struct optix_result *result);
static int check_required(struct optix *parser, struct optix_result *result);
static int check_mutex_conflicts(struct optix *parser,
                                 struct optix_result *result);

/* ADR-0005: a token is a short-option cluster only when its first letter names
 * a declared short option. A token that cannot be an option but is entirely a
 * number is a positional value. The declaration lookup is exhaustive and the
 * numeric test consumes the whole token, so the reading is decided by the token
 * itself rather than inferred from what the parser happens to expect. */
/* ADR-0005 helper: is this '-' token a decimal number? strtod() honours
 * LC_NUMERIC, so a host application that switches the locale could make '-1.5'
 * stop parsing as a number here and get misread as an option cluster. Match
 * only the decimal grammar strtod accepts in the "C" locale (digits with an
 * optional fraction and exponent), using ASCII comparisons that stay
 * locale-independent. Hex floats, 'inf' and 'nan' are not numeric positionals.
 */
static bool token_is_decimal_number(const char *token) {
    const char *p = token;
    if (*p == '-')
        p++;

    bool digits_before = false;
    while (*p >= '0' && *p <= '9') {
        digits_before = true;
        p++;
    }

    if (*p == '.') {
        p++;
        bool digits_after = false;
        while (*p >= '0' && *p <= '9') {
            digits_after = true;
            p++;
        }
        if (!digits_before && !digits_after)
            return false;
    } else if (!digits_before) {
        return false;
    }

    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-')
            p++;
        const char *exp = p;
        while (*p >= '0' && *p <= '9')
            p++;
        if (p == exp)
            return false;
    }

    return *p == '\0';
}

static bool token_is_option(struct optix *parser, const char *token) {
    if (!token || token[0] != '-' || token[1] == '\0')
        return false;
    if (token[1] == '-')
        return true;
    if (optix_find_option_short(parser, token[1]) != NULL)
        return true;
    if ((token[1] >= '0' && token[1] <= '9') || token[1] == '.') {
        if (token_is_decimal_number(token))
            return false;
    }
    return true;
}

/* Dispatch one argv token to the long-option, short-option or positional
 * handler. A "--" token ends option scanning and consumes every remaining
 * token as a positional. Returns 0 to keep scanning, 1 once a "--" terminator
 * has been consumed, or -1 on error (the caller must release any response-file
 * buffers and stop). */
static int dispatch_token(struct optix *parser, struct optix_result *result,
                          int argc, const char **argv, int *index,
                          size_t *positional_index, bool *positional_seen) {
    const char *arg = argv[*index];

    if (optix_streq(arg, "--")) {
        (*index)++;
        while (*index < argc) {
            if (parse_positional(parser, result, argc, argv, index,
                                 positional_index, true) != 0) {
                return -1;
            }
        }
        return 1;
    }

    if (arg[0] == '-' && arg[1] == '-') {
        if (parse_long_option(parser, result, argc, argv, index) != 0) {
            return -1;
        }
        return 0;
    }

    if (token_is_option(parser, arg)) {
        if (parse_short_option(parser, result, argc, argv, index) != 0) {
            return -1;
        }
        return 0;
    }

    int before = *index;
    if (parse_positional(parser, result, argc, argv, index, positional_index,
                         false) != 0) {
        return -1;
    }
    if (*index != before) {
        *positional_seen = true;
    }
    return 0;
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

struct optix_result *optix_parse(struct optix *parser, int argc,
                                 const char **argv) {
    if (!parser)
        return NULL;

    struct optix_result *result = optix_result_new(parser);
    if (!result)
        return NULL;

    int i = 1;
    size_t positional_index = 0;
    bool positional_seen = false;

    while (i < argc) {
        const char *arg = argv[i];

        if (parser->fromfile_prefix_chars &&
            strlen(parser->fromfile_prefix_chars) > 0 &&
            arg[0] == parser->fromfile_prefix_chars[0]) {
            int new_argc = 0;
            const char **new_argv = NULL;
            optix_error_code rc =
                optix_load_response_file(parser, arg + 1, &new_argc, &new_argv);
            if (rc != OPTIX_OK) {
                if (rc == OPTIX_ERROR_OUT_OF_MEMORY) {
                    optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL,
                                    result->allocator);
                } else {
                    char msg[512];
                    snprintf(msg, sizeof(msg),
                             "unable to open response file '%s'", arg + 1);
                    optix_set_error(result, OPTIX_ERROR_INVALID_CONFIG, msg,
                                    result->allocator);
                }
                return result;
            }
            {
                int j = 0;
                while (j < new_argc) {
                    int dispatch_rc =
                        dispatch_token(parser, result, new_argc, new_argv, &j,
                                       &positional_index, &positional_seen);
                    if (dispatch_rc < 0) {
                        optix_free_response_file(parser, new_argc, new_argv);
                        return result;
                    }
                    if (dispatch_rc > 0) {
                        break;
                    }
                }
                optix_free_response_file(parser, new_argc, new_argv);
            }
            i++;
            continue;
        }

        if (parser->command_count > 0 && arg[0] != '-' && !positional_seen) {
            struct optix_command *cmd = optix_find_command(parser, arg);
            if (cmd) {
                if (!cmd->parser) {
                    optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL,
                                    parser->allocator);
                    return result;
                }

                /* Parse remaining args through the subparser */
                struct optix_result *sub =
                    optix_parse(cmd->parser, argc - i, argv + i);
                if (!sub) {
                    optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL,
                                    parser->allocator);
                    return result;
                }

                const optix_allocator *alloc = result->allocator;
                const bool transfer_values =
                    optix_allocators_equal(result->allocator, sub->allocator);

                for (size_t si = 0; si < sub->value_count; si++) {
                    optix_value *source = &sub->values[si];
                    if (!source->key)
                        continue;

                    if (transfer_values) {
                        optix_value *dest =
                            optix_result_find(result, source->key);
                        if (!dest) {
                            if (optix_result_reserve(result, 1) != 0) {
                                optix_set_error(result,
                                                OPTIX_ERROR_OUT_OF_MEMORY, NULL,
                                                alloc);
                                optix_free_result(sub);
                                return result;
                            }
                            dest = &result->values[result->value_count++];
                            memset(dest, 0, sizeof(*dest));
                        } else {
                            optix_free_internal(dest->key, alloc);
                            optix_free_internal(dest->string_value, alloc);
                            if (dest->array_values) {
                                for (size_t ai = 0; ai < dest->array_count;
                                     ai++) {
                                    optix_free_internal(dest->array_values[ai],
                                                        alloc);
                                }
                                optix_free_internal(dest->array_values, alloc);
                            }
                        }
                        *dest = *source;
                        memset(source, 0, sizeof(*source));
                        continue;
                    }

                    optix_value *dest =
                        optix_result_get_or_create(result, source->key);
                    if (!dest || optix_value_copy(dest, source, alloc) != 0) {
                        optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL,
                                        alloc);
                        optix_free_result(sub);
                        return result;
                    }
                }

                if (sub->error_code != OPTIX_OK) {
                    result->error_code = sub->error_code;
                    optix_free_internal(result->error_message, alloc);
                    if (transfer_values) {
                        result->error_message = sub->error_message;
                        sub->error_message = NULL;
                    } else {
                        result->error_message =
                            optix_strdup(sub->error_message, alloc);
                    }
                }

                const bool sub_ok = (sub->error_code == OPTIX_OK);
                optix_free_result(sub);

                if (sub_ok && cmd->callback) {
                    cmd->callback(parser, cmd->callback_data);
                }
                return result;
            }
        }

        int rc = dispatch_token(parser, result, argc, argv, &i,
                                &positional_index, &positional_seen);
        if (rc < 0) {
            return result;
        }
        if (rc > 0) {
            break;
        }
    }

    /* A diagnostic from any token blocks execution. Keep the first one. */
    if (result->error_code != OPTIX_OK) {
        return result;
    }

    /* A greedy slot stays current until the scan ends. Enforce the PLUS
     * minimum here because the slot may never have been dispatched. */
    if (positional_index < parser->positional_count) {
        struct optix_option *greedy = &parser->positionals[positional_index];
        if (greedy->nargs == OPTIX_NARGS_PLUS) {
            optix_value *val = optix_result_find(result, opt_dest_name(greedy));
            if (!val || val->array_count == 0) {
                optix_set_error(result, OPTIX_ERROR_MISSING_ARGUMENT,
                                "at least one argument required",
                                parser->allocator);
                return result;
            }
        }
    }

    if (apply_defaults(parser, result) != 0) {
        return result;
    }

    if (check_required(parser, result) != 0) {
        return result;
    }

    if (check_mutex_conflicts(parser, result) != 0) {
        return result;
    }

    result->error_code = OPTIX_OK;
    return result;
}

static int parse_long_option(struct optix *parser, struct optix_result *result,
                             int argc, const char **argv, int *index) {
    const char *arg = argv[*index];
    const char *option_str = arg + 2;

    const char *eq = strchr(option_str, '=');
    size_t name_len = eq ? (size_t)(eq - option_str) : strlen(option_str);

    struct optix_option *opt = NULL;
    struct optix_option *matches[64];
    size_t match_count = 0;

    for (size_t i = 0; i < parser->option_count; i++) {
        const struct optix_option *candidate = &parser->options[i];
        if (!candidate->long_name)
            continue;

        if (option_name_matches(candidate->long_name, option_str, name_len,
                                true)) {
            opt = &parser->options[i];
            match_count = 0;
            break;
        }
        if (option_name_matches(candidate->long_name, option_str, name_len,
                                false)) {
            if (match_count < 64) {
                matches[match_count] = &parser->options[i];
            }
            match_count++;
        }
    }

    if (match_count > 0) {
        /* ADR-0002: warn but never apply a value for an abbreviated name.
         * Size the buffer from the actual match count and name lengths
         * instead of a fixed stack buffer so the message is never truncated. */
        const char *prog =
            (parser->prog && *parser->prog) ? parser->prog : "optix";
        optix_error_code code;
        int printed_len = name_len > (size_t)INT_MAX ? INT_MAX : (int)name_len;

        size_t cap = (size_t)printed_len + 64;
        if (match_count == 1) {
            cap += strlen(matches[0]->long_name);
        } else {
            for (size_t k = 0; k < match_count && k < 64; k++)
                cap += strlen(matches[k]->long_name) + 8;
        }

        char *msg = optix_malloc(cap, parser->allocator);
        if (!msg) {
            optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL,
                            parser->allocator);
            return -1;
        }

        if (match_count == 1) {
            snprintf(msg, cap, "option '--%.*s' is abbreviated; use '--%s'",
                     printed_len, option_str, matches[0]->long_name);
            code = OPTIX_ERROR_ABBREVIATED_OPTION;
        } else {
            size_t pos = (size_t)snprintf(
                msg, cap,
                "option '--%.*s' is ambiguous; possibilities: ", printed_len,
                option_str);
            for (size_t k = 0; k < match_count && k < 64; k++) {
                pos += (size_t)snprintf(msg + pos, cap - pos, "%s'--%s'",
                                        k ? ", " : "", matches[k]->long_name);
            }
            code = OPTIX_ERROR_AMBIGUOUS_OPTION;
        }

        fprintf(stderr, "%s: warning: %s\n", prog, msg);
        if (result->error_code == OPTIX_OK) {
            optix_set_error(result, code, msg, parser->allocator);
        }
        optix_free_internal(msg, parser->allocator);

        /* Consume the value the full option would have consumed, so it is
         * not reinterpreted as a positional argument. */
        int takes_value = 0;
        for (size_t k = 0; k < match_count && k < 64; k++) {
            const struct optix_option *m = matches[k];
            if (!(m->nargs == OPTIX_NARGS_0 || m->action == OPTIX_STORE_TRUE ||
                  m->action == OPTIX_STORE_FALSE || m->action == OPTIX_COUNT ||
                  m->action == OPTIX_HELP || m->action == OPTIX_VERSION)) {
                takes_value = 1;
                break;
            }
        }

        (*index)++;
        if (takes_value && !eq && *index < argc) {
            (*index)++;
        }
        return 0;
    }

    if (!opt) {
        char msg[256];
        int best_distance = -1;
        const char *best_match = NULL;

        for (size_t i = 0; i < parser->option_count; i++) {
            if (!parser->options[i].long_name)
                continue;
            int dist = optix_levenshtein_distance(option_str,
                                                  parser->options[i].long_name);
            if (dist >= 0 && (best_distance < 0 || dist < best_distance)) {
                best_distance = dist;
                best_match = parser->options[i].long_name;
            }
        }

        if (best_match && best_distance <= 3) {
            snprintf(msg, sizeof(msg),
                     "unknown option '%s', did you mean '%s'?", option_str,
                     best_match);
        } else {
            snprintf(msg, sizeof(msg), "unknown option '%s'", option_str);
        }
        optix_set_error(result, OPTIX_ERROR_UNKNOWN, msg, parser->allocator);
        return -1;
    }

    const char *value = eq ? eq + 1 : NULL;

    if (opt->nargs == OPTIX_NARGS_QUESTION) {
        /* Value comes from '=' in this element or not at all; the next argv
         * element is never consumed. */
        int ret = optix_action_perform(opt, value, result);
        if (ret == 1 || ret == 2) {
            (*index)++;
            return 0;
        }
        if (ret != 0) {
            return -1;
        }
        mark_given(result, opt);
        (*index)++;
        return 0;
    }

    if (opt->nargs == OPTIX_NARGS_0 || opt->action == OPTIX_STORE_TRUE ||
        opt->action == OPTIX_STORE_FALSE || opt->action == OPTIX_COUNT ||
        opt->action == OPTIX_HELP || opt->action == OPTIX_VERSION) {
        if (value) {
            char msg[256];
            snprintf(msg, sizeof(msg),
                     "option '--%s' does not take an argument",
                     opt->long_name ? opt->long_name : "");
            optix_set_error(result, OPTIX_ERROR_UNEXPECTED_ARGUMENT, msg,
                            parser->allocator);
            return -1;
        }
        int ret = optix_action_perform(opt, value, result);
        if (ret == 1 || ret == 2) {
            (*index)++;
            return 0;
        }
        if (ret != 0) {
            return -1;
        }
        mark_given(result, opt);
        (*index)++;
    } else {
        if (!value) {
            (*index)++;
            if (*index >= argc) {
                optix_set_error(result, OPTIX_ERROR_MISSING_ARGUMENT,
                                "option requires an argument",
                                parser->allocator);
                return -1;
            }
            value = argv[*index];
        }
        int ret = optix_action_perform(opt, value, result);
        if (ret != 0) {
            return -1;
        }
        mark_given(result, opt);
        (*index)++;
    }

    return 0;
}

static int parse_short_option(struct optix *parser, struct optix_result *result,
                              int argc, const char **argv, int *index) {
    const char *arg = argv[*index];
    const char *p = arg + 1;

    while (*p) {
        char short_name = *p;
        p++;

        struct optix_option *opt = optix_find_option_short(parser, short_name);
        if (!opt) {
            char msg[128];
            snprintf(msg, sizeof(msg), "unknown option '-%c'", short_name);
            optix_set_error(result, OPTIX_ERROR_UNKNOWN, msg,
                            parser->allocator);
            return -1;
        }

        if (opt->nargs == OPTIX_NARGS_QUESTION) {
            /* An optional-argument option leads its word and takes the rest
             * of it; the next argv element is never consumed. Sharing the
             * word with an earlier option letter leaves two valid readings,
             * so it is rejected rather than guessed. */
            if (p - 1 != arg + 1) {
                char msg[160];
                snprintf(msg, sizeof(msg),
                         "optional-argument option '-%c' must be the first "
                         "option letter of its word",
                         short_name);
                optix_set_error(result, OPTIX_ERROR_OPTION_NOT_STANDALONE, msg,
                                parser->allocator);
                return -1;
            }
            const char *value = NULL;
            if (*p != '\0') {
                value = (*p == '=') ? p + 1 : p;
            }
            int ret = optix_action_perform(opt, value, result);
            if (ret == 1 || ret == 2) {
                (*index)++;
                return 0;
            }
            if (ret != 0) {
                return -1;
            }
            mark_given(result, opt);
            (*index)++;
            return 0;
        }

        if (opt->nargs == OPTIX_NARGS_0 || opt->action == OPTIX_STORE_TRUE ||
            opt->action == OPTIX_STORE_FALSE || opt->action == OPTIX_COUNT ||
            opt->action == OPTIX_HELP || opt->action == OPTIX_VERSION) {
            if (*p == '=') {
                char msg[128];
                snprintf(msg, sizeof(msg),
                         "option '-%c' does not take an argument", short_name);
                optix_set_error(result, OPTIX_ERROR_UNEXPECTED_ARGUMENT, msg,
                                parser->allocator);
                return -1;
            }
            int ret = optix_action_perform(opt, NULL, result);
            if (ret == 1 || ret == 2) {
                (*index)++;
                return 0;
            }
            if (ret != 0) {
                return -1;
            }
            mark_given(result, opt);
        } else {
            if (*p) {
                const char *value = (*p == '=') ? p + 1 : p;
                int ret = optix_action_perform(opt, value, result);
                if (ret != 0) {
                    return -1;
                }
                mark_given(result, opt);
                (*index)++;
                return 0;
            } else {
                (*index)++;
                if (*index >= argc) {
                    optix_set_error(result, OPTIX_ERROR_MISSING_ARGUMENT,
                                    "option requires an argument",
                                    parser->allocator);
                    return -1;
                }
                int ret = optix_action_perform(opt, argv[*index], result);
                if (ret != 0) {
                    return -1;
                }
                mark_given(result, opt);
                (*index)++;
                return 0;
            }
        }
    }

    (*index)++;
    return 0;
}

static int parse_positional(struct optix *parser, struct optix_result *result,
                            int argc, const char **argv, int *index,
                            size_t *pos, bool positional_only) {
    if (*pos >= parser->positional_count) {
        optix_set_error(result, OPTIX_ERROR_UNEXPECTED_ARGUMENT,
                        "unexpected positional argument", parser->allocator);
        return -1;
    }

    struct optix_option *opt = &parser->positionals[*pos];
    const char *value = argv[*index];

    switch (opt->nargs) {
    case OPTIX_NARGS_STAR:
    case OPTIX_NARGS_PLUS:
        /* Collect one token per dispatch and keep the cursor on this slot.
         * The top-level loop applies the `--`, response-file, subcommand and
         * option rules to every later token, so an interrupted greedy slot
         * resumes when the next non-option token arrives. */
        optix_action_perform(opt, value, result);
        mark_given(result, opt);
        (*index)++;
        return 0;

    case OPTIX_NARGS_QUESTION:
        if (*index < argc) {
            const char *a = argv[*index];
            if (positional_only || !token_is_option(parser, a)) {
                optix_action_perform(opt, argv[*index], result);
                mark_given(result, opt);
                (*index)++;
            }
        }
        (*pos)++;
        return 0;

    case OPTIX_NARGS_0:
        /* No argument consumed */
        (*pos)++;
        return 0;

    default:
        /* NARGS_1, NARGS_2, NARGS_3, etc. */
        optix_action_perform(opt, value, result);
        mark_given(result, opt);
        if (opt->nargs > 0) {
            (*pos)++;
        }
        (*index)++;
        return 0;
    }
}

static int apply_default_value(struct optix *parser, struct optix_option *opt,
                               const char *value, struct optix_result *result) {
    if (optix_action_perform(opt, value, result) != 0) {
        if (result->error_code == OPTIX_OK) {
            char msg[256];
            snprintf(msg, sizeof(msg), "invalid default value for '%s'",
                     opt_dest_name(opt));
            optix_set_error(result, OPTIX_ERROR_INVALID_VALUE, msg,
                            parser->allocator);
        }
        return -1;
    }
    return 0;
}

static const char *unset_value(struct optix_option *opt,
                               const optix_value *val) {
    if (val && val->string_value)
        return val->string_value;
    return opt->default_value;
}

static int apply_defaults(struct optix *parser, struct optix_result *result) {
    for (size_t i = 0; i < parser->option_count; i++) {
        struct optix_option *opt = &parser->options[i];
        if (!opt->dest)
            continue;

        optix_value *val = optix_result_find(result, opt->dest);
        if (!val || !val->is_set) {
            const char *default_val = unset_value(opt, val);
            if (default_val &&
                apply_default_value(parser, opt, default_val, result) != 0) {
                return -1;
            }
        }
    }

    for (size_t i = 0; i < parser->positional_count; i++) {
        struct optix_option *opt = &parser->positionals[i];
        if (!opt->dest)
            continue;

        optix_value *val = optix_result_find(result, opt->dest);
        if (!val || !val->is_set) {
            const char *default_val = unset_value(opt, val);
            if (default_val &&
                apply_default_value(parser, opt, default_val, result) != 0) {
                return -1;
            }
        }
    }

    return 0;
}

static int check_required(struct optix *parser, struct optix_result *result) {
    for (size_t i = 0; i < parser->option_count; i++) {
        struct optix_option *opt = &parser->options[i];
        if (!opt->required || !opt->dest)
            continue;

        optix_value *val = optix_result_find(result, opt->dest);
        if (!val || !val->is_set) {
            char msg[256];
            snprintf(msg, sizeof(msg), "option '%s' is required",
                     opt->long_name ? opt->long_name : "");
            optix_set_error(result, OPTIX_ERROR_MISSING_ARGUMENT, msg,
                            parser->allocator);
            return -1;
        }
    }

    for (size_t i = 0; i < parser->positional_count; i++) {
        struct optix_option *opt = &parser->positionals[i];
        if (!opt->required || !opt->dest)
            continue;

        optix_value *val = optix_result_find(result, opt->dest);
        if (!val || !val->is_set) {
            char msg[256];
            snprintf(msg, sizeof(msg), "positional argument '%s' is required",
                     opt->dest ? opt->dest : "");
            optix_set_error(result, OPTIX_ERROR_MISSING_ARGUMENT, msg,
                            parser->allocator);
            return -1;
        }
    }

    return 0;
}

static int check_mutex_conflicts(struct optix *parser,
                                 struct optix_result *result) {
    for (size_t i = 0; i < parser->mutex_count; i++) {
        struct optix_mutex *mutex = &parser->mutexes[i];
        const char *conflict_name = NULL;

        if (optix_mutex_check(mutex, result, &conflict_name) != 0) {
            optix_set_error(result, OPTIX_ERROR_CONFLICT,
                            "conflicting options in mutually exclusive group",
                            parser->allocator);
            return -1;
        }
    }

    return 0;
}
