---
title: 五分钟上手
description: 用 5 分钟构建你的第一个 CLI 应用
---

# 五分钟上手

本指南带你在 5 分钟内用 optix 写出一个完整的 CLI 应用。

## 第一步：创建项目

```bash
mkdir mycli && cd mycli
mkdir -p include/optix src
```

## 第二步：加入 optix

把 `optix.h` 复制到 `include/optix/`，把 `optix.c` 复制到 `src/`。

## 第三步：编写应用

新建 `main.c`：

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, const char **argv) {
    /* Create a parser */
    struct optix *parser = optix_new(
        "greeter",
        "A friendly greeting application"
    );

    /* Add options */
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Enable verbose output", NULL);
    optix_add_option(parser, 'u', "uppercase", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Uppercase the greeting", NULL);
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Number of greetings", "N");

    /* Add positional arguments */
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Name of the person to greet", "name");
    optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                            "Optional greeting word", "greeting");

    /* Parse arguments */
    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    /* Handle errors */
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    /* Handle --help and --version automatically */
    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return EXIT_SUCCESS;
    }

    /* Extract arguments */
    const char *name = optix_get_string(result, "name");
    const char *greeting = optix_get_string(result, "greeting");
    int count = optix_get_int(result, "count");
    int verbose = optix_get_bool(result, "verbose");
    int uppercase = optix_get_bool(result, "uppercase");

    /* Default values */
    if (!greeting) greeting = "Hello";
    if (count <= 0) count = 1;

    /* Execute */
    if (verbose) {
        printf("Greeting '%s' %d time(s) to '%s'\n", greeting, count, name);
    }

    for (int i = 0; i < count; i++) {
        if (uppercase) {
            printf("%s, %s!\n", greeting, name);
        } else {
            printf("%s, %s!\n", greeting, name);
        }
    }

    /* Cleanup */
    optix_result_free(result);
    optix_free(parser);

    return EXIT_SUCCESS;
}
```

## 第四步：编译并运行

```bash
gcc -o greeter main.c src/optix.c -Iinclude
```

## 第五步：试一试

```bash
# Basic usage
./greeter World
# Output: Hello, World!

# With options
./greeter -v -u -n 3 Alice
# Output: Greeting 'Hello' 3 time(s) to 'Alice'
#         HELLO, ALICE!
#         HELLO, ALICE!
#         HELLO, ALICE!

# Custom greeting
./greeter Bob "Hey there"
# Output: Hey there, Bob!

# Help
./greeter --help
# Usage: greeter [OPTIONS] NAME [GREETING]
#
# A friendly greeting application
#
# Options:
#   -v, --verbose     Enable verbose output
#   -u, --uppercase   Uppercase the greeting
#   -n, --count N     Number of greetings
#   -h, --help        Show this help message
#   -V, --version     Show version
```

## 刚才发生了什么？

1. **`optix_new()`** —— 创建解析器，指定程序名与描述
2. **`optix_add_option()`** —— 加入命令行选项
3. **`optix_add_positional()`** —— 加入必填位置参数
4. **`optix_parse()`** —— 解析命令行参数
5. **`optix_get_*()`** —— 从结果中取出带类型的值
6. **`optix_result_free()`** —— 释放结果
7. **`optix_free()`** —— 释放解析器

## 下一步

- [解析器](./parser) —— 深入了解解析器选项
- [参数](./arguments) —— 了解参数类型
- [选项](./options) —— 探索选项的全部能力
