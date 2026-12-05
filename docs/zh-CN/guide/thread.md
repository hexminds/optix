---
title: 线程安全
description: 通过 freeze 与 parse_threadsafe 实现线程安全解析。
---

# 线程安全

optix 通过 freeze/unfreeze 机制支持线程安全解析：冻结后的解析器可以在多个线程间共享，做并发的只读解析。

## 工作机制

1. 按常规方式创建并配置解析器（单线程）
2. 配置完成后冻结解析器
3. 多个线程并发使用这个冻结后的解析器
4. 每个线程得到各自独立的解析结果

## 示例

```c
#include <optix/optix.h>
#include <stdio.h>
#include <thread>

struct optix *parser = optix_new("myapp", "Thread-safe CLI");

optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose output", NULL);
optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Count", "count");

// Freeze: no more modifications allowed after this point
optix_freeze(parser);

// Now safe to use from multiple threads
const char *argv[] = {"myapp", "-v", "-n", "42"};

// Each thread gets independent results
struct optix_result *result = optix_parse_threadsafe(parser, 4, argv);
if (result) {
    printf("Thread %d: verbose=%d, count=%d\n",
           thread_id,
           optix_get_bool(result, "verbose"),
           optix_get_int(result, "count"));
    optix_result_free(result);
}
```

## API

### `optix_freeze(parser)`

把解析器标记为冻结（只读）。调用之后，不得再修改该解析器。

### `optix_is_frozen(parser)`

检查解析器是否已冻结。已冻结返回 `true`。

### `optix_parse_threadsafe(parser, argc, argv)`

使用冻结后的解析器做线程安全解析。行为与 `optix_parse()` 完全一致，只是明确要求解析器已冻结。多个线程可以在同一个冻结解析器上并发调用。

## 线程安全规则

- **冻结前**：解析器只能在单个线程中访问
- **冻结后**：解析器可以在线程间只读共享
- **结果**：每次 `optix_parse_threadsafe()` 调用都返回独立结果
- **释放**：结果与解析器必须由持有它的线程释放

## 重要提示

- 冻结在解析器生命周期内不可逆
- 试图修改已冻结的解析器属于未定义行为
- `optix_freeze()` 不是线程安全的 —— 必须在并发使用之前调用
- `optix_is_frozen()` 可以安全地并发调用
