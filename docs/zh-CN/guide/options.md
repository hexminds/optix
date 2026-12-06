---
title: 选项
description: 配置命令行选项与标志
---

# 选项

选项是修改程序行为的具名标志。它可以是不带值的开关，也可以接收值。

## 选项类型

### 布尔标志

不接受值的开关：

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Enable verbose output", NULL);

// Usage: prog -v or prog --verbose
```

### 带值选项

接受一个值的选项：

```c
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "FILE");

// Usage: prog -o file.txt or prog --output file.txt
```

### 多值选项

接受多个值的选项：

```c
optix_add_option(parser, 'I', "include", OPTIX_NARGS_STAR,
                    OPTIX_TYPE_STRING, "Include paths", "PATH");

// Usage: prog -I path1 -I path2 -I path3
```

## 选项语法

### 短选项

以 `-` 前缀标示的单字符选项：

```bash
prog -v
prog -o file.txt
prog -v -o file.txt
prog -vo file.txt  # -v flag, -o takes file.txt
prog -vofile.txt   # same
```

### 长选项

以 `--` 前缀标示的多字符选项：

```bash
prog --verbose
prog --output file.txt
prog --verbose --output file.txt
```

### 混用

```bash
prog -v --output file.txt
prog --verbose -o file.txt
```

## 选项配置

### 完整示例

```c
optix_add_option(
    parser,
    'o',           // short_name ('\0' for none)
    "output",      // long_name (NULL for none)
    OPTIX_NARGS_1,  // nargs
    OPTIX_TYPE_STRING,  // type
    "Output file path",    // help text
    "FILE"                 // metavar (shown in help)
);
```

### 配置项说明

| 参数 | 说明 | 示例 |
|-----------|-------------|---------|
| `short_name` | 单字符短名 | `'v'` |
| `long_name` | 长选项名 | `"verbose"` |
| `nargs` | 取值个数 | `OPTIX_NARGS_1` |
| `type` | 取值类型 | `OPTIX_TYPE_STRING` |
| `help` | 帮助描述 | `"Enable verbose"` |
| `metavar` | 帮助中的占位名 | `"FILE"` |

## 特殊选项

### 帮助选项

optix 会自动加入 `--help` / `-h`：

```c
// Automatic help is added by default
// Users can invoke it with: prog --help
```

### 版本选项

加入版本标志：

```c
/* Note: optix_set_version() is not available in the API.
   Use optix_set_prog() to set the program name, or handle version separately. */
```

## 进阶用法

### 默认值

```c
// Set default in the option definition
optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Number of iterations", "N");
// Default is 0 if not specified
```

### 必填选项

```c
// Make an option required
struct optix_option *opt = optix_add_option(parser, 'f', "format", OPTIX_NARGS_1,
                             OPTIX_TYPE_STRING, "Output format", "FMT");
optix_option_set_required(opt, true);
```

## 示例：复杂选项

```c
#include <optix/optix.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("build", "Build system");

    optix_add_option(parser, 'j', "jobs", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Number of parallel jobs", "N");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output directory", "DIR");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);
    optix_add_option(parser, 'D', "define", OPTIX_NARGS_STAR,
                        OPTIX_TYPE_STRING, "Preprocessor defines", "KEY=VAL");
    optix_add_option(parser, 'I', "include", OPTIX_NARGS_STAR,
                        OPTIX_TYPE_STRING, "Include directories", "DIR");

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

    int jobs = optix_get_int(result, "jobs");
    const char *output = optix_get_string(result, "output");
    int verbose = optix_get_bool(result, "verbose");

    printf("Building with %d jobs to %s\n", jobs, output ? output : ".");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 下一步

- [位置参数](./positional) —— 位置参数细节
- [类型](./types) —— 可用的数据类型
- [动作](./actions) —— 自定义选项行为
