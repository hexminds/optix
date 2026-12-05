---
title: Getting Started
description: Get up and running with optix in minutes
---

# Getting Started

Welcome to **optix**, a production-quality C/C++ argument parsing library for modern applications.

## What is optix?

optix provides a clean, intuitive API for parsing command-line arguments in C and C++ programs. It handles:

- **Positional arguments** - Required and optional values
- **Options/Flags** - Named switches with short and long forms
- **Subcommands** - Nested command structures like `git commit`
- **Type validation** - Automatic type checking and conversion
- **Help generation** - Beautiful, customizable help text
- **Shell completion** - Bash, Zsh, and Fish support

## Quick Example

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "A sample application");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Enable verbose output", "verbose");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Input file", "input");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (optix_get_bool(result, "verbose")) {
        printf("Verbose mode enabled\n");
    }

    printf("Input: %s\n", optix_get_string(result, "input"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Next Steps

- [Complete Usage Guide](./usage-guide) - Every feature with a working example
- [Installation](./installation) - Add optix to your project
- [Quick Start](./quick-start) - Build your first CLI in 5 minutes
- [Parser](./parser) - Deep dive into parser configuration
