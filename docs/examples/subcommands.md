---
title: "Subcommands"
description: "Multi-command CLI applications like git or docker."
---

# Subcommands

Multi-command CLI applications like git or docker.

## Complete Example

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

void init_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    bool force = optix_get_bool(result, "force");
    const char *dir = optix_get_string(result, "dir");

    printf("Initializing project");
    if (dir) printf(" in %s", dir);
    printf("...\n");
    if (force) printf("  (forced)\n");
}

void build_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    const char *target = optix_get_string(result, "target");
    bool release = optix_get_bool(result, "release");

    printf("Building project...\n");
    printf("  Target: %s\n", target ? target : "default");
    printf("  Mode: %s\n", release ? "release" : "debug");
}

void deploy_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    const char *env = optix_get_string(result, "env");
    const char *version = optix_get_string(result, "version");

    printf("Deploying...\n");
    printf("  Environment: %s\n", env ? env : "staging");
    printf("  Version: %s\n", version ? version : "latest");
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("mytool", "Project management tool");

    /* init subcommand */
    struct optix_command *init_cmd = optix_add_command(
        parser, "init", "Initialize a new project", init_callback);
    struct optix *init_parser = optix_command_get_parser(init_cmd);
    optix_add_option(init_parser, 'f', "force", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Force initialization", "force");
    optix_add_option(init_parser, 'd', "dir", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Target directory", "dir");

    /* build subcommand */
    struct optix_command *build_cmd = optix_add_command(
        parser, "build", "Build the project", build_callback);
    struct optix *build_parser = optix_command_get_parser(build_cmd);
    optix_add_option(build_parser, 't', "target", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Build target", "target");
    optix_add_option(build_parser, 'r', "release", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Release build", "release");

    /* deploy subcommand */
    struct optix_command *deploy_cmd = optix_add_command(
        parser, "deploy", "Deploy the project", deploy_callback);
    struct optix *deploy_parser = optix_command_get_parser(deploy_cmd);
    optix_add_option(deploy_parser, 'e', "env", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Target environment", "env");
    optix_add_option(deploy_parser, 0, "version", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Version to deploy", "version");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Usage

```bash
$ ./mytool init --force --dir ./src
Initializing project in ./src...
  (forced)

$ ./mytool build --target release --release
Building project...
  Target: release
  Mode: release

$ ./mytool deploy --env production --version 1.2.3
Deploying...
  Environment: production
  Version: 1.2.3
```

## Key Points

- `optix_add_command()` creates a subcommand with its own parser
- `optix_command_get_parser()` returns the subcommand's parser
- Each subcommand can have its own options and positionals
- The callback receives the parent parse result
- Help is automatically generated for all subcommands
