---
title: 基本用法
description: 简单的选项与位置参数解析
---

# 基本用法

简单的选项与位置参数解析。

## 完整示例

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("greet", "A greeting program");

    optix_add_option(parser, 'n', "name", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Your name", "name");
    optix_add_option(parser, 'c', "count", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Number of greetings", "count");
    optix_add_option(parser, 'u', "uppercase", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Uppercase output", "uppercase");

    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Greeting message", "message");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    const char *name = optix_get_string(result, "name");
    int count = optix_get_int(result, "count");
    bool uppercase = optix_get_bool(result, "uppercase");
    const char *message = optix_get_string(result, "message");

    if (count <= 0) count = 1;

    for (int i = 0; i < count; i++) {
        if (uppercase) {
            printf("%s, %s!\n", message, name ? name : "World");
        } else {
            printf("%s, %s!\n", message, name ? name : "World");
        }
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 用法

```bash
$ ./greet --name Alice "Hello"
Hello, Alice!

$ ./greet -n Bob -c 3 "Hi"
Hi, Bob!
Hi, Bob!
Hi, Bob!
```

## 要点

- `optix_new()` 创建解析器，并设定程序名与描述
- `optix_add_option()` 加入带短名/长名的可选参数
- `optix_add_positional()` 加入按位置识别的参数
- `optix_parse()` 返回包含全部解析值的结果对象
- 用完务必释放结果与解析器
