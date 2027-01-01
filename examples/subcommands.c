// Copyright (c) 2026 Hexminds Technology Co., Ltd.
// SPDX-License-Identifier: Apache-2.0

/*
 * examples/subcommands.c - Git-like CLI with subcommands
 *
 * Demonstrates adding subcommands like "git commit" and "git push",
 * each with their own parser, options, and callbacks.
 *
 * Run:
 *   ./subcommands commit -m "initial commit"
 *   ./subcommands push --force
 *   ./subcommands status
 */

#include <optix/optix.h>
#include <stdio.h>

static int commit_count = 0;

static void on_commit(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    commit_count++;
}

static void on_push(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    printf("Pushing to remote...\n");
}

static void on_status(struct optix *parser, void *data) {
    (void)parser;
    (void)data;
    printf("Repository status: clean\n");
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("vcs", "A simple version control system");

    /* Subcommand: commit */
    struct optix_command *cmd_commit = optix_add_command(
        parser, "commit", "Record changes to the repository", on_commit);
    struct optix *sub_commit = optix_command_get_parser(cmd_commit);
    optix_add_option(sub_commit, 'm', "message", OPTIX_NARGS_1,
                     OPTIX_TYPE_STRING, "Commit message", "message");
    optix_add_option(sub_commit, 'a', "all", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Stage all changes", "all");

    /* Subcommand: push */
    struct optix_command *cmd_push =
        optix_add_command(parser, "push", "Update remote refs", on_push);
    struct optix *sub_push = optix_command_get_parser(cmd_push);
    struct optix_option *force =
        optix_add_option(sub_push, 'f', "force", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                         "Force push", "force");
    optix_option_set_action(force, OPTIX_STORE_TRUE);
    optix_add_option(sub_push, 'u', "set-upstream", OPTIX_NARGS_1,
                     OPTIX_TYPE_STRING, "Set upstream branch", "upstream");

    /* Subcommand: status */
    struct optix_command *cmd_status = optix_add_command(
        parser, "status", "Show working tree status", on_status);

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("Commits performed: %d\n", commit_count);
    if (optix_get_string(result, "message")) {
        printf("Last commit message: %s\n",
               optix_get_string(result, "message"));
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
