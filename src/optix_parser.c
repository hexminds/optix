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

static bool option_name_matches(const char *candidate, const char *name,
                                size_t name_len, bool exact) {
    if (!candidate)
        return false;
    size_t candidate_len = strlen(candidate);
    if (exact) {
        return candidate_len == name_len &&
               strncmp(candidate, name, name_len) == 0;
    }
    return candidate_len > name_len &&
           strncmp(candidate, name, name_len) == 0;
}

static int parse_long_option(struct optix *parser, struct optix_result *result,
                             int argc, const char **argv, int *index);
static int parse_short_option(struct optix *parser, struct optix_result *result,
                              int argc, const char **argv, int *index);
static int parse_positional(struct optix *parser, struct optix_result *result,
                            int argc, const char **argv, int *index,
                            size_t *pos);
static int apply_defaults(struct optix *parser, struct optix_result *result);
static int check_required(struct optix *parser, struct optix_result *result);
static int check_mutex_conflicts(struct optix *parser,
                                 struct optix_result *result);

struct optix_result *optix_parse(struct optix *parser, int argc,
                                 const char **argv) {
    if (!parser)
        return NULL;

    struct optix_result *result = optix_result_new(parser);
    if (!result)
        return NULL;

    if (optix_load_env(parser, result) != 0) {
        optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL,
                        parser->allocator);
        return result;
    }

    int i = 1;
    size_t positional_index = 0;

    while (i < argc) {
        const char *arg = argv[i];

        if (optix_streq(arg, "--")) {
            i++;
            while (i < argc) {
                if (parse_positional(parser, result, argc, argv, &i,
                                     &positional_index) != 0) {
                    return result;
                }
            }
            break;
        }

        if (parser->fromfile_prefix_chars &&
            strlen(parser->fromfile_prefix_chars) > 0 &&
            arg[0] == parser->fromfile_prefix_chars[0]) {
            int new_argc = 0;
            const char **new_argv = NULL;
            if (optix_load_response_file(parser, arg + 1, &new_argc,
                                         &new_argv) == 0) {
                int j = 0;
                while (j < new_argc) {
                    const char *rarg = new_argv[j];

                    if (optix_streq(rarg, "--")) {
                        j++;
                        while (j < new_argc) {
                            if (parse_positional(parser, result, new_argc,
                                                 new_argv, &j,
                                                 &positional_index) != 0) {
                                optix_free_response_file(parser, new_argc,
                                                         new_argv);
                                return result;
                            }
                        }
                        break;
                    }

                    if (rarg[0] == '-' && rarg[1] == '-') {
                        if (parse_long_option(parser, result, new_argc,
                                              new_argv, &j) != 0) {
                            optix_free_response_file(parser, new_argc,
                                                     new_argv);
                            return result;
                        }
                    } else if (rarg[0] == '-' && strlen(rarg) > 1) {
                        if (parse_short_option(parser, result, new_argc,
                                               new_argv, &j) != 0) {
                            optix_free_response_file(parser, new_argc,
                                                     new_argv);
                            return result;
                        }
                    } else {
                        if (parse_positional(parser, result, new_argc, new_argv,
                                             &j, &positional_index) != 0) {
                            optix_free_response_file(parser, new_argc,
                                                     new_argv);
                            return result;
                        }
                    }
                }
                optix_free_response_file(parser, new_argc, new_argv);
            }
            i++;
            continue;
        }

        if (parser->command_count > 0 && arg[0] != '-') {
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

                const optix_allocator *alloc = parser->allocator;
                /* Copy sub-parser values into main result */
                for (size_t si = 0; si < sub->value_count; si++) {
                    if (!sub->values[si].key)
                        continue;
                    optix_value *sv =
                        optix_result_get_or_create(result, sub->values[si].key);
                    if (!sv ||
                        optix_value_copy(sv, &sub->values[si], alloc) != 0) {
                        optix_set_error(result, OPTIX_ERROR_OUT_OF_MEMORY, NULL,
                                        alloc);
                        optix_free_result(sub);
                        return result;
                    }
                }

                if (sub->error_code != OPTIX_OK) {
                    result->error_code = sub->error_code;
                    optix_free_internal(result->error_message, alloc);
                    result->error_message =
                        optix_strdup(sub->error_message, alloc);
                }

                optix_free_result(sub);

                if (cmd->callback) {
                    cmd->callback(parser, cmd->callback_data);
                }
                return result;
            }
        }

        if (arg[0] == '-' && arg[1] == '-') {
            if (parse_long_option(parser, result, argc, argv, &i) != 0) {
                return result;
            }
            continue;
        }

        if (arg[0] == '-' && strlen(arg) > 1) {
            if (parse_short_option(parser, result, argc, argv, &i) != 0) {
                return result;
            }
            continue;
        }

        if (parse_positional(parser, result, argc, argv, &i,
                             &positional_index) != 0) {
            return result;
        }
    }

    /* A diagnostic from any token blocks execution. Keep the first one. */
    if (result->error_code != OPTIX_OK) {
        return result;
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
        /* ADR-0002: warn but never apply a value for an abbreviated name. */
        char msg[1024];
        size_t pos = 0;
        const char *prog =
            (parser->prog && *parser->prog) ? parser->prog : "optix";
        optix_error_code code;
        int printed_len =
            name_len > (size_t)INT_MAX ? INT_MAX : (int)name_len;

        if (match_count == 1) {
            snprintf(msg, sizeof(msg),
                     "option '--%.*s' is abbreviated; use '--%s'", printed_len,
                     option_str, matches[0]->long_name);
            code = OPTIX_ERROR_ABBREVIATED_OPTION;
        } else {
            int written =
                snprintf(msg, sizeof(msg),
                         "option '--%.*s' is ambiguous; possibilities: ",
                         printed_len, option_str);
            if (written > 0 && (size_t)written < sizeof(msg)) {
                pos = (size_t)written;
            }
            for (size_t k = 0;
                 k < match_count && k < 64 && pos < sizeof(msg) - 1; k++) {
                written =
                    snprintf(msg + pos, sizeof(msg) - pos, "%s'--%s'",
                             k ? ", " : "", matches[k]->long_name);
                if (written < 0 || (size_t)written >= sizeof(msg) - pos) {
                    break;
                }
                pos += (size_t)written;
            }
            code = OPTIX_ERROR_AMBIGUOUS_OPTION;
        }

        fprintf(stderr, "%s: warning: %s\n", prog, msg);
        if (result->error_code == OPTIX_OK) {
            optix_set_error(result, code, msg, parser->allocator);
        }

        /* Consume the value the full option would have consumed, so it is
         * not reinterpreted as a positional argument. */
        int takes_value = 0;
        for (size_t k = 0; k < match_count && k < 64; k++) {
            const struct optix_option *m = matches[k];
            if (!(m->nargs == OPTIX_NARGS_0 ||
                  m->action == OPTIX_STORE_TRUE ||
                  m->action == OPTIX_STORE_FALSE ||
                  m->action == OPTIX_COUNT || m->action == OPTIX_HELP ||
                  m->action == OPTIX_VERSION)) {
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

    if (opt->nargs == OPTIX_NARGS_0 || opt->action == OPTIX_STORE_TRUE ||
        opt->action == OPTIX_STORE_FALSE || opt->action == OPTIX_COUNT ||
        opt->action == OPTIX_HELP || opt->action == OPTIX_VERSION) {
        int ret = optix_action_perform(opt, value, result);
        if (ret == 1 || ret == 2) {
            (*index)++;
            return 0;
        }
        if (ret != 0) {
            return -1;
        }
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

        if (opt->nargs == OPTIX_NARGS_0 || opt->action == OPTIX_STORE_TRUE ||
            opt->action == OPTIX_STORE_FALSE || opt->action == OPTIX_COUNT ||
            opt->action == OPTIX_HELP || opt->action == OPTIX_VERSION) {
            int ret = optix_action_perform(opt, NULL, result);
            if (ret == 1 || ret == 2) {
                (*index)++;
                return 0;
            }
            if (ret != 0) {
                return -1;
            }
        } else {
            if (*p) {
                int ret = optix_action_perform(opt, p, result);
                if (ret != 0) {
                    return -1;
                }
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
                            size_t *pos) {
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
        /* For greedy positionals, collect all remaining non-option args */
        while (*index < argc) {
            const char *a = argv[*index];
            if (a[0] == '-' && strlen(a) > 1) {
                /* Stop at next option */
                break;
            }
            optix_action_perform(opt, argv[*index], result);
            (*index)++;
        }
        if (opt->nargs == OPTIX_NARGS_PLUS) {
            /* Check we got at least one */
            optix_value *val = optix_result_find(result, opt_dest_name(opt));
            if (!val || val->array_count == 0) {
                optix_set_error(result, OPTIX_ERROR_MISSING_ARGUMENT,
                                "at least one argument required",
                                parser->allocator);
                return -1;
            }
        }
        (*pos)++;
        return 0;

    case OPTIX_NARGS_QUESTION:
        if (*index < argc) {
            const char *a = argv[*index];
            if (a[0] == '-' && strlen(a) > 1) {
                /* Next arg is an option, don't consume */
            } else {
                optix_action_perform(opt, argv[*index], result);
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

static int apply_defaults(struct optix *parser, struct optix_result *result) {
    for (size_t i = 0; i < parser->option_count; i++) {
        struct optix_option *opt = &parser->options[i];
        if (!opt->dest)
            continue;

        optix_value *val = optix_result_find(result, opt->dest);
        if (!val || !val->is_set) {
            const char *default_val = NULL;
            if (val && val->string_value) {
                default_val = val->string_value;
            } else if (opt->lazy_default_fn) {
                default_val = opt->lazy_default_fn(opt->lazy_default_data);
            } else {
                default_val = opt->default_value;
            }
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
            const char *default_val = NULL;
            if (val && val->string_value) {
                default_val = val->string_value;
            } else if (opt->lazy_default_fn) {
                default_val = opt->lazy_default_fn(opt->lazy_default_data);
            } else {
                default_val = opt->default_value;
            }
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
