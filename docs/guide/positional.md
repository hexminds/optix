---
title: Positional Arguments
description: Working with positional arguments
---

# Positional Arguments

Positional arguments are identified by their position on the command line rather than by name.

## Basic Usage

```c
// A required string argument
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file path", "INPUT");

// Usage: prog input.txt
```

## Nargs Configuration

### OPTIX_NARGS_1 - Exactly One

```c
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "INPUT");

// Usage: prog input.txt ✓
// Usage: prog            ✗ (error)
// Usage: prog a b        ✗ (error)
```

### OPTIX_NARGS_0 - Zero or One

```c
optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                        "Output file (default: stdout)", "OUTPUT");

// Usage: prog           ✓ (optional)
// Usage: prog output.txt ✓
// Usage: prog a b        ✗ (error)
```

### OPTIX_NARGS_STAR - Zero or More

```c
optix_add_positional(parser, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                        "Additional files", "FILES");

// Usage: prog              ✓ (empty list)
// Usage: prog file1        ✓
// Usage: prog file1 file2  ✓
// Usage: prog file1 file2 file3 ✓
```

## Position Matters

Positional arguments are matched in the order they are defined:

```c
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Source file", "SOURCE");
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Destination file", "DEST");

// Usage: prog src.txt dest.txt
//   SOURCE = "src.txt"
//   DEST = "dest.txt"
```

## Mixed with Options

Options can appear before, after, or between positional arguments:

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "INPUT");

// All of these work:
// prog -v input.txt
// prog input.txt -v
// prog input.txt --verbose
```

### Greedy positionals

`OPTIX_NARGS_STAR` and `OPTIX_NARGS_PLUS` are greedy: every non-option token
that is not claimed by a subcommand belongs to the slot, and the slot keeps its
order when an option, `--`, or a response file appears between values.

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);
optix_add_positional(parser, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                        "Additional files", "FILES");

// prog a -v b        → FILES = [a, b], verbose
// prog a -- -x       → FILES = [a, -x]
// prog a @args.rsp   → the file is expanded; its tokens join FILES
```

Two rules follow from greedy collection:

- Declare a greedy positional after every fixed positional. Values always go to
  the greedy slot, so a positional registered after it is unreachable.
- A declared subcommand is recognized only at the first non-option token.
  Global options may precede it. After a positional value, a command name such
  as `commit` is an ordinary value: `prog a commit` keeps both as values,
  while `prog commit` dispatches the command. Write `prog a -- commit` to force
  positional parsing.

Tokens inside a response file are values or options; they do not start a
subcommand.

## Example: File Processor

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("processor", "Process files");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);
    optix_add_option(parser, 'f', "force", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Overwrite existing files", NULL);

    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Source file", "SOURCE");
    optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                            "Destination file (default: stdout)", "DEST");

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return 0;
    }

    const char *source = optix_get_string(result, "SOURCE");
    const char *dest = optix_get_string(result, "DEST");
    int verbose = optix_get_bool(result, "verbose");

    if (verbose) {
        fprintf(stderr, "Processing %s\n", source);
    }

    if (dest) {
        printf("Copying %s to %s\n", source, dest);
    } else {
        printf("Output from %s\n", source);
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Next Steps

- [Types](./types) - Available data types
- [Validators](./validators) - Custom validation logic
- [API: Options](../api/options) - Complete API reference
