---
title: Error Handling
description: Handling parsing errors gracefully
---

# Error Handling

optix provides comprehensive error handling for argument parsing.

## Error Types

| Error Code | Description |
|------------|-------------|
| `OPTIX_OK` | Parsing succeeded |
| `OPTIX_ERROR_UNKNOWN` | Unknown error |
| `OPTIX_ERROR_MISSING_ARGUMENT` | Required argument not provided |
| `OPTIX_ERROR_INVALID_VALUE` | Value conversion failed |
| `OPTIX_ERROR_TOO_MANY_ARGUMENTS` | Too many arguments |
| `OPTIX_ERROR_AMBIGUOUS_OPTION` | Ambiguous option |
| `OPTIX_ERROR_CONFLICT` | Conflicting options |
| `OPTIX_ERROR_OUT_OF_MEMORY` | Out of memory |
| `OPTIX_ERROR_INVALID_CONFIG` | Invalid configuration |

## Basic Error Handling

```c
struct optix_result *result = optix_parse(
    parser, argc, argv
);

if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    optix_result_free(result);
    optix_free(parser);
    return 1;
}
```

## Error Messages

### Automatic Error Messages

optix generates descriptive error messages:

```
Error: unrecognized option '--foo'
Error: option '--output' requires an argument
Error: invalid integer value: 'abc'
Error: expected 1 argument, got 2
```

### Custom Error Context

```c
if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    fprintf(stderr, "Run '--help' for usage information\n");
}
```

## Exit Handling

### Help and Version

```c
if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
    /* --help or --version was invoked */
    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

### Programmatic Exit

```c
if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
    int exit_code = optix_result_error_code(result);
    optix_result_free(result);
    optix_free(parser);
    return exit_code;
}
```

## Example: Complete Error Handling

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("server", "HTTP server");

    optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Port number", "PORT");
    optix_add_option(parser, 'H', "host", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Host address", "HOST");

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    /* Handle parse errors */
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        fprintf(stderr, "Try '--help' for more information\n");
        optix_result_free(result);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    /* Handle --help/--version */
    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        int code = optix_result_error_code(result);
        optix_result_free(result);
        optix_free(parser);
        return code;
    }

    /* Validate port range */
    int port = optix_get_int(result, "port");
    if (port < 1 || port > 65535) {
        fprintf(stderr, "Error: Port must be between 1 and 65535\n");
        optix_result_free(result);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    printf("Starting server on %s:%d\n",
           optix_get_string(result, "host"), port);

    optix_result_free(result);
    optix_free(parser);
    return EXIT_SUCCESS;
}
```

## Error Handling Best Practices

1. **Always check for errors** - Never assume parsing succeeded
2. **Provide helpful messages** - Tell users how to fix the issue
3. **Show usage hints** - Point users to `--help`
4. **Validate after parsing** - Check value ranges and constraints
5. **Clean up resources** - Free result and parser on all paths

## Next Steps

- [Memory Management](./memory) - Proper cleanup patterns
- [API: Errors](../api/errors) - Complete API reference
