---
title: Quick Start
description: Build your first CLI application in 5 minutes
---

# Quick Start

This guide walks you through building a complete CLI application with optix in under 5 minutes.

## Step 1: Create the Project

```bash
mkdir mycli && cd mycli
mkdir -p include/optix src
```

## Step 2: Add optix

Copy `optix.h` to `include/optix/` and `optix.c` to `src/`.

## Step 3: Write Your Application

Create `main.c`:

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, const char **argv) {
    /* Create a parser */
    struct optix *parser = optix_new(
        "greeter",
        "A friendly greeting application"
    );

    /* Add options */
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Enable verbose output", NULL);
    optix_add_option(parser, 'u', "uppercase", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Uppercase the greeting", NULL);
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Number of greetings", "N");

    /* Add positional arguments */
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Name of the person to greet", "name");
    optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                            "Optional greeting word", "greeting");

    /* Parse arguments */
    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    /* Handle errors */
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    /* Handle --help and --version automatically */
    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return EXIT_SUCCESS;
    }

    /* Extract arguments */
    const char *name = optix_get_string(result, "name");
    const char *greeting = optix_get_string(result, "greeting");
    int count = optix_get_int(result, "count");
    int verbose = optix_get_bool(result, "verbose");
    int uppercase = optix_get_bool(result, "uppercase");

    /* Default values */
    if (!greeting) greeting = "Hello";
    if (count <= 0) count = 1;

    /* Execute */
    if (verbose) {
        printf("Greeting '%s' %d time(s) to '%s'\n", greeting, count, name);
    }

    for (int i = 0; i < count; i++) {
        if (uppercase) {
            printf("%s, %s!\n", greeting, name);
        } else {
            printf("%s, %s!\n", greeting, name);
        }
    }

    /* Cleanup */
    optix_result_free(result);
    optix_free(parser);

    return EXIT_SUCCESS;
}
```

## Step 4: Compile and Run

```bash
gcc -o greeter main.c src/optix.c -Iinclude
```

## Step 5: Test It

```bash
# Basic usage
./greeter World
# Output: Hello, World!

# With options
./greeter -v -u -n 3 Alice
# Output: Greeting 'Hello' 3 time(s) to 'Alice'
#         HELLO, ALICE!
#         HELLO, ALICE!
#         HELLO, ALICE!

# Custom greeting
./greeter Bob "Hey there"
# Output: Hey there, Bob!

# Help
./greeter --help
# Usage: greeter [OPTIONS] NAME [GREETING]
#
# A friendly greeting application
#
# Options:
#   -v, --verbose     Enable verbose output
#   -u, --uppercase   Uppercase the greeting
#   -n, --count N     Number of greetings
#   -h, --help        Show this help message
#   -V, --version     Show version
```

## What Just Happened?

1. **`optix_new()`** - Created a parser with program name and description
2. **`optix_add_option()`** - Added command-line flags
3. **`optix_add_positional()`** - Added required positional arguments
4. **`optix_parse()`** - Parsed the command-line arguments
5. **`optix_get_*()`** - Extracted typed values from the result
6. **`optix_result_free()`** - Cleaned up the result
7. **`optix_free()`** - Cleaned up the parser

## Next Steps

- [Parser](./parser) - Deep dive into parser options
- [Arguments](./arguments) - Learn about argument types
- [Options](./options) - Explore all option features
