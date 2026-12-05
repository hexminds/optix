---
title: "Errors API"
description: "Error handling and error string utilities."
---

# Errors API

Error handling and error string utilities.

## Error Codes

```c
typedef enum optix_error_code {
    OPTIX_OK = 0,
    OPTIX_ERROR_UNKNOWN,
    OPTIX_ERROR_MISSING_ARGUMENT,
    OPTIX_ERROR_UNEXPECTED_ARGUMENT,
    OPTIX_ERROR_INVALID_VALUE,
    OPTIX_ERROR_TOO_MANY_ARGUMENTS,
    OPTIX_ERROR_AMBIGUOUS_OPTION,
    OPTIX_ERROR_CONFLICT,
    OPTIX_ERROR_OUT_OF_MEMORY,
    OPTIX_ERROR_INVALID_CONFIG
} optix_error_code;
```

## Functions

### `optix_error_string`

```c
const char *optix_error_string(optix_error_code code);
```

Convert an error code to a human-readable string.

**Returns:** Static string. Must not be freed.

### `optix_result_error`

```c
const char *optix_result_error(const struct optix_result *result);
```

Get the detailed error message from a parse result.

**Returns:** Error message string, or NULL if no error occurred.

### `optix_result_error_code`

```c
optix_error_code optix_result_error_code(const struct optix_result *result);
```

Get the error code from a parse result.

## Example

```c
struct optix_result *result = optix_parse(parser, argc, argv);
optix_error_code code = optix_result_error_code(result);

if (code != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    fprintf(stderr, "Error code: %s\n", optix_error_string(code));
}

optix_result_free(result);
```

## Error Handling Pattern

```c
struct optix_result *result = optix_parse(parser, argc, argv);

switch (optix_result_error_code(result)) {
case OPTIX_OK:
    /* Success */
    break;

case OPTIX_ERROR_MISSING_ARGUMENT:
    fprintf(stderr, "Missing argument: %s\n", optix_result_error(result));
    optix_print_usage(parser);
    break;

case OPTIX_ERROR_INVALID_VALUE:
    fprintf(stderr, "Invalid value: %s\n", optix_result_error(result));
    break;

case OPTIX_ERROR_CONFLICT:
    fprintf(stderr, "Conflicting options: %s\n", optix_result_error(result));
    break;

default:
    fprintf(stderr, "Parse error: %s\n", optix_result_error(result));
    break;
}

optix_result_free(result);
```

## Notes

- Error strings from `optix_error_string` are static and thread-safe
- Error messages from `optix_result_error` are owned by the result
- Always free the result even on error
