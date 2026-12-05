---
title: 自定义分配器
description: 使用自定义内存分配器控制内存来源
---

# 自定义分配器

optix 支持可插拔的内存分配器，可以把默认的 `malloc`/`free` 换成自己的实现。

## 为什么要自定义分配器？

- **嵌入式系统** —— 使用内存池或静态内存
- **调试** —— 追踪分配、检测泄漏
- **性能** —— 批量处理时用 arena 分配器
- **集成** —— 与应用自身的内存管理方式保持一致

## 设置自定义分配器

```c
#include <optix/optix.h>

/* Example: arena allocator */
static size_t arena_offset = 0;
static char arena_buffer[1024 * 1024]; /* 1 MB arena */

void *arena_alloc(size_t size, void *user_data) {
    (void)user_data;
    /* Align to 8 bytes */
    size = (size + 7) & ~(size_t)7;

    if (arena_offset + size > sizeof(arena_buffer)) {
        return NULL; /* Arena exhausted */
    }

    void *ptr = &arena_buffer[arena_offset];
    arena_offset += size;
    return ptr;
}

void arena_free(void *ptr, void *user_data) {
    (void)ptr;
    (void)user_data;
    /* No-op: arena is freed all at once */
}

int main(void) {
    /* Set up the allocator before creating any parsers */
    optix_allocator allocator = {
        .alloc = arena_alloc,
        .free = arena_free,
        .user_data = NULL
    };
    optix_set_default_allocator(&allocator);

    /* All subsequent parser operations use the arena */
    struct optix *parser = optix_new("app", "Arena-allocated parser");
    /* ... use parser ... */
    optix_free(parser);

    /* Reset arena for next batch */
    arena_offset = 0;

    return 0;
}
```

## 分配器接口

```c
typedef struct optix_allocator {
    optix_alloc_fn alloc;    /* Must not be NULL */
    optix_free_fn free;      /* Must not be NULL */
    void *user_data;            /* Passed to alloc and free */
} optix_allocator;
```

### `alloc` 函数

```c
typedef void *(*optix_alloc_fn)(size_t size, void *user_data);
```

- `size` —— 要分配的字节数（总是大于 0）
- `user_data` —— 分配器结构里的不透明指针
- 返回值：分配到的内存指针，失败返回 NULL

### `free` 函数

```c
typedef void (*optix_free_fn)(void *ptr, void *user_data);
```

- `ptr` —— 要释放的指针（可能为 NULL）
- `user_data` —— 分配器结构里的不透明指针

## 查询当前分配器

```c
const optix_allocator *current = optix_default_allocator();
printf("Current allocator uses: %s\n",
       current->alloc == my_alloc ? "custom" : "default");
```

## 线程安全

默认分配器是**全局状态**。在解析器仍在使用时切换分配器可能导致未定义行为，因此请在创建任何解析器之前设置好。

## 调试用分配器示例

```c
static size_t total_allocated = 0;
static size_t total_freed = 0;
static size_t allocation_count = 0;

void *debug_alloc(size_t size, void *user_data) {
    (void)user_data;
    allocation_count++;
    total_allocated += size;
    void *ptr = malloc(size);
    printf("[ALLOC] %zu bytes at %p (total: %zu)\n", size, ptr, total_allocated);
    return ptr;
}

void debug_free(void *ptr, void *user_data) {
    (void)user_data;
    if (ptr) {
        total_freed += 1; /* Can't know exact size without tracking */
        printf("[FREE]  %p\n", ptr);
    }
    free(ptr);
}

void print_memory_stats(void) {
    printf("\n=== Memory Statistics ===\n");
    printf("Allocations: %zu\n", allocation_count);
    printf("Total allocated: %zu bytes\n", total_allocated);
    printf("Total freed: %zu calls\n", total_freed);
}
```
