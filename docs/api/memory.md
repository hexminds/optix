---
title: "Memory API"
description: "Custom allocator support for memory management."
---

# Memory API

Custom allocator support for memory management.

## Types

### `optix_allocator`

```c
typedef struct optix_allocator {
    optix_alloc_fn alloc;
    optix_free_fn free;
    void *user_data;
} optix_allocator;
```

## Functions

### `optix_default_allocator`

```c
const optix_allocator *optix_default_allocator(void);
```

Get the current default allocator.

### `optix_set_default_allocator`

```c
void optix_set_default_allocator(const optix_allocator *allocator);
```

Set the default allocator for all subsequent parser operations.

**Warning:** Changing the allocator while parsers are active may cause undefined behavior.

### `optix_alloc`

```c
void *optix_alloc(size_t size);
```

Allocate memory using the current default allocator.

### `optix_mem_free`

```c
void optix_mem_free(void *ptr);
```

Free memory using the current default allocator.

## Example

```c
#include <optix/optix.h>
#include <stdlib.h>

/* Tracking allocator */
static size_t total_allocated = 0;

void *tracking_alloc(size_t size, void *user_data) {
    (void)user_data;
    total_allocated += size;
    return malloc(size);
}

void tracking_free(void *ptr, void *user_data) {
    (void)user_data;
    free(ptr);
}

int main(void) {
    optix_allocator allocator = {
        .alloc = tracking_alloc,
        .free = tracking_free,
        .user_data = NULL
    };
    optix_set_default_allocator(&allocator);

    /* All parser operations now use tracking_alloc/tracking_free */
    struct optix *parser = optix_new("app", NULL);
    /* ... */

    printf("Total allocated: %zu bytes\n", total_allocated);

    optix_free(parser);
    return 0;
}
```

## Notes

- The default allocator uses standard `malloc`/`free`
- The allocator struct is copied internally
- Set the allocator before creating any parsers
- The `free` function must handle NULL pointers

## Subcommand results

When a subcommand result and its parent result use the same allocator, parsed values are moved into the parent result instead of being duplicated. When the allocators differ, values are copied with the parent allocator. In both cases the parent result owns every value after parsing; no result borrows memory from another result.
