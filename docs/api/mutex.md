---
title: "Mutex API Reference"
description: "Mutually exclusive option groups prevent multiple conflicting options from being specified together."
---

# Mutex API Reference

Mutually exclusive option groups prevent multiple conflicting options from being specified together.

## Functions

### `optix_add_mutex`

```c
struct optix_mutex *optix_add_mutex(struct optix *parser,
                                          struct optix_group *group);
```

Create a new mutually exclusive option group. At most one option in the group may be specified on the command line.

**Parameters:**
- `parser` — The parser to add the mutex group to. Must not be NULL.
- `group` — Optional display group for help output. May be NULL.

**Returns:** Pointer to the new mutex group, or NULL on allocation failure.

### `optix_mutex_add_option`

```c
void optix_mutex_add_option(struct optix_mutex *mutex,
                               struct optix_option *option);
```

Add an option to a mutually exclusive group.

**Parameters:**
- `mutex` — The mutex group. Must not be NULL.
- `option` — The option to add. Must not be NULL.

## Example

```c
#include <optix/optix.h>

int main(void) {
    struct optix *parser = optix_new("tool", "Example tool");

    struct optix_group *grp = optix_add_group(parser, "Output", "Output format");
    struct optix_mutex *mutex = optix_add_mutex(parser, grp);

    struct optix_option *json_opt = optix_add_option(
        parser, 'j', "json", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Output as JSON", NULL);
    struct optix_option *csv_opt = optix_add_option(
        parser, 'c', "csv", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Output as CSV", NULL);

    optix_mutex_add_option(mutex, json_opt);
    optix_mutex_add_option(mutex, csv_opt);

    const char *argv[] = {"tool", "-j", "-c"};
    struct optix_result *result = optix_parse(parser, 3, argv);
    /* result->error_code == OPTIX_ERROR_CONFLICT */

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```
