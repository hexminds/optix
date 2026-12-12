---
title: 批量注册 API
description: 用定义数组一次性注册多个选项
---

# 批量注册 API

用一组定义一次性注册多个选项。

## 函数

### `optix_add_options_batch`

```c
int optix_add_options_batch(struct optix *parser,
                                const optix_option_def *defs,
                                size_t count);
```

一次性注册多个选项。成功返回 0，失败返回 -1。

## 结构

### `optix_option_def`

```c
typedef struct optix_option_def {
    char short_name;          // Short flag character, or 0
    const char *long_name;    // Long name without "--" prefix
    const char *dest;         // Destination key in result namespace
    const char *help;         // Help text
    const char *metavar;      // Metavar for help output
    const char *default_value; // Default value string
    optix_nargs nargs;     // Number of arguments
    optix_type type;       // Value type
    optix_action action;   // Action to perform
    bool required;            // Whether option is required
} optix_option_def;
```
