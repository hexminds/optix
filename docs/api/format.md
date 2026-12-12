---
title: "Formatting API"
description: "Help, usage, and version output formatting APIs."
---

# Formatting API

Help output and version information formatting.

## Functions

### `optix_print_help`

```c
void optix_print_help(const struct optix *parser);
```

Print full help information to stdout, including:
- Program name and usage line
- Description
- Option groups with their options
- Epilog

### `optix_print_usage`

```c
void optix_print_usage(const struct optix *parser);
```

Print a single-line usage summary to stdout.

### `optix_print_version`

```c
void optix_print_version(const struct optix *parser);
```

Print version information to stdout.

## Example

```c
struct optix *parser = optix_new("myapp", "My application");
optix_set_epilog(parser, "Examples:\n  myapp -o file.txt input.dat");

/* Add options... */

/* Print help manually */
optix_print_help(parser);
```

Output:

```
usage: myapp [-h] [-o OUTPUT] [-v] input

My application

positional arguments:
  input              Input file

options:
  -h, --help         Show this help message and exit
  -o, --output FILE  Output file
  -v, --verbose      Verbose output

Examples:
  myapp -o file.txt input.dat
```

## Notes

- Output is written to stdout
- Output is formatted to fit within 80 columns
- Unicode characters are correctly aligned using display width calculation
- Help is automatically generated for the `--help` option
- A usage string set with `optix_set_usage()` is not yet used by the formatter; see [Current limitations](../guide/usage-guide.md#_30-current-limitations)
