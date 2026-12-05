---
title: 位置参数
description: 使用位置参数
---

# 位置参数

位置参数按其在命令行中的位置识别，而不是按名字。

## 基本用法

```c
// A required string argument
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file path", "INPUT");

// Usage: prog input.txt
```

## nargs 配置

### OPTIX_NARGS_1 —— 恰好一个

```c
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "INPUT");

// Usage: prog input.txt ✓
// Usage: prog            ✗ (error)
// Usage: prog a b        ✗ (error)
```

### OPTIX_NARGS_0 —— 零个或一个

```c
optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                        "Output file (default: stdout)", "OUTPUT");

// Usage: prog           ✓ (optional)
// Usage: prog output.txt ✓
// Usage: prog a b        ✗ (error)
```

### OPTIX_NARGS_STAR —— 零个或多个

```c
optix_add_positional(parser, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                        "Additional files", "FILES");

// Usage: prog              ✓ (empty list)
// Usage: prog file1        ✓
// Usage: prog file1 file2  ✓
// Usage: prog file1 file2 file3 ✓
```

## 顺序决定对应关系

位置参数按定义顺序依次对应：

```c
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Source file", "SOURCE");
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Destination file", "DEST");

// Usage: prog src.txt dest.txt
//   SOURCE = "src.txt"
//   DEST = "dest.txt"
```

## 与选项混用

选项可以出现在位置参数之前、之后或中间：

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "INPUT");

// All of these work:
// prog -v input.txt
// prog input.txt -v
// prog input.txt --verbose
```

## 示例：文件处理器

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("processor", "Process files");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);
    optix_add_option(parser, 'f', "force", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Overwrite existing files", NULL);

    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Source file", "SOURCE");
    optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                            "Destination file (default: stdout)", "DEST");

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

    const char *source = optix_get_string(result, "SOURCE");
    const char *dest = optix_get_string(result, "DEST");
    int verbose = optix_get_bool(result, "verbose");

    if (verbose) {
        fprintf(stderr, "Processing %s\n", source);
    }

    if (dest) {
        printf("Copying %s to %s\n", source, dest);
    } else {
        printf("Output from %s\n", source);
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 下一步

- [类型](./types) —— 可用的数据类型
- [校验器](./validators) —— 自定义校验逻辑
- [API：选项](../api/options) —— 完整 API 参考
