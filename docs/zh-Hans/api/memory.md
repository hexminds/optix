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

## 子命令结果

当子命令结果与父结果使用同一个分配器时，解析出的值会直接转移到父结果，不再重复复制。分配器不同时，值会用父分配器复制。无论哪种情况，解析结束后父结果都拥有全部值；结果对象之间不会互相借用内存。

