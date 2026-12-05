---
title: "Validators API"
description: "Custom value validation for options."
---

# Validators API

Custom value validation for options.

## Types

### `optix_validate_fn`

```c
typedef bool (*optix_validate_fn)(const char *value,
                                     char *error_buf,
                                     size_t error_buf_size);
```

Custom validation function type. Called after type conversion.

**Parameters:**
- `value` — The string value to validate
- `error_buf` — Buffer for error message on failure
- `error_buf_size` — Size of error buffer

**Returns:** true if valid, false if validation failed.

## Functions

### `optix_option_set_validator`

```c
void optix_option_set_validator(struct optix_option *option,
                                   optix_validate_fn validator);
```

Set a custom validator on an option.

## Example

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

bool validate_port(const char *value, char *error_buf, size_t error_buf_size) {
    int port = atoi(value);
    if (port < 1 || port > 65535) {
        snprintf(error_buf, error_buf_size,
                 "Port must be between 1 and 65535, got: %s", value);
        return false;
    }
    return true;
}

bool validate_email(const char *value, char *error_buf, size_t error_buf_size) {
    const char *at = strchr(value, '@');
    if (!at || !strchr(at + 1, '.')) {
        snprintf(error_buf, error_buf_size,
                 "Invalid email address: %s", value);
        return false;
    }
    return true;
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("app", "Application");

    struct optix_option *port_opt = optix_add_option(
        parser, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT,
        "Port number", "port");
    optix_option_set_validator(port_opt, validate_port);

    struct optix_option *email_opt = optix_add_option(
        parser, 'e', "email", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Email address", "email");
    optix_option_set_validator(email_opt, validate_email);

    struct optix_result *result = optix_parse(parser, argc, argv);
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Notes

- Validators run after type conversion and choice checking
- If the validator returns false, parsing is aborted with the error message
- The error buffer should be at least 256 bytes
- Validators are called once per option, not per value in multi-value options
