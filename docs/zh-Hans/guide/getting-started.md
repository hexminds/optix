---
title: 快速开始
description: 几分钟内用上 optix
---

# 快速开始

欢迎使用 **optix** —— 一个面向现代应用的生产级 C/C++ 命令行参数解析库。

## optix 是什么？

optix 为 C 和 C++ 程序提供干净、直观的命令行参数解析 API。它负责处理：

- **位置参数** - 必填与可选取值
- **选项 / 标志** - 带短名与长名的命名开关
- **子命令** - 类似 `git commit` 的嵌套命令结构
- **类型校验** - 自动完成类型检查与转换
- **帮助生成** - 美观、可定制的帮助文本
- **Shell 补全** - 支持 Bash、Zsh 和 Fish

## 快速示例

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "A sample application");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Enable verbose output", "verbose");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Input file", "input");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (optix_get_bool(result, "verbose")) {
        printf("Verbose mode enabled\n");
    }

    printf("Input: %s\n", optix_get_string(result, "input"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 下一步

- [完整使用指南](./usage-guide) - 每个功能都配有可运行示例
- [安装](./installation) - 把 optix 加入你的项目
- [五分钟上手](./quick-start) - 5 分钟写出第一个 CLI
- [解析器](./parser) - 深入了解解析器配置
