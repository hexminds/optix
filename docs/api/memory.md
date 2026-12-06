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

## Arena allocator

`optix_arena` groups many short-lived allocations into one ownership domain. It is opt-in and does not change the `optix_allocator` ABI.

```c
typedef struct optix_arena optix_arena;

optix_arena *optix_arena_create(size_t block_size);
void optix_arena_destroy(optix_arena *arena);
void optix_arena_reset(optix_arena *arena);
size_t optix_arena_bytes_used(const optix_arena *arena);
const optix_allocator *optix_arena_allocator(optix_arena *arena);
```

`optix_arena_allocator()` returns a borrowed view owned by the arena. Its `free` callback is a no-op; memory is reclaimed by `optix_arena_reset()` or `optix_arena_destroy()`. A zero `block_size` selects a 64 KiB default.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
  optix_arena *arena = optix_arena_create(64 * 1024);
  optix_set_default_allocator(optix_arena_allocator(arena));

  struct optix *p = optix_new("arena", "Arena demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
  const char *argv[] = {"arena", "--output", "file.txt"};
  struct optix_result *r = optix_parse(p, 3, argv);
  printf("%s\n", optix_get_string(r, "output"));

  optix_result_free(r);
  optix_free(p);
  optix_set_default_allocator(NULL);
  optix_arena_destroy(arena);
  return 0;
}
```

The arena must outlive every parser and result created with its view. Resetting or destroying it earlier invalidates them. An arena is not thread-safe; callers must serialize access.

## Subcommand results

When a subcommand result and its parent result use the same allocator, parsed values are moved into the parent result instead of being duplicated. When the allocators differ, values are copied with the parent allocator. In both cases the parent result owns every value after parsing; no result borrows memory from another result.
