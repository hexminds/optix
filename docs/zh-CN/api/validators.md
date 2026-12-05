---
title: 校验器 API
description: 为选项添加自定义取值校验
---

# 校验器 API

为选项添加自定义的取值校验。

## 类型

### `optix_validate_fn`

```c
typedef bool (*optix_validate_fn)(const char *value,
                                     char *error_buf,
                                     size_t error_buf_size);
```

自定义校验函数类型。在类型转换之后调用。

**参数：**
- `value` —— 待校验的字符串取值
- `error_buf` —— 失败时写入错误信息的缓冲区
- `error_buf_size` —— 错误缓冲区大小

**返回：** 合法返回 true，校验失败返回 false。

## 函数

### `optix_option_set_validator`

```c
void optix_option_set_validator(struct optix_option *option,
                                   optix_validate_fn validator);
```

为选项设置自定义校验器。

## 示例

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

bool validate_port(const char *value, char *error_buf, size_t error_buf_size) {
    int port = atoi(value);
    if (port < 1 || port > 65535) {
        snprintf(error_buf, error_buf_size,
                 "Port must be between 1 and 65535, got: %s", value);
        return false;
    }
    return true;
}

bool validate_email(const char *value, char *error_buf, size_t error_buf_size) {
    const char *at = strchr(value, '@');
    if (!at || !strchr(at + 1, '.')) {
        snprintf(error_buf, error_buf_size,
                 "Invalid email address: %s", value);
        return false;
    }
    return true;
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("app", "Application");

    struct optix_option *port_opt = optix_add_option(
        parser, 'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT,
        "Port number", "port");
    optix_option_set_validator(port_opt, validate_port);

    struct optix_option *email_opt = optix_add_option(
        parser, 'e', "email", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Email address", "email");
    optix_option_set_validator(email_opt, validate_email);

    struct optix_result *result = optix_parse(parser, argc, argv);
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 注意事项

- 校验器在类型转换与可选取值检查之后运行
- 校验器返回 false 时，解析中止并回报该错误信息
- 错误缓冲区建议至少 256 字节
- 校验器对每个选项调用一次，而不是对多值选项的每个取值都调用
