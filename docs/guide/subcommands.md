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

## Command position

A subcommand is recognized only at the **first non-option token** of its
parent. Global options and their values may precede it:

```bash
prog commit -m "message"   # commit is the command
prog -v commit -m "msg"    # -v is a global option, commit is the command
prog -o out commit         # -o consumes out, commit is still the command
prog a commit              # commit is a positional value, not a command
prog a -- commit           # -- forces positional parsing
```

Once a positional value has been consumed, later command names are ordinary
values. Put the command first in help output and examples.

### How common CLIs place subcommands

The first-non-option rule was chosen after measuring widely used tools. They
all treat the first non-option token as the command, and most of them reject an
unknown command instead of searching later tokens.

| Tool | Placement rule | Evidence |
| --- | --- | --- |
| git 2.56.1 | first non-option | `git -C . status` runs; `git foo status` reports `'foo' is not a git command` |
| npm 12.2.3 | first non-option | `npm notacommand install` reports `Unknown command` |
| cargo 1.99.1 | first non-option | `cargo -q build` runs; `cargo foo build` reports `no such command` |
| go 1.23.4 | first non-option | `go -C . version` runs; `go foo build` reports `unknown command` |
| Docker | first non-option (documented) | usage is `docker [OPTIONS] COMMAND` |
| kubectl | first non-option (documented) | usage is `kubectl [command] [TYPE] [NAME] [flags]` |
| Python argparse | registration position | with a positional registered before the subparser, `prog a commit x` works but `prog commit x` is misparsed |

The CLI tools treat the first operand as the command and stop looking when it
does not match. argparse is the exception, but it is still position-based
rather than "a command name anywhere before `--`".

### Why optix uses the first non-option token

- It matches the documented shape `prog [OPTIONS] COMMAND [ARGS...]` and the
  behavior of the tools above.
- Global options work before the command without special cases; a value-taking
  option consumes its own value before the command check runs.
- Token position stays meaningful: once a value has been consumed, a later word
  is data, not a command. A file named `commit` is only ambiguous when it is
  the first non-option token; use `--` in that case.
- optix never reorders `argv`, so the child parser receives the command name as
  its own `argv[0]` and the remaining tokens in order.

### Interaction with other tokens

- `--` disables command recognition: `prog a -- commit` stores `commit` as a
  value.
- A response file is expanded wherever `@file` appears before `--`, including
  after positional values. Tokens inside a response file never dispatch a
  subcommand.
- A command ends the parent parse: the remaining tokens, including option-like
  words, are parsed by the child. Parent options must come before the command.
- An unknown first non-option token is not a dedicated "unknown command"
  diagnostic. It falls through to the positional slots; if no slot can take
  it, the error is `OPTIX_ERROR_UNEXPECTED_ARGUMENT`.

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
