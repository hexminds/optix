---
title: Types
description: Available data types and type conversion
---

# Types

optix supports several built-in types with automatic conversion and validation.

## Built-in Types

| Type | C Type | Example | Description |
|------|--------|---------|-------------|
| `OPTIX_TYPE_NONE` | `int` | `-v` | Boolean flag (no value) |
| `OPTIX_TYPE_STRING` | `const char *` | `"hello"` | String value |
| `OPTIX_TYPE_INT` | `int` | `42` | Integer value |
| `OPTIX_TYPE_UINT` | `unsigned int` | `42` | Unsigned integer value |
| `OPTIX_TYPE_FLOAT` | `double` | `3.14` | Floating-point value |
| `OPTIX_TYPE_DOUBLE` | `double` | `3.14` | Double-precision float |
| `OPTIX_TYPE_BOOL` | `int` | `true` | Boolean value |
| `OPTIX_TYPE_ENUM` | `int` | `"json"` | Enumeration value |

## Using Types

### String

```c
optix_add_option(parser, 'n', "name", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Your name", "NAME");

// Access
const char *name = optix_get_string(result, "name");
```

### Integer

```c
optix_add_option(parser, 'c', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Number of iterations", "N");

// Access
int count = optix_get_int(result, "count");
```

### Float

```c
optix_add_option(parser, 'r', "ratio", OPTIX_NARGS_1,
                    OPTIX_TYPE_FLOAT, "Scaling ratio", "RATIO");

// Access
double ratio = optix_get_float(result, "ratio");
```

### Boolean

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);

// Access
int verbose = optix_get_bool(result, "verbose");
```

## Type Conversion

optix automatically converts string input to the target type:

```c
// User types: prog --count 42
optix_add_option(parser, 'c', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Count", "N");
// Automatically converts "42" to int 42
```

### Conversion Errors

```c
// User types: prog --count abc
// Result: OPTIX_ERROR_INVALID_VALUE
// Error message: "Invalid integer value: 'abc'"
```

## Type Validation

### Integer Validation

```c
// Validates that input is a valid integer
// Rejects: "abc", "12.34", ""
// Accepts: "42", "-5", "0", "1000000"
```

### Float Validation

```c
// Validates that input is a valid float
// Rejects: "abc", ""
// Accepts: "3.14", "-1.5", "1e10", "inf", "nan"
```

## Custom Types

For types not covered by built-in support, use strings and convert manually:

```c
optix_add_option(parser, 'd', "date", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Date (YYYY-MM-DD)", "DATE");

// Manual conversion
const char *date_str = optix_get_string(result, "date");
int year, month, day;
if (sscanf(date_str, "%d-%d-%d", &year, &month, &day) != 3) {
    fprintf(stderr, "Invalid date format\n");
    return 1;
}
```

## Example: Type Demo

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("types", "Type demonstration");

    optix_add_option(parser, 's', "string", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "A string value", "STR");
    optix_add_option(parser, 'i', "int", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "An integer value", "N");
    optix_add_option(parser, 'f', "float", OPTIX_NARGS_1,
                        OPTIX_TYPE_FLOAT, "A float value", "F");
    optix_add_option(parser, 'b', "bool", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "A boolean flag", NULL);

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

    printf("String: %s\n", optix_get_string(result, "string"));
    printf("Int: %d\n", optix_get_int(result, "int"));
    printf("Float: %f\n", optix_get_float(result, "float"));
    printf("Bool: %s\n", optix_get_bool(result, "bool") ? "true" : "false");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Next Steps

- [Actions](./actions) - Custom option behavior
- [Validators](./validators) - Custom validation logic
- [API: Options](../api/options) - Complete API reference
