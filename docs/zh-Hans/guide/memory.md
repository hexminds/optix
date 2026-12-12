---
title: 内存管理
description: 正确的内存管理模式
---

# 内存管理

optix 的分配与释放都是显式的，内存管理干净明确。

## 内存生命周期

```
optix_new()  →  optix_add_*()  →  optix_parse()  →  optix_free()
                                                        ↓
                                            optix_result_free()
```

## 基本模式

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

## RAII 模式（C++）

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

## 错误安全的模式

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

## 内存安全

### 不要重复释放

```c
optix_result_free(result);
/* Do NOT call optix_result_free(result) again */
result = NULL;  /* Set to NULL after freeing */
```

### 释放后不要再用

```c
optix_result_free(result);
/* Do NOT use result after freeing */
```

### 不要泄漏

```c
/* Always free both result and parser */
optix_result_free(result);
optix_free(parser);
```

## 自定义分配器

需要特殊的内存管理方式时：

```c
/* See Custom Allocators guide */
```

## 下一步

- [自定义分配器](./custom-allocators) —— 自定义内存管理
- [API：内存](../api/memory) —— 完整 API 参考
