---
title: 类型
description: 可用的数据类型与类型转换
---

# 类型

optix 内置多种类型，并自动完成转换与校验。

## 内置类型

| 类型 | C 类型 | 示例 | 说明 |
|------|--------|------|------|
| `OPTIX_TYPE_NONE` | `int` | `-v` | 布尔标志（不带值） |
| `OPTIX_TYPE_STRING` | `const char *` | `"hello"` | 字符串 |
| `OPTIX_TYPE_INT` | `int` | `42` | 整数 |
| `OPTIX_TYPE_UINT` | `unsigned int` | `42` | 无符号整数 |
| `OPTIX_TYPE_FLOAT` | `double` | `3.14` | 浮点数 |
| `OPTIX_TYPE_DOUBLE` | `double` | `3.14` | 双精度浮点数 |
| `OPTIX_TYPE_BOOL` | `int` | `true` | 布尔值 |
| `OPTIX_TYPE_ENUM` | `int` | `"json"` | 枚举值 |

## 使用类型

### 字符串

```c
optix_add_option(parser, 'n', "name", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Your name", "NAME");

// Access
const char *name = optix_get_string(result, "name");
```

### 整数

```c
optix_add_option(parser, 'c', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Number of iterations", "N");

// Access
int count = optix_get_int(result, "count");
```

### 浮点数

```c
optix_add_option(parser, 'r', "ratio", OPTIX_NARGS_1,
                    OPTIX_TYPE_FLOAT, "Scaling ratio", "RATIO");

// Access
double ratio = optix_get_float(result, "ratio");
```

### 布尔值

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);

// Access
int verbose = optix_get_bool(result, "verbose");
```

## 类型转换

optix 会把字符串输入自动转换为目标类型：

```c
// User types: prog --count 42
optix_add_option(parser, 'c', "count", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Count", "N");
// Automatically converts "42" to int 42
```

### 转换错误

```c
// User types: prog --count abc
// Result: OPTIX_ERROR_INVALID_VALUE
// Error message: "Invalid integer value: 'abc'"
```

## 类型校验

### 整数校验

```c
// Validates that input is a valid integer
// Rejects: "abc", "12.34", ""
// Accepts: "42", "-5", "0", "1000000"
```

### 浮点数校验

```c
// Validates that input is a valid float
// Rejects: "abc", ""
// Accepts: "3.14", "-1.5", "1e10", "inf", "nan"
```

## 自定义类型

内置支持之外的类型，用字符串接收后自行转换：

```c
optix_add_option(parser, 'd', "date", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Date (YYYY-MM-DD)", "DATE");

// Manual conversion
const char *date_str = optix_get_string(result, "date");
int year, month, day;
if (sscanf(date_str, "%d-%d-%d", &year, &month, &day) != 3) {
    fprintf(stderr, "Invalid date format\n");
    return 1;
}
```

## 示例：类型演示

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("types", "Type demonstration");

    optix_add_option(parser, 's', "string", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "A string value", "STR");
    optix_add_option(parser, 'i', "int", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "An integer value", "N");
    optix_add_option(parser, 'f', "float", OPTIX_NARGS_1,
                        OPTIX_TYPE_FLOAT, "A float value", "F");
    optix_add_option(parser, 'b', "bool", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "A boolean flag", NULL);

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

    printf("String: %s\n", optix_get_string(result, "string"));
    printf("Int: %d\n", optix_get_int(result, "int"));
    printf("Float: %f\n", optix_get_float(result, "float"));
    printf("Bool: %s\n", optix_get_bool(result, "bool") ? "true" : "false");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 下一步

- [动作](./actions) —— 自定义选项行为
- [校验器](./validators) —— 自定义校验逻辑
- [API：选项](../api/options) —— 完整 API 参考
