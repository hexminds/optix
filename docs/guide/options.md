---
title: Options
description: Configuring command-line options and flags
---

# Options

Options are named flags that modify program behavior. They can be boolean switches or accept values.

## Option Types

### Boolean Flags

Flags that don't take a value:

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Enable verbose output", NULL);

// Usage: prog -v or prog --verbose
```

### Value Options

Options that accept a value:

```c
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "FILE");

// Usage: prog -o file.txt or prog --output file.txt
```

### Multiple Values

Options that accept multiple values:

```c
optix_add_option(parser, 'I', "include", OPTIX_NARGS_STAR,
                    OPTIX_TYPE_STRING, "Include paths", "PATH");

// Usage: prog -I path1 -I path2 -I path3
```

## Option Syntax

### Short Options

Single-character options prefixed with `-`:

```bash
prog -v
prog -o file.txt
prog -v -o file.txt
prog -vo file.txt  # -v flag, -o takes file.txt
prog -vofile.txt   # same
```

### Long Options

Multi-character options prefixed with `--`:

```bash
prog --verbose
prog --output file.txt
prog --verbose --output file.txt
```

### Mixed Usage

```bash
prog -v --output file.txt
prog --verbose -o file.txt
```

## Option Configuration

### Complete Example

```c
optix_add_option(
    parser,
    'o',           // short_name ('\0' for none)
    "output",      // long_name (NULL for none)
    OPTIX_NARGS_1,  // nargs
    OPTIX_TYPE_STRING,  // type
    "Output file path",    // help text
    "FILE"                 // metavar (shown in help)
);
```

### Configuration Table

| Parameter | Description | Example |
|-----------|-------------|---------|
| `short_name` | Single character | `'v'` |
| `long_name` | Long option name | `"verbose"` |
| `nargs` | Number of values | `OPTIX_NARGS_1` |
| `type` | Value type | `OPTIX_TYPE_STRING` |
| `help` | Help description | `"Enable verbose"` |
| `metavar` | Placeholder in help | `"FILE"` |

## Special Options

### Help Option

optix automatically adds `--help` / `-h`:

```c
// Automatic help is added by default
// Users can invoke it with: prog --help
```

### Version Option

Add a version flag:

```c
/* Note: optix_set_version() is not available in the API.
   Use optix_set_prog() to set the program name, or handle version separately. */
```

## Advanced Options

### Default Values

```c
// Set default in the option definition
optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Number of iterations", "N");
// Default is 0 if not specified
```

### Required Options

```c
// Make an option required
struct optix_option *opt = optix_add_option(parser, 'f', "format", OPTIX_NARGS_1,
                             OPTIX_TYPE_STRING, "Output format", "FMT");
optix_option_set_required(opt, true);
```

## Example: Complex Options

```c
#include <optix/optix.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("build", "Build system");

    optix_add_option(parser, 'j', "jobs", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Number of parallel jobs", "N");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output directory", "DIR");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);
    optix_add_option(parser, 'D', "define", OPTIX_NARGS_STAR,
                        OPTIX_TYPE_STRING, "Preprocessor defines", "KEY=VAL");
    optix_add_option(parser, 'I', "include", OPTIX_NARGS_STAR,
                        OPTIX_TYPE_STRING, "Include directories", "DIR");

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

    int jobs = optix_get_int(result, "jobs");
    const char *output = optix_get_string(result, "output");
    int verbose = optix_get_bool(result, "verbose");

    printf("Building with %d jobs to %s\n", jobs, output ? output : ".");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Next Steps

- [Positional](./positional) - Positional argument details
- [Types](./types) - Available data types
- [Actions](./actions) - Custom option behavior
