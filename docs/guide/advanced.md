---
title: "Advanced Usage"
description: "Advanced features and patterns for power users"
---

# Advanced Usage

This guide covers advanced features and patterns for power users.

## Table of Contents

- [From-File Expansion](#from-file-expansion)
- [Custom Error Handling](#custom-error-handling)
- [Reusable Parser Components](#reusable-parser-components)
- [Parser Inheritance](#parser-inheritance)
- [Dynamic Option Registration](#dynamic-option-registration)
- [Thread Safety](#thread-safety)
- [Embedding in Libraries](#embedding-in-libraries)
- [Testing Strategies](#testing-strategies)

## From-File Expansion

Enable `@file` expansion to read arguments from files:

```c
optix_set_fromfile_prefix_chars(parser, "@");

struct optix_result *result = optix_parse(parser, argc, argv);
```

Now users can write:

```bash
myapp @args.txt
```

Where `args.txt` contains:

```
--output result.txt
--verbose
input.dat
```

Each line is treated as a separate argument. Lines starting with `#` are comments.

## Custom Error Handling

Override the default error behavior by checking error codes:

```c
struct optix_result *result = optix_parse(parser, argc, argv);
optix_error_code code = optix_result_error_code(result);

switch (code) {
case OPTIX_OK:
    /* Parse successful */
    break;

case OPTIX_ERROR_MISSING_ARGUMENT:
    fprintf(stderr, "Missing required argument: %s\n",
            optix_result_error(result));
    optix_print_usage(parser);
    break;

case OPTIX_ERROR_INVALID_VALUE:
    fprintf(stderr, "Invalid value: %s\n",
            optix_result_error(result));
    break;

case OPTIX_ERROR_CONFLICT:
    fprintf(stderr, "Conflicting options: %s\n",
            optix_result_error(result));
    break;

default:
    fprintf(stderr, "Parse error (%d): %s\n", code,
            optix_result_error(result));
    break;
}

optix_result_free(result);
```

## Reusable Parser Components

Create modular parser components that can be combined:

```c
/* common_options.h - Shared option setup */
void add_common_options(struct optix *parser) {
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", "verbose");
    optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Quiet mode", "quiet");
    optix_add_option(parser, 0, "log-level", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Log level", "log_level");
}

/* main.c - Use the shared setup */
int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "My application");
    add_common_options(parser);
    /* Add app-specific options... */
}
```

## Dynamic Option Registration

Register options based on runtime configuration:

```c
void add_dynamic_options(struct optix *parser, const char **option_names,
                         size_t count) {
    for (size_t i = 0; i < count; i++) {
        char dest[64];
        snprintf(dest, sizeof(dest), "opt_%zu", i);
        optix_add_option(parser, 0, option_names[i], OPTIX_NARGS_1,
                            OPTIX_TYPE_STRING, NULL, dest);
    }
}
```

## Thread Safety

optix parser instances are **not thread-safe**. For concurrent use:

1. **Separate instances**: Each thread should have its own parser
2. **Immutable parsing**: Once created, parsers can be shared if read-only
3. **Results are independent**: Each `optix_result` is independent

```c
/* Thread-safe pattern */
void *thread_func(void *arg) {
    struct optix *my_parser = optix_new("worker", "Worker thread");
    /* Each thread creates its own parser */
    optix_add_option(my_parser, 'i', "id", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Worker ID", "id");

    struct optix_result *result = optix_parse(my_parser, argc, argv);
    /* Process result... */
    optix_result_free(result);
    optix_free(my_parser);
    return NULL;
}
```

## Embedding in Libraries

When using optix in a library:

1. **Don't install parsers globally** — each library component should own its parser
2. **Use namespaced destinations** — avoid name collisions with `prefix_option`
3. **Hide implementation details** — use opaque pointers in your public API

```c
/* mylib.h */
typedef struct mylib_config mylib_config;

mylib_config *mylib_config_parse(int argc, const char **argv);
void mylib_config_free(mylib_config *config);

/* mylib.c */
struct mylib_config {
    struct optix_result *result;
};

mylib_config *mylib_config_parse(int argc, const char **argv) {
    struct optix *parser = optix_new("mylib", "My library");
    /* Configure options with "mylib_" prefix */
    optix_add_option(parser, 'v', "mylib-verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose", "mylib_verbose");

    struct optix_result *result = optix_parse(parser, argc, argv);
    if (optix_result_error_code(result) != OPTIX_OK) {
        optix_result_free(result);
        optix_free(parser);
        return NULL;
    }

    mylib_config *config = malloc(sizeof(mylib_config));
    config->result = result;
    optix_free(parser);  /* Parser can be freed after parsing */
    return config;
}
```

## Testing Strategies

### Unit Testing Parsers

```c
#include <assert.h>
#include <optix/optix.h>

void test_verbose_flag(void) {
    struct optix *parser = optix_new("test", NULL);
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, NULL, "verbose");

    const char *argv[] = {"test", "--verbose"};
    struct optix_result *result = optix_parse(parser, 2, argv);

    assert(optix_result_error_code(result) == OPTIX_OK);
    assert(optix_get_bool(result, "verbose") == true);

    optix_result_free(result);
    optix_free(parser);
}
```

### Testing Error Cases

```c
void test_missing_required(void) {
    struct optix *parser = optix_new("test", NULL);
    struct optix_option *opt = optix_add_positional(
        parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING, NULL, "input");
    optix_option_set_required(opt, true);

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);

    assert(optix_result_error_code(result) == OPTIX_ERROR_MISSING_ARGUMENT);

    optix_result_free(result);
    optix_free(parser);
}
```

### Testing with Temporary Config Files

```c
void test_config_loading(void) {
    /* Create temp config file */
    FILE *f = fopen("test.conf", "w");
    fprintf(f, "output = result.txt\nverbose = true\n");
    fclose(f);

    struct optix *parser = optix_new("test", NULL);
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, NULL, "output");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, NULL, "verbose");

    optix_error_code err = optix_load_config(parser, "test.conf");
    assert(err == OPTIX_OK);

    /* Parse without command-line args (uses config values) */
    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);

    assert(strcmp(optix_get_string(result, "output"), "result.txt") == 0);
    assert(optix_get_bool(result, "verbose") == true);

    optix_result_free(result);
    optix_free(parser);
    remove("test.conf");
}
```
