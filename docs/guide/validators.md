---
title: Validators
description: Custom validation logic for arguments
---

# Validators

Validators let you add custom validation logic to arguments.

## Basic Validation

### Type Validation

optix automatically validates types:

```c
optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Port number", "PORT");

// User types: prog --port abc
// Error: "Invalid integer value: 'abc'"
```

### Range Validation

For values that must be within a range:

```c
optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Port number (1-65535)", "PORT");

// Manual validation after parsing
int port = optix_get_int(result, "port");
if (port < 1 || port > 65535) {
    fprintf(stderr, "Port must be between 1 and 65535\n");
    return 1;
}
```

### Built-in Range Validators

optix provides built-in range validators that automatically validate values during parsing:

```c
#include <optix/optix.h>

// Integer range (1-65535)
struct optix_option *port = optix_add_option(parser, 'p', "port",
    OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port number", "PORT");
optix_option_set_range_int(port, 1, 65535);

// Float range (0.0-1.0)
struct optix_option *ratio = optix_add_option(parser, 'r', "ratio",
    OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Ratio", "RATIO");
optix_option_set_range_float(ratio, 0.0f, 1.0f);

// Glob pattern matching
struct optix_option *file = optix_add_option(parser, 'f', "file",
    OPTIX_NARGS_1, OPTIX_TYPE_STRING, "File name", "FILE");
optix_option_set_pattern(file, "*.txt");
```

### Non-empty Validation

```c
char err[256];
if (!optix_validate_nonempty(value, err, sizeof(err))) {
    fprintf(stderr, "Error: %s\n", err);
}
```

## Custom Validators

### String Validation

```c
/* Validate string format */
const char *date = optix_get_string(result, "date");
int year, month, day;
if (sscanf(date, "%d-%d-%d", &year, &month, &day) != 3) {
    fprintf(stderr, "Invalid date format. Use YYYY-MM-DD\n");
    return 1;
}
```

### Email Validation

```c
const char *email = optix_get_string(result, "email");
if (strchr(email, '@') == NULL) {
    fprintf(stderr, "Invalid email address\n");
    return 1;
}
```

### File Validation

```c
const char *path = optix_get_string(result, "file");
FILE *f = fopen(path, "r");
if (f == NULL) {
    fprintf(stderr, "Cannot open file: %s\n", path);
    return 1;
}
fclose(f);
```

## Example: Comprehensive Validation

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

int validate_port(int port) {
    return port >= 1 && port <= 65535;
}

int validate_email(const char *email) {
    const char *at = strchr(email, '@');
    if (!at) return 0;
    const char *dot = strrchr(at, '.');
    return dot && dot > at + 1;
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("server", "Server application");

    optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Port number (1-65535)", "PORT");
    optix_add_option(parser, 'H', "host", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Host address", "HOST");
    optix_add_option(parser, 'e', "email", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Admin email", "EMAIL");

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

    /* Validate port */
    int port = optix_get_int(result, "port");
    if (!validate_port(port)) {
        fprintf(stderr, "Error: Port must be between 1 and 65535\n");
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    /* Validate email */
    const char *email = optix_get_string(result, "email");
    if (email && !validate_email(email)) {
        fprintf(stderr, "Error: Invalid email address\n");
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("Server starting on %s:%d\n",
           optix_get_string(result, "host"), port);

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Validation Best Practices

1. **Validate early** - Check values immediately after parsing
2. **Provide clear errors** - Tell users exactly what's wrong
3. **Use ranges** - Define valid ranges for numeric values
4. **Check file access** - Verify files exist before using them
5. **Document constraints** - Include constraints in help text

## Next Steps

- [Groups](./groups) - Grouping related arguments
- [Error Handling](./error-handling) - Handling parse errors
- [API: Validators](../api/validators) - Complete API reference
