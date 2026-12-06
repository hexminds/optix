---
title: "Commands API"
description: "Subcommand support for multi-command CLI applications."
---

# Commands API

Subcommand support for multi-command CLI applications.

## Functions

### `optix_add_command`

```c
struct optix_command *optix_add_command(struct optix *parser,
                                              const char *name,
                                              const char *help,
                                              optix_callback_fn callback);
```

Add a subcommand with its own parser.

**Parameters:**
- `name` — Subcommand name as it appears on the command line
- `help` — Help text for this subcommand
- `callback` — Function called after this subcommand parses successfully; not
  called when the subparse fails

**Returns:** Command pointer, or NULL on failure.

### `optix_command_get_parser`

```c
struct optix *optix_command_get_parser(struct optix_command *command);
```

Get the subcommand's parser for adding its own options.

## Example

```c
#include <optix/optix.h>
#include <stdio.h>

void init_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    printf("Initializing project...\n");
    bool force = optix_get_bool(result, "force");
    if (force) printf("Forced initialization\n");
}

void build_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    const char *target = optix_get_string(result, "target");
    printf("Building target: %s\n", target ? target : "default");
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("mytool", "Build tool");

    /* Add init subcommand */
    struct optix_command *init_cmd = optix_add_command(
        parser, "init", "Initialize project", init_callback);
    struct optix *init_parser = optix_command_get_parser(init_cmd);
    optix_add_option(init_parser, 'f', "force", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Force init", "force");

    /* Add build subcommand */
    struct optix_command *build_cmd = optix_add_command(
        parser, "build", "Build project", build_callback);
    struct optix *build_parser = optix_command_get_parser(build_cmd);
    optix_add_option(build_parser, 't', "target", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Build target", "target");

    /* Parse and execute */
    struct optix_result *result = optix_parse(parser, argc, argv);
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

Usage:

```bash
mytool init --force
mytool build --target release
```

## Notes

- Each subcommand has its own isolated parser
- Options are not shared between subcommands and the parent
- The subcommand's callback receives the parent parse result
- The callback runs only after the subcommand's own arguments parse
  successfully; a failed subparse returns its error through the result without
  invoking the callback
- Subcommands can have their own subcommands (nested)
