---
title: "Options & Types"
description: "Demonstrates all option types with custom defaults"
---

# Options & Types

Demonstrates all option types with custom defaults.

## Running

```bash
./options --name Alice --port 8080 --rate 3.14 --color blue
./options                          # Uses defaults
./options --help                   # Show all options
```

## What It Demonstrates

- **STRING** option with default value
- **INT** option with default value
- **UINT** option for unsigned integers
- **FLOAT** and **DOUBLE** options
- **BOOL** option
- **ENUM** option with `optix_option_set_choices()`
- Setting defaults with `optix_option_set_default()`

## Full Code

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("options", "Demonstrate all option types");

    struct optix_option *name_opt = optix_add_option(
        parser, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "User name", "name");
    optix_option_set_default(name_opt, "guest");

    struct optix_option *port_opt = optix_add_option(
        parser, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT,
        "Port number", "port");
    optix_option_set_default(port_opt, "80");

    struct optix_option *rate_opt = optix_add_option(
        parser, 'r', "rate", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT,
        "Rate", "rate");
    optix_option_set_default(rate_opt, "1.0");

    struct optix_option *size_opt = optix_add_option(
        parser, 's', "size", OPTIX_NARGS_1, OPTIX_TYPE_DOUBLE,
        "Size in MB", "size");
    optix_option_set_default(size_opt, "256.0");

    struct optix_option *count_opt = optix_add_option(
        parser, 'c', "count", OPTIX_NARGS_1, OPTIX_TYPE_UINT,
        "Count", "count");
    optix_option_set_default(count_opt, "10");

    struct optix_option *verbose_opt = optix_add_option(
        parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Verbose output", NULL);
    optix_option_set_action(verbose_opt, OPTIX_STORE_TRUE);

    struct optix_option *color_opt = optix_add_option(
        parser, 0, "color", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Color", "color");
    optix_option_set_default(color_opt, "auto");

    const char *argv[] = {"options", "--name", "Alice", "--port", "8080",
                          "--rate", "3.14", "--verbose"};
    struct optix_result *result = optix_parse(parser, 7, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("name:    %s\n", optix_get_string(result, "name"));
    printf("port:    %d\n", optix_get_int(result, "port"));
    printf("rate:    %.2f\n", optix_get_float(result, "rate"));
    printf("verbose: %s\n", optix_get_bool(result, "verbose") ? "yes" : "no");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```
