// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/large_cli.c - Realistic large CLI
 *
 * Demonstrates a realistic CLI application with many options,
 * subcommands, groups, and various features combined.
 *
 * Run:
 *   ./large_cli build --target release --jobs 8
 *   ./large_cli test --filter "unit" --verbose
 *   ./large_cli clean --all
 *   ./large_cli --help
 */

#include <optix/optix.h>
#include <stdio.h>

static void on_build(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    printf("Building...\n");
}

static void on_test(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    printf("Running tests...\n");
}

static void on_clean(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    printf("Cleaning...\n");
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("mybuild", "A build system CLI");
    optix_set_epilog(
        parser, "Use 'mybuild <command> --help' for command-specific help.");

    /* Global options */
    struct optix_group *global =
        optix_add_group(parser, "Global Options", NULL);
    struct optix_option *verbose =
        optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Verbose output", "verbose");
    optix_option_set_action(verbose, OPTIX_COUNT);
    optix_group_add_option(global, verbose);

    struct optix_option *quiet =
        optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Quiet mode", "quiet");
    optix_option_set_action(quiet, OPTIX_STORE_TRUE);
    optix_group_add_option(global, quiet);

    optix_add_option(parser, 0, "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Show version", NULL);

    /* build subcommand */
    struct optix_command *cmd_build =
        optix_add_command(parser, "build", "Build the project", on_build);
    struct optix *sub_build = optix_command_get_parser(cmd_build);

    struct optix_group *build_opts =
        optix_add_group(sub_build, "Build Options", NULL);
    struct optix_option *target =
        optix_add_option(sub_build, 't', "target", OPTIX_NARGS_1,
                         OPTIX_TYPE_ENUM, "Build target", "target");
    const char *targets[] = {"debug", "release", "relwithdebinfo"};
    optix_option_set_choices(target, targets, 3);
    optix_option_set_default(target, "debug");
    optix_group_add_option(build_opts, target);

    struct optix_option *jobs =
        optix_add_option(sub_build, 'j', "jobs", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                         "Parallel jobs", "jobs");
    optix_option_set_default(jobs, "4");
    optix_group_add_option(build_opts, jobs);

    struct optix_option *clean =
        optix_add_option(sub_build, 'c', "clean", OPTIX_NARGS_0,
                         OPTIX_TYPE_NONE, "Clean before build", "clean");
    optix_group_add_option(build_opts, clean);

    /* test subcommand */
    struct optix_command *cmd_test =
        optix_add_command(parser, "test", "Run tests", on_test);
    struct optix *sub_test = optix_command_get_parser(cmd_test);

    struct optix_group *test_opts =
        optix_add_group(sub_test, "Test Options", NULL);
    optix_add_option(sub_test, 'f', "filter", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                     "Test name filter", "filter");
    struct optix_option *test_verbose =
        optix_add_option(sub_test, 'v', "verbose", OPTIX_NARGS_0,
                         OPTIX_TYPE_NONE, "Verbose test output", "verbose");
    optix_option_set_action(test_verbose, OPTIX_COUNT);
    struct optix_option *timeout =
        optix_add_option(sub_test, 'T', "timeout", OPTIX_NARGS_1,
                         OPTIX_TYPE_INT, "Test timeout (seconds)", "timeout");
    optix_option_set_default(timeout, "30");
    optix_group_add_option(test_opts, test_verbose);
    optix_group_add_option(test_opts, timeout);

    /* clean subcommand */
    struct optix_command *cmd_clean =
        optix_add_command(parser, "clean", "Clean build artifacts", on_clean);
    struct optix *sub_clean = optix_command_get_parser(cmd_clean);

    struct optix_option *all =
        optix_add_option(sub_clean, 'a', "all", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Remove everything", "all");
    optix_option_set_action(all, OPTIX_STORE_TRUE);

    struct optix_option *build_dir =
        optix_add_option(sub_clean, 'd', "build-dir", OPTIX_NARGS_1,
                         OPTIX_TYPE_STRING, "Build directory", "build_dir");
    optix_option_set_default(build_dir, "build");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("\nParsed successfully.\n");
    printf("  verbose: %d\n", optix_get_int(result, "verbose"));
    printf("  quiet:   %s\n",
           optix_get_bool(result, "quiet") ? "true" : "false");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
