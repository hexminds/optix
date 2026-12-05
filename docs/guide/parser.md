---
title: Parser
description: Configuring and using the optix parser
---

# Parser

The parser is the core object in optix. It manages argument definitions and parsing logic.

## Creating a Parser

```c
struct optix *parser = optix_new("myapp", "My application description");
```

### Parameters

| Parameter | Type | Description |
|-----------|------|-------------|
| `prog` | `const char *` | Program name displayed in help |
| `description` | `const char *` | Short description of the program |

### Memory

The parser allocates memory on the heap. Always free it when done:

```c
optix_free(parser);
```

## Adding Arguments

### Options

```c
// Boolean flag
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Enable verbose mode", NULL);

// String option
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "FILE");

// Integer option
optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Number of iterations", "N");
```

### Positional Arguments

```c
// Required positional
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file path", "INPUT");

// Optional positional
optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                        "Output file (default: stdout)", "OUTPUT");
```

## Parsing

```c
struct optix_result *result = optix_parse(
    parser, argc, argv
);
```

### Return Value

The result object contains:

- **Parsed values** - Access via `optix_get_*()` functions
- **Error information** - Check with `optix_result_error_code()`
- **Exit flag** - Check with `result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN`

### Error Handling

```c
if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Parse error: %s\n", optix_result_error(result));
    optix_result_free(result);
    optix_free(parser);
    return 1;
}

if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
    // --help or --version was invoked
    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Parser Options

### Custom Help Text

```c
optix_set_epilog(parser, "Examples:\n  myapp -v input.txt\n  myapp --count 5");
```

### Version String

```c
/* Note: optix_set_version() is not available in the API.
   Use optix_set_prog() to set the program name, or handle version separately. */
```

### Prefix Character

Change the option prefix from `-` to `/`:

```c
optix_set_prefix_chars(parser, "/");
```

## Example: Complete Parser Setup

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    /* Create parser */
    struct optix *parser = optix_new(
        "converter",
        "File format converter"
    );

    /* Configure parser */
    optix_set_epilog(parser,
        "Examples:\n"
        "  converter input.csv -o output.json\n"
        "  converter --format xml input.txt"
    );

    /* Add options */
    optix_add_option(parser, 'f', "format", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output format", "FMT");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "FILE");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);
    optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Suppress output", NULL);

    /* Add positional */
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Input file", "INPUT");

    /* Parse */
    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    /* Handle results */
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

    /* Use parsed values */
    const char *input = optix_get_string(result, "INPUT");
    const char *format = optix_get_string(result, "format");
    const char *output = optix_get_string(result, "output");
    int verbose = optix_get_bool(result, "verbose");

    printf("Converting %s to %s format\n", input, format ? format : "auto");

    /* Cleanup */
    optix_result_free(result);
    optix_free(parser);

    return 0;
}
```

## Next Steps

- [Arguments](./arguments) - Learn about argument types and options
- [Options](./options) - Deep dive into option configuration
- [API: Parser](../api/parser) - Complete API reference
