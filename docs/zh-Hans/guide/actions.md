---
title: 动作
description: 为选项定制动作
---

# 动作

动作用于定制「解析过程中遇到某个选项时该做什么」。

## 内置动作

### Store（默认）

默认动作是保存取值：

```c
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "FILE");
// Stores the value provided
```

### Store True

遇到即把标志置为 true：

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);
// Sets verbose to 1 when -v is used
```

### Store False

遇到即把标志置为 false：

```c
optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Quiet mode", NULL);
// Use with custom logic to set verbose to 0
```

### Count

每出现一次就递增计数：

```c
// For repeated flags like -vvv
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Increase verbosity", NULL);
// -v = 1, -vv = 2, -vvv = 3
```

## 自定义动作

### Append

把多个取值收集成列表：

```c
optix_add_option(parser, 'I', "include", OPTIX_NARGS_STAR,
                    OPTIX_TYPE_STRING, "Include paths", "PATH");

// Usage: prog -I path1 -I path2 -I path3
// Result: include = ["path1", "path2", "path3"]
```

### Const

选项出现时写入一个常量值：

```c
optix_add_option(parser, 'd', "debug", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Debug mode", NULL);
// Sets a constant value when -d is used
```

## 示例：详细级别

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("app", "Application with verbosity");

    /* -v can be used multiple times */
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Increase verbosity (use multiple times)", NULL);

    optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Quiet mode", NULL);

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return 0;
    }

    int verbosity = optix_get_int(result, "verbose");
    int quiet = optix_get_bool(result, "quiet");

    if (quiet) {
        verbosity = 0;
    }

    if (verbosity >= 3) {
        printf("DEBUG: Very detailed output\n");
    }
    if (verbosity >= 2) {
        printf("INFO: Detailed output\n");
    }
    if (verbosity >= 1) {
        printf("INFO: Basic output\n");
    }

    printf("Verbosity level: %d\n", verbosity);

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 下一步

- [校验器](./validators) —— 自定义校验逻辑
- [参数分组](./groups) —— 归类相关参数
- [API：动作](../api/actions) —— 完整 API 参考
