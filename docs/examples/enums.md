---
title: "Enums"
description: "Demonstrates `OPTIX_TYPE_ENUM` with `optix_option_set_choices()` to restrict values to a predefined set"
---

# Enums

Demonstrates using `OPTIX_TYPE_ENUM` with `optix_option_set_choices()` to restrict option values to a predefined set.

## Running

```bash
./enums --color red
./enums --color blue
./enums --color yellow   # Error: invalid choice
./enums                  # Uses default "auto"
```

## What It Demonstrates

- Enum choices with `optix_option_set_choices()`
- Default values for enums
- Multiple enum options (color, log level)
- Error messages for invalid choices

## Full Code

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("enums", "Demonstrate enum options");

    struct optix_option *color_opt = optix_add_option(
        parser, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Color", "color");
    optix_option_set_default(color_opt, "auto");
    const char *colors[] = {"red", "green", "blue", "auto"};
    optix_option_set_choices(color_opt, colors, 4);

    struct optix_option *level_opt = optix_add_option(
        parser, 'l', "level", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Log level", "level");
    optix_option_set_default(level_opt, "info");
    const char *levels[] = {"debug", "info", "warn", "error"};
    optix_option_set_choices(level_opt, levels, 4);

    const char *argv[] = {"enums", "--color", "red", "--level", "debug"};
    struct optix_result *result = optix_parse(parser, 5, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("color: %s\n", optix_get_string(result, "color"));
    printf("level: %s\n", optix_get_string(result, "level"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```
