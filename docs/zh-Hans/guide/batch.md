---
title: 批量注册
description: 用定义数组一次性注册多个选项
---

# 批量注册

批量注册让你用一组定义一次性登记多个选项，减少重复的 `optix_add_option()` 调用。

## 示例

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "Batch-registered CLI");

    // Define options in an array
    optix_option_def defs[] = {
        { 'v', "verbose",  NULL, "Verbose output",      NULL,  NULL,
          OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_STORE, false },
        { 'o', "output",   NULL, "Output file",         "FILE", NULL,
          OPTIX_NARGS_1, OPTIX_TYPE_STRING, OPTIX_STORE, false },
        { 'n', "count",    NULL, "Repeat count",        "NUM",  "1",
          OPTIX_NARGS_1, OPTIX_TYPE_INT, OPTIX_STORE, false },
        { 'd', "debug",    NULL, "Debug mode",          NULL,  NULL,
          OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_STORE, false },
        { 'h', "help",     NULL, "Show help",           NULL,  NULL,
          OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_HELP, false },
    };

    // Register all at once
    optix_add_options_batch(parser, defs, sizeof(defs) / sizeof(defs[0]));

    struct optix_result *result = optix_parse(parser, argc, argv);
    // ... use results ...
    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 选项定义结构

```c
typedef struct optix_option_def {
    char short_name;        // Short flag character, or 0
    const char *long_name;  // Long name without "--" prefix
    const char *dest;       // Destination key in result namespace
    const char *help;       // Help text
    const char *metavar;    // Metavar for help output
    const char *default_value; // Default value string
    optix_nargs nargs;   // Number of arguments
    optix_type type;     // Value type
    optix_action action; // Action to perform
    bool required;          // Whether option is required
} optix_option_def;
```

## API

```c
int optix_add_options_batch(struct optix *parser,
                                const optix_option_def *defs,
                                size_t count);
```

| 参数 | 说明 |
|-----------|-------------|
| `parser` | 要加入选项的解析器 |
| `defs` | 选项定义数组 |
| `count` | 数组中的定义数量 |

成功返回 `0`，失败返回 `-1`。

## 注意事项

- 每条定义的 `short_name` 与 `long_name` 至少要有一个
- 通过批量注册加入的选项，之后仍可用单独的 `optix_option_set_*()` 调用继续配置
- 失败时，本批次中已注册的选项仍保持注册状态
