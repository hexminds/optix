---
title: "Color API Reference"
description: "Colored terminal output support for help and error messages."
---

# Color API Reference

Colored terminal output support for help and error messages.

## Functions

### `optix_color_enable`

```c
void optix_color_enable(bool enable);
```

Enable or disable colored output globally.

### `optix_color_enabled`

```c
bool optix_color_enabled(void);
```

Check if colored output is currently enabled.

### `optix_color_code`

```c
const char *optix_color_code(optix_color color);
```

Get the ANSI escape sequence for a color. Returns an empty string if color is disabled or for `OPTIX_COLOR_DEFAULT`.

### `optix_print_colored`

```c
void optix_print_colored(FILE *fp, const char *text, optix_color color);
```

Print colored text to a FILE stream. Automatically suppresses escape sequences when output is not a TTY.

## Enumerations

### `optix_color`

| Value | Description |
|-------|-------------|
| `OPTIX_COLOR_DEFAULT` | Reset to default |
| `OPTIX_COLOR_RED` | Red text |
| `OPTIX_COLOR_GREEN` | Green text |
| `OPTIX_COLOR_YELLOW` | Yellow text |
| `OPTIX_COLOR_BLUE` | Blue text |
| `OPTIX_COLOR_MAGENTA` | Magenta text |
| `OPTIX_COLOR_CYAN` | Cyan text |
| `OPTIX_COLOR_BOLD` | Bold text |
