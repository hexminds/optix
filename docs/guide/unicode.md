---
title: "Unicode Support"
description: "UTF-8 and Unicode support for arguments, help text, and values."
---

# Unicode Support

optix provides full UTF-8 support for argument names, descriptions, help text, and values.

## Overview

All strings in optix are expected to be UTF-8 encoded. The library correctly handles:

- Multi-byte UTF-8 characters in option names and descriptions
- Wide characters (CJK) for proper alignment in help output
- Zero-width characters that don't contribute to display width

## Display Width Calculation

The `optix_utf8_strlen` function calculates the display width of a UTF-8 string in terminal columns:

```c
#include <optix/optix.h>

size_t width = optix_utf8_strlen("Hello, 世界");
/* Returns 14 (5 ASCII + 1 comma + 1 space + 4 CJK columns) */
```

### How It Works

- ASCII characters count as 1 column
- CJK (Chinese, Japanese, Korean) characters count as 2 columns
- Combining characters (accents, diacritics) count as 0 columns
- Zero-width characters count as 0 columns

## Unicode in Help Text

```c
struct optix *parser = optix_new("unicode-app", "支持Unicode的应用程序");

optix_add_option(parser, 'n', "name", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "你的名字", "name");
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "输出文件", "output");

optix_print_help(parser);
```

Output:

```
usage: unicode-app [-h] [-n NAME] [-o OUTPUT]

支持Unicode的应用程序

options:
  -n, --name NAME    你的名字
  -o, --output OUTPUT 输出文件
```

## Unicode in Values

optix preserves UTF-8 values exactly as provided:

```c
struct optix *parser = optix_new("test", NULL);
optix_add_option(parser, 'n', "name", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, NULL, "name");

const char *argv[] = {"test", "--name", "José García"};
struct optix_result *result = optix_parse(parser, 3, argv);

const char *name = optix_get_string(result, "name");
/* name points to "José García" — UTF-8 preserved */
```

## Cross-Platform Notes

### Windows

On Windows, optix uses UTF-8 throughout. For proper display in Windows Terminal, ensure:

- The application is built with UTF-8 support
- The terminal uses a UTF-8 codepage (`chcp 65001`)

### macOS/Linux

These platforms natively support UTF-8. No special configuration is needed.

## String Validation

optix does not validate UTF-8 encoding of input strings. If you need to validate UTF-8, use a third-party library or implement your own validation before passing strings to the parser.
