---
title: "Namespace / Result API"
description: "Parse arguments and access typed values from parse results."
---

# Namespace / Result API

Parsing arguments and accessing parsed values.

## Parsing

### `optix_parse`

```c
struct optix_result *optix_parse(struct optix *parser,
                                       int argc,
                                       const char **argv);
```

Parse command-line arguments.

**Returns:** Parse result. Caller must free with `optix_result_free()`.

### `optix_result_free`

```c
void optix_result_free(struct optix_result *result);
```

Free a parse result. Safe to call with NULL.

## Scalar Value Access

### `optix_get_string`

```c
const char *optix_get_string(const struct optix_result *result,
                                const char *dest);
```

Get a string value. Returns NULL if not set.

### `optix_get_int`

```c
int optix_get_int(const struct optix_result *result, const char *dest);
```

Get an integer value. Returns 0 if not set.

### `optix_get_uint`

```c
unsigned int optix_get_uint(const struct optix_result *result,
                               const char *dest);
```

Get an unsigned integer. Returns 0 if not set.

### `optix_get_float`

```c
float optix_get_float(const struct optix_result *result,
                         const char *dest);
```

Get a float value. Returns 0.0f if not set.

### `optix_get_double`

```c
double optix_get_double(const struct optix_result *result,
                           const char *dest);
```

Get a double value. Returns 0.0 if not set.

### `optix_get_bool`

```c
bool optix_get_bool(const struct optix_result *result, const char *dest);
```

Get a boolean value. Returns false if not set.

### `optix_get_enum`

```c
const char *optix_get_enum(const struct optix_result *result,
                              const char *dest);
```

Get an enum string value. Returns NULL if not set.

## Array Value Access

### `optix_get_count`

```c
size_t optix_get_count(const struct optix_result *result,
                          const char *dest);
```

Get the number of values for multi-value options.

### `optix_get_string_at`

```c
const char *optix_get_string_at(const struct optix_result *result,
                                   const char *dest,
                                   size_t index);
```

Get a string at a specific index.

### `optix_get_int_at`

```c
int optix_get_int_at(const struct optix_result *result,
                        const char *dest,
                        size_t index);
```

Get an integer at a specific index.

## Example

```c
struct optix_result *result = optix_parse(parser, argc, argv);

if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    optix_result_free(result);
    return 1;
}

const char *name = optix_get_string(result, "name");
int count = optix_get_int(result, "count");
bool verbose = optix_get_bool(result, "verbose");

optix_result_free(result);
```
