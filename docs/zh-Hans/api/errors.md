---
title: 错误 API
description: 错误处理与错误字符串工具
---

# 错误 API

错误处理与错误字符串工具。

## 错误码

```c
typedef enum optix_error_code {
    OPTIX_OK = 0,
    OPTIX_ERROR_UNKNOWN,
    OPTIX_ERROR_MISSING_ARGUMENT,
    OPTIX_ERROR_UNEXPECTED_ARGUMENT,
    OPTIX_ERROR_INVALID_VALUE,
    OPTIX_ERROR_TOO_MANY_ARGUMENTS,
    OPTIX_ERROR_AMBIGUOUS_OPTION,
    OPTIX_ERROR_CONFLICT,
    OPTIX_ERROR_OUT_OF_MEMORY,
    OPTIX_ERROR_INVALID_CONFIG
} optix_error_code;
```

## 函数

### `optix_error_string`

```c
const char *optix_error_string(optix_error_code code);
```

把错误码转换为人类可读的字符串。

**返回：** 静态字符串，不得释放。

### `optix_result_error`

```c
const char *optix_result_error(const struct optix_result *result);
```

取解析结果中的详细错误信息。

**返回：** 错误信息字符串；未发生错误时返回 NULL。

### `optix_result_error_code`

```c
optix_error_code optix_result_error_code(const struct optix_result *result);
```

取解析结果中的错误码。

## 示例

```c
struct optix_result *result = optix_parse(parser, argc, argv);
optix_error_code code = optix_result_error_code(result);

if (code != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    fprintf(stderr, "Error code: %s\n", optix_error_string(code));
}

optix_result_free(result);
```

## 错误处理模式

```c
struct optix_result *result = optix_parse(parser, argc, argv);

switch (optix_result_error_code(result)) {
case OPTIX_OK:
    /* Success */
    break;

case OPTIX_ERROR_MISSING_ARGUMENT:
    fprintf(stderr, "Missing argument: %s\n", optix_result_error(result));
    optix_print_usage(parser);
    break;

case OPTIX_ERROR_INVALID_VALUE:
    fprintf(stderr, "Invalid value: %s\n", optix_result_error(result));
    break;

case OPTIX_ERROR_CONFLICT:
    fprintf(stderr, "Conflicting options: %s\n", optix_result_error(result));
    break;

default:
    fprintf(stderr, "Parse error: %s\n", optix_result_error(result));
    break;
}

optix_result_free(result);
```

## 注意事项

- `optix_error_string` 返回的是静态字符串，线程安全
- `optix_result_error` 返回的错误信息归结果对象所有
- 即使发生错误也要释放结果
