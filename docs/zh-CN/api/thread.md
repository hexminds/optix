---
title: 线程安全 API
description: 通过 freeze/unfreeze 机制实现线程安全解析
---

# 线程安全 API

通过 freeze/unfreeze 机制实现线程安全解析。

## 函数

### `optix_freeze`

```c
void optix_freeze(struct optix *parser);
```

把解析器标记为冻结（只读）。冻结之后不得再修改解析器配置。这样可以安全地在多个线程间并发使用。

### `optix_is_frozen`

```c
bool optix_is_frozen(const struct optix *parser);
```

检查解析器是否已冻结。可以安全地并发调用。

### `optix_parse_threadsafe`

```c
struct optix_result *optix_parse_threadsafe(struct optix *parser,
                                                   int argc,
                                                   const char **argv);
```

使用冻结后的解析器做线程安全解析。行为与 `optix_parse()` 完全一致，但要求解析器已冻结。多个线程可以并发调用，各自得到独立的结果。

**返回：** 新分配的解析结果；分配失败返回 NULL。调用方必须用 `optix_result_free()` 释放。
