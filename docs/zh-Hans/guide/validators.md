---
title: 校验器
description: 为参数添加自定义校验逻辑
---

# 校验器

校验器用于给参数追加自定义的校验逻辑。

## 基本校验

### 类型校验

optix 会自动校验类型：

```c
optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Port number", "PORT");

// User types: prog --port abc
// Error: "Invalid integer value: 'abc'"
```

### 范围校验

对取值有范围要求时：

```c
optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                    OPTIX_TYPE_INT, "Port number (1-65535)", "PORT");

// Manual validation after parsing
int port = optix_get_int(result, "port");
if (port < 1 || port > 65535) {
    fprintf(stderr, "Port must be between 1 and 65535\n");
    return 1;
}
```

### 内置范围校验器

optix 提供了内置范围校验器，在解析过程中自动校验取值：

```c
#include <optix/optix.h>

// Integer range (1-65535)
struct optix_option *port = optix_add_option(parser, 'p', "port",
    OPTIX_NARGS_1, OPTIX_TYPE_INT, "Port number", "PORT");
optix_option_set_range_int(port, 1, 65535);

// Float range (0.0-1.0)
struct optix_option *ratio = optix_add_option(parser, 'r', "ratio",
    OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Ratio", "RATIO");
optix_option_set_range_float(ratio, 0.0f, 1.0f);

// Glob pattern matching
struct optix_option *file = optix_add_option(parser, 'f', "file",
    OPTIX_NARGS_1, OPTIX_TYPE_STRING, "File name", "FILE");
optix_option_set_pattern(file, "*.txt");
```

### 非空校验

```c
char err[256];
if (!optix_validate_nonempty(value, err, sizeof(err))) {
    fprintf(stderr, "Error: %s\n", err);
}
```

## 自定义校验

### 字符串校验

```c
/* Validate string format */
const char *date = optix_get_string(result, "date");
int year, month, day;
if (sscanf(date, "%d-%d-%d", &year, &month, &day) != 3) {
    fprintf(stderr, "Invalid date format. Use YYYY-MM-DD\n");
    return 1;
}
```

### 邮箱校验

```c
const char *email = optix_get_string(result, "email");
if (strchr(email, '@') == NULL) {
    fprintf(stderr, "Invalid email address\n");
    return 1;
}
```

### 文件校验

```c
const char *path = optix_get_string(result, "file");
FILE *f = fopen(path, "r");
if (f == NULL) {
    fprintf(stderr, "Cannot open file: %s\n", path);
    return 1;
}
fclose(f);
```

## 示例：综合校验

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

int validate_port(int port) {
    return port >= 1 && port <= 65535;
}

int validate_email(const char *email) {
    const char *at = strchr(email, '@');
    if (!at) return 0;
    const char *dot = strrchr(at, '.');
    return dot && dot > at + 1;
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("server", "Server application");

    optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Port number (1-65535)", "PORT");
    optix_add_option(parser, 'H', "host", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Host address", "HOST");
    optix_add_option(parser, 'e', "email", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Admin email", "EMAIL");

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

    /* Validate port */
    int port = optix_get_int(result, "port");
    if (!validate_port(port)) {
        fprintf(stderr, "Error: Port must be between 1 and 65535\n");
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    /* Validate email */
    const char *email = optix_get_string(result, "email");
    if (email && !validate_email(email)) {
        fprintf(stderr, "Error: Invalid email address\n");
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("Server starting on %s:%d\n",
           optix_get_string(result, "host"), port);

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 校验最佳实践

1. **尽早校验** —— 解析完立刻检查取值
2. **错误信息要明确** —— 直接告诉用户哪里不对
3. **用范围约束** —— 为数值参数定义合法区间
4. **检查文件可访问性** —— 使用前确认文件存在
5. **把约束写进帮助** —— 在帮助文本里说明限制

## 下一步

- [参数分组](./groups) —— 归类相关参数
- [错误处理](./error-handling) —— 处理解析错误
- [API：校验器](../api/validators) —— 完整 API 参考
