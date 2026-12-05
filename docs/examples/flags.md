---
title: "Flags & Switches"
description: "Examples for boolean flags, switches, and counter options."
---

# Flags & Switches

Boolean flags and counter options.

## Boolean Flags

### Store True / Store False

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("app", "Application");

    /* --verbose sets verbose to true */
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Enable verbose output", "verbose");

    /* --no-color sets color to false */
    optix_add_option(parser, 0, "no-color", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Disable colors", "color");

    /* --debug enables debug mode */
    optix_add_option(parser, 'd', "debug", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Debug mode", "debug");

    struct optix_result *result = optix_parse(parser, argc, argv);

    bool verbose = optix_get_bool(result, "verbose");
    bool color = optix_get_bool(result, "color");
    bool debug = optix_get_bool(result, "debug");

    printf("Verbose: %s\n", verbose ? "on" : "off");
    printf("Color: %s\n", color ? "on" : "off");
    printf("Debug: %s\n", debug ? "on" : "off");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

```bash
$ ./app --verbose --no-color
Verbose: on
Color: off
Debug: off
```

## Counter Options

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("app", "Application");

    struct optix_option *verbose_opt = optix_add_option(
        parser, 'v', "verbose", OPTIX_NARGS_0,
        OPTIX_TYPE_NONE, "Verbosity level (repeat for more)", "verbose");
    optix_option_set_action(verbose_opt, OPTIX_COUNT);

    struct optix_result *result = optix_parse(parser, argc, argv);

    int verbosity = optix_get_int(result, "verbose");
    printf("Verbosity level: %d\n", verbosity);

    if (verbosity >= 3) {
        printf("Maximum verbosity\n");
    } else if (verbosity >= 2) {
        printf("High verbosity\n");
    } else if (verbosity >= 1) {
        printf("Normal verbosity\n");
    } else {
        printf("Quiet mode\n");
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

```bash
$ ./app
Verbosity level: 0
Quiet mode

$ ./app -v
Verbosity level: 1
Normal verbosity

$ ./app -vv
Verbosity level: 2
High verbosity

$ ./app -vvv
Verbosity level: 3
Maximum verbosity
```

## Combining Flags

```c
struct optix *parser = optix_new("git", "Version control");

optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose output", "verbose");
optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Quiet mode", "quiet");
optix_add_option(parser, 'n', "dry-run", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Dry run", "dry_run");
optix_add_option(parser, 'f', "force", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Force operation", "force");
```
