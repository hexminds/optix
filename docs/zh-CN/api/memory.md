---
title: 内存 API
description: 用于内存管理的自定义分配器支持
---

# 内存 API

用于内存管理的自定义分配器支持。

## 类型

### `optix_allocator`

```c
typedef struct optix_allocator {
    optix_alloc_fn alloc;
    optix_free_fn free;
    void *user_data;
} optix_allocator;
```

## 函数

### `optix_default_allocator`

```c
const optix_allocator *optix_default_allocator(void);
```

取当前默认分配器。

### `optix_set_default_allocator`

```c
void optix_set_default_allocator(const optix_allocator *allocator);
```

为后续所有解析器操作设置默认分配器。

**警告：** 在解析器仍在使用时切换分配器可能导致未定义行为。

### `optix_alloc`

```c
void *optix_alloc(size_t size);
```

用当前默认分配器分配内存。

### `optix_mem_free`

```c
void optix_mem_free(void *ptr);
```

用当前默认分配器释放内存。

## 示例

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

## 注意事项

- 默认分配器使用标准 `malloc`/`free`
- 分配器结构体会被内部复制一份
- 请在创建任何解析器之前设置分配器
- `free` 函数必须能处理 NULL 指针

## Arena 分配器

`optix_arena` 将大量短生命周期的分配归入同一个所有权域。它是可选功能，不改变 `optix_allocator` 的 ABI。

```c
typedef struct optix_arena optix_arena;

optix_arena *optix_arena_create(size_t block_size);
void optix_arena_destroy(optix_arena *arena);
void optix_arena_reset(optix_arena *arena);
size_t optix_arena_bytes_used(const optix_arena *arena);
const optix_allocator *optix_arena_allocator(optix_arena *arena);
```

`optix_arena_allocator()` 返回由 arena 持有的借用视图。它的 `free` 回调是空操作；内存通过 `optix_arena_reset()` 或 `optix_arena_destroy()` 回收。`block_size` 为 0 时采用 64 KiB 默认值。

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

arena 必须比用它创建的解析器与结果对象活得更久。提前 reset 或 destroy 会使这些对象失效。arena 不是线程安全的，调用方必须串行访问。

## 子命令结果

当子命令结果与父结果使用同一个分配器时，解析出的值会直接转移到父结果，不再重复复制。分配器不同时，值会用父分配器复制。无论哪种情况，解析结束后父结果都拥有全部值；结果对象之间不会互相借用内存。
