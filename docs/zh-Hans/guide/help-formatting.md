---
title: 帮助排版
description: 自定义帮助输出与排版
---

# 帮助排版

optix 会自动生成美观的帮助文本，你也可以按需调整它。

## 默认帮助输出

```
Usage: myapp [OPTIONS] INPUT

A sample application

Options:
  -v, --verbose       Enable verbose output
  -o, --output FILE   Output file
  -n, --count N       Number of iterations
  -h, --help          Show this help message
  -V, --version       Show version
```

## 自定义帮助

### 程序描述

```c
struct optix *parser = optix_new(
    "myapp",
    "A powerful file processing tool\n"
    "Supports multiple formats and transformations"
);
```

### 尾部附注

```c
optix_set_epilog(parser,
    "Examples:\n"
    "  myapp -v input.txt\n"
    "  myapp --count 5 -o output.txt input.txt\n"
    "  myapp --format json input.csv"
);
```

### 版本字符串

```c
/* Note: optix_set_version() is not available in the API.
   Use optix_set_prog() to set the program name, or handle version separately. */
```

## 帮助排版选项

### 自定义格式

```c
/* Note: optix_set_usage_format() is not available in the API.
   Use optix_set_usage() to customize the usage line. */
```

### 位置参数区标题

```c
/* Note: optix_set_positional_title() is not available in the API. */
```

### 选项区标题

```c
/* Note: optix_set_options_title() is not available in the API. */
```

## 示例：自定义排版的命令行工具

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new(
        "convert",
        "File format converter\n"
        "Supports CSV, JSON, XML, and YAML formats"
    );

    optix_set_epilog(parser,
        "Examples:\n"
        "  convert input.csv -o output.json\n"
        "  convert --format xml input.json\n"
        "  convert -v input.csv output.json"
    );

    optix_add_option(parser, 'f', "format", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output format", "FMT");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "FILE");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);

    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Input file", "INPUT");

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

    /* Process file */

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 帮助输出

```
Usage: convert [OPTIONS] INPUT

File format converter
Supports CSV, JSON, XML, and YAML formats

Options:
  -f, --format FMT   Output format
  -o, --output FILE  Output file
  -v, --verbose      Verbose output
  -h, --help         Show this help message
  -V, --version      Show version

Examples:
  convert input.csv -o output.json
  convert --format xml input.json
  convert -v input.csv output.json
```

## 下一步

- [错误处理](./error-handling) —— 处理解析错误
- [API：排版](../api/format) —— 完整 API 参考
