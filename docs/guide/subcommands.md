---
title: Subcommands
description: Creating nested command structures
---

# Subcommands

Subcommands create nested command structures like `git commit` or `npm install`.

## Basic Subcommands

```c
struct optix_command *commit_cmd = optix_add_command(
    parser, "commit", "Record changes to the repository"
);

struct optix_command *push_cmd = optix_add_command(
    parser, "push", "Update remote references"
);
```

## Adding Options to Commands

```c
struct optix_command *commit_cmd = optix_add_command(
    parser, "commit", "Record changes to the repository"
);

optix_add_option(optix_command_get_parser(commit_cmd), 'm', "message", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Commit message", "MSG");
optix_add_option(optix_command_get_parser(commit_cmd), 'a', "all", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Stage all changes", NULL);
```

## Nested Subcommands

```c
struct optix_command *remote_cmd = optix_add_command(
    parser, "remote", "Manage remote repositories"
);

struct optix_command *remote_add = optix_add_command(
    remote_cmd, "add", "Add a new remote"
);

struct optix_command *remote_remove = optix_add_command(
    remote_cmd, "remove", "Remove a remote"
);
```

## Example: Git-like CLI

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("git", "Version control system");

    /* commit command */
    struct optix_command *commit = optix_add_command(
        parser, "commit", "Record changes to the repository"
    );
    optix_add_option(optix_command_get_parser(commit), 'm', "message", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Commit message", "MSG");
    optix_add_option(optix_command_get_parser(commit), 'a', "all", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Stage all changes", NULL);

    /* push command */
    struct optix_command *push = optix_add_command(
        parser, "push", "Update remote references"
    );
    optix_add_option(optix_command_get_parser(push), 'u', "set-upstream", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Set upstream for branch", NULL);

    /* pull command */
    struct optix_command *pull = optix_add_command(
        parser, "pull", "Fetch and integrate changes"
    );

    /* status command */
    struct optix_command *status = optix_add_command(
        parser, "status", "Show working tree status"
    );

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return 0;
    }

    const char *cmd = optix_get_string(result, "__command__");

    if (strcmp(cmd, "commit") == 0) {
        const char *msg = optix_get_string(result, "message");
        int all = optix_get_bool(result, "all");
        printf("Committing%s: %s\n", all ? " all" : "", msg);
    } else if (strcmp(cmd, "push") == 0) {
        printf("Pushing to remote\n");
    } else if (strcmp(cmd, "pull") == 0) {
        printf("Pulling from remote\n");
    } else if (strcmp(cmd, "status") == 0) {
        printf("Showing status\n");
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Help Output

```
Usage: git [OPTIONS] COMMAND [ARGS...]

Version control system

Commands:
  commit    Record changes to the repository
  push      Update remote references
  pull      Fetch and integrate changes
  status    Show working tree status

Options:
  -h, --help      Show this help message
  -V, --version   Show version
```

## Next Steps

- [Help Formatting](./help-formatting) - Customizing help output
- [Error Handling](./error-handling) - Handling errors
- [API: Commands](../api/commands) - Complete API reference
