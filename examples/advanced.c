// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/advanced.c - Callbacks and advanced features
 *
 * Demonstrates option callbacks, store_const, and combining
 * multiple advanced features.
 *
 * Run:
 *   ./advanced --log
 *   ./advanced --log-level debug
 *   ./advanced --config /etc/myapp.conf
 *   ./advanced --dry-run --verbose
 */

#include <optix/optix.h>
#include <stdio.h>

static int log_count = 0;

static void on_log(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    log_count++;
    printf("[callback] Log requested (level %d)\n", log_count);
}

static void on_config_loaded(struct optix *parser, void *data) {
    (void)parser;
    const char *path = (const char *)data;
    printf("[callback] Loading config from: %s\n", path ? path : "(default)");
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("advanced", "Advanced features demo");

    /* Option with callback */
    struct optix_option *log =
        optix_add_option(parser, 'l', "log", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Enable logging", "log");
    optix_option_set_callback(log, on_log, NULL);

    /* store_const action */
    struct optix_option *dry_run =
        optix_add_option(parser, 'n', "dry-run", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Dry run mode", "dry_run");
    optix_option_set_action(dry_run, OPTIX_STORE_CONST);
    optix_option_set_const(dry_run, "yes");

    /* Verbosity count */
    struct optix_option *verbose =
        optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbosity level", "verbose");
    optix_option_set_action(verbose, OPTIX_COUNT);

    /* Config file with callback */
    struct optix_option *config =
        optix_add_option(parser, 'c', "config", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Config file path", "config");
    optix_option_set_callback(config, on_config_loaded, "/etc/myapp.conf");
    optix_option_set_default(config, "/etc/myapp.conf");

    /* Required option */
    struct optix_option *name =
        optix_add_option(parser, 'N', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                         "Application name", "name");
    optix_option_set_required(name, true);

    /* Metavar example */
    struct optix_option *output =
        optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Output path", "output");
    optix_option_set_metavar(output, "DIR/FILE");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("\nParsed values:\n");
    printf("  name:     %s\n", optix_get_string(result, "name"));
    printf("  verbose:  %d\n", optix_get_int(result, "verbose"));
    printf("  dry_run:  %s\n", optix_get_string(result, "dry_run"));
    printf("  config:   %s\n", optix_get_string(result, "config"));
    printf("  output:   %s\n", optix_get_string(result, "output"));
    printf("  log callbacks invoked: %d\n", log_count);

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
