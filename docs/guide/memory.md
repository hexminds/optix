---
title: Memory Management
description: Proper memory management patterns
---

# Memory Management

optix provides clean memory management with explicit allocation and deallocation.

## Memory Lifecycle

```
optix_new()  →  optix_add_*()  →  optix_parse()  →  optix_free()
                                                        ↓
                                            optix_result_free()
```

## Basic Pattern

```c
/* Create parser */
struct optix *parser = optix_new("myapp", "Description");

/* Add arguments */
optix_add_option(parser, ...);
optix_add_positional(parser, ...);

/* Parse */
struct optix_result *result = optix_parse(parser, argc, argv);

/* Use results */
const char *val = optix_get_string(result, "name");

/* Cleanup */
optix_result_free(result);
optix_free(parser);
```

## RAII Pattern (C++)

```cpp
#include <optix/optix.h>
#include <memory>

struct optix_deleter {
    void operator()(struct optix *p) const { optix_free(p); }
};

struct result_deleter {
    void operator()(struct optix_result *r) const { optix_result_free(r); }
};

int main(int argc, const char **argv) {
    std::unique_ptr<struct optix, optix_deleter> parser(
        optix_new("myapp", "Description")
    );

    optix_add_option(parser.get(), 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose", NULL);

    std::unique_ptr<struct optix_result, result_deleter> result(
        optix_parse(parser.get(), argc, argv)
    );

    if (optix_result_error_code(result.get()) != OPTIX_OK) {
        fprintf(stderr, "%s\n", optix_result_error(result.get()));
        return 1;
    }

    /* Automatic cleanup */
    return 0;
}
```

## Error-Safe Pattern

```c
int main(int argc, const char **argv) {
    struct optix *parser = NULL;
    struct optix_result *result = NULL;
    int exit_code = 0;

    parser = optix_new("myapp", "Description");
    if (!parser) {
        fprintf(stderr, "Failed to create parser\n");
        return 1;
    }

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose", NULL);

    result = optix_parse(parser, argc, argv);
    if (!result) {
        fprintf(stderr, "Failed to parse arguments\n");
        exit_code = 1;
        goto cleanup;
    }

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        exit_code = 1;
        goto cleanup;
    }

    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        exit_code = optix_result_error_code(result);
        goto cleanup;
    }

    /* Use results */
    printf("Verbose: %s\n",
           optix_get_bool(result, "verbose") ? "yes" : "no");

cleanup:
    if (result) optix_result_free(result);
    if (parser) optix_free(parser);
    return exit_code;
}
```

## Memory Safety

### No Double Free

```c
optix_result_free(result);
/* Do NOT call optix_result_free(result) again */
result = NULL;  /* Set to NULL after freeing */
```

### No Use After Free

```c
optix_result_free(result);
/* Do NOT use result after freeing */
```

### No Leaks

```c
/* Always free both result and parser */
optix_result_free(result);
optix_free(parser);
```

## Custom Allocators

For specialized memory management:

```c
/* See Custom Allocators guide */
```

## Next Steps

- [Custom Allocators](./custom-allocators) - Custom memory management
- [API: Memory](../api/memory) - Complete API reference
