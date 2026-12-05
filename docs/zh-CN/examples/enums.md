---
title: 枚举
description: 用 OPTIX_TYPE_ENUM 与 optix_option_set_choices() 限定可选取值
---

# 枚举

演示如何用 `OPTIX_TYPE_ENUM` 配合 `optix_option_set_choices()`，把选项取值限制在预定义集合内。

## 运行

```bash
./enums --color red
./enums --color blue
./enums --color yellow   # Error: invalid choice
./enums                  # Uses default "auto"
```

## 演示要点

- 用 `optix_option_set_choices()` 设定枚举可选值
- 枚举的默认值
- 多个枚举选项（颜色、日志级别）
- 取值非法时的错误信息

## 完整代码

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("enums", "Demonstrate enum options");

    struct optix_option *color_opt = optix_add_option(
        parser, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Color", "color");
    optix_option_set_default(color_opt, "auto");
    const char *colors[] = {"red", "green", "blue", "auto"};
    optix_option_set_choices(color_opt, colors, 4);

    struct optix_option *level_opt = optix_add_option(
        parser, 'l', "level", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Log level", "level");
    optix_option_set_default(level_opt, "info");
    const char *levels[] = {"debug", "info", "warn", "error"};
    optix_option_set_choices(level_opt, levels, 4);

    const char *argv[] = {"enums", "--color", "red", "--level", "debug"};
    struct optix_result *result = optix_parse(parser, 5, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("color: %s\n", optix_get_string(result, "color"));
    printf("level: %s\n", optix_get_string(result, "level"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```
