---
title: "Colored Output"
description: "Colored terminal output support for help and error messages"
---

# Colored Output

optix supports colored terminal output for help messages and error diagnostics.

## Enabling Color

```c
#include <optix/optix.h>

// Enable colored output globally
optix_color_enable(true);

// Disable it (e.g., for piped output)
optix_color_enable(false);
```

Color output is enabled by default when the output stream is a TTY.

## Available Colors

| Color | Constant | Description |
|-------|----------|-------------|
| Red | `OPTIX_COLOR_RED` | Error messages |
| Green | `OPTIX_COLOR_GREEN` | Success indicators |
| Yellow | `OPTIX_COLOR_YELLOW` | Warnings |
| Blue | `OPTIX_COLOR_BLUE` | Information |
| Magenta | `OPTIX_COLOR_MAGENTA` | Highlights |
| Cyan | `OPTIX_COLOR_CYAN` | Secondary text |
| Bold | `OPTIX_COLOR_BOLD` | Bold emphasis |
| Default | `OPTIX_COLOR_DEFAULT` | Reset to default |

## Printing Colored Text

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    optix_color_enable(true);

    optix_print_colored(stderr, "Error: ", OPTIX_COLOR_RED);
    optix_print_colored(stderr, "file not found\n", OPTIX_COLOR_DEFAULT);

    optix_print_colored(stdout, "Warning: ", OPTIX_COLOR_YELLOW);
    optix_print_colored(stdout, "deprecated option\n", OPTIX_COLOR_DEFAULT);

    return 0;
}
```

## Getting ANSI Codes Directly

```c
const char *code = optix_color_code(OPTIX_COLOR_RED);
printf("%sRed text%s\n", code, optix_color_code(OPTIX_COLOR_DEFAULT));
```

Returns an empty string when color is disabled or for `OPTIX_COLOR_DEFAULT`.

## TTY Detection

`optix_print_colored()` automatically checks if the output stream is a TTY. When output is piped or redirected to a file, escape sequences are suppressed automatically. You can also explicitly disable color with `optix_color_enable(false)`.
