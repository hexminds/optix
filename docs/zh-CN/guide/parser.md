---
title: 解析器
description: 配置与使用 optix 解析器
---

# 解析器

解析器是 optix 的核心对象，负责管理参数定义与解析逻辑。

## 创建解析器

```c
struct optix *parser = optix_new("myapp", "My application description");
```

### 参数

| 参数 | 类型 | 说明 |
|------|------|------|
| `prog` | `const char *` | 帮助信息中显示的程序名 |
| `description` | `const char *` | 程序的简短描述 |

### 内存

解析器在堆上分配内存，用完必须释放：

```c
optix_free(parser);
```

## 添加参数

### 选项

```c
// Boolean flag
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Enable verbose mode", NULL);

// String option
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "FILE");

// Integer option
optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Number of iterations", "N");
```

### 位置参数

```c
// Required positional
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file path", "INPUT");

// Optional positional
optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                        "Output file (default: stdout)", "OUTPUT");
```

## 解析

```c
struct optix_result *result = optix_parse(
    parser, argc, argv
);
```

### 返回值

结果对象包含：

- **解析值** —— 通过 `optix_get_*()` 系列函数访问
- **错误信息** —— 通过 `optix_result_error_code()` 检查
- **退出标志** —— 通过 `result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN` 判断

### 错误处理

```c
if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Parse error: %s\n", optix_result_error(result));
    optix_result_free(result);
    optix_free(parser);
    return 1;
}

if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
    // --help or --version was invoked
    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 解析器配置

### 自定义帮助尾部

```c
optix_set_epilog(parser, "Examples:\n  myapp -v input.txt\n  myapp --count 5");
```

### 版本字符串

```c
/* Note: optix_set_version() is not available in the API.
   Use optix_set_prog() to set the program name, or handle version separately. */
```

### 前缀字符

把选项前缀从 `-` 改为 `/`：

```c
optix_set_prefix_chars(parser, "/");
```

## 示例：完整的解析器配置

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    /* Create parser */
    struct optix *parser = optix_new(
        "converter",
        "File format converter"
    );

    /* Configure parser */
    optix_set_epilog(parser,
        "Examples:\n"
        "  converter input.csv -o output.json\n"
        "  converter --format xml input.txt"
    );

    /* Add options */
    optix_add_option(parser, 'f', "format", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output format", "FMT");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "FILE");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);
    optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Suppress output", NULL);

    /* Add positional */
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Input file", "INPUT");

    /* Parse */
    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    /* Handle results */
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

    /* Use parsed values */
    const char *input = optix_get_string(result, "INPUT");
    const char *format = optix_get_string(result, "format");
    const char *output = optix_get_string(result, "output");
    int verbose = optix_get_bool(result, "verbose");

    printf("Converting %s to %s format\n", input, format ? format : "auto");

    /* Cleanup */
    optix_result_free(result);
    optix_free(parser);

    return 0;
}
```

## 下一步

- [参数](./arguments) —— 了解参数类型与配置
- [选项](./options) —— 深入了解选项配置
- [API：解析器](../api/parser) —— 完整 API 参考
