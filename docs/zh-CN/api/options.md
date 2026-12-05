---
title: 选项 API
description: 创建与配置选项及位置参数
---

# 选项 API

创建与配置选项及位置参数。

## 添加选项

### `optix_add_option`

```c
struct optix_option *optix_add_option(
    struct optix *parser,
    char short_name,
    const char *long_name,
    optix_nargs nargs,
    optix_type type,
    const char *help,
    const char *dest);
```

添加一个可选参数。`short_name` 与 `long_name` 至少要提供一个。

**参数：**
- `short_name` —— 单字符短名（例如 `'v'`），或 0
- `long_name` —— 不带前缀的长名（例如 `"verbose"`），或 NULL
- `nargs` —— 期望的取值个数
- `type` —— 取值类型
- `help` —— 帮助文本
- `dest` —— 目标名称（为 NULL 时自动生成）

**返回：** 供后续配置使用的选项指针；失败返回 NULL。

### `optix_add_positional`

```c
struct optix_option *optix_add_positional(
    struct optix *parser,
    optix_nargs nargs,
    optix_type type,
    const char *help,
    const char *dest);
```

添加一个位置参数。

## 选项配置

### `optix_option_set_default`

```c
void optix_option_set_default(struct optix_option *option,
                                 const char *default_value);
```

设置默认值。

### `optix_option_set_const`

```c
void optix_option_set_const(struct optix_option *option,
                               const char *const_value);
```

为 `STORE_CONST` 动作设置常量值。

### `optix_option_set_choices`

```c
void optix_option_set_choices(struct optix_option *option,
                                 const char **choices,
                                 size_t count);
```

限定可选取值（会同时把类型设为 ENUM）。

### `optix_option_set_required`

```c
void optix_option_set_required(struct optix_option *option,
                                  bool required);
```

标记为必填。

### `optix_option_set_metavar`

```c
void optix_option_set_metavar(struct optix_option *option,
                                 const char *metavar);
```

设置帮助输出中的占位名。

### `optix_option_set_action`

```c
void optix_option_set_action(struct optix_option *option,
                                optix_action action);
```

覆盖默认动作。

### `optix_option_set_callback`

```c
void optix_option_set_callback(struct optix_option *option,
                                  optix_callback_fn callback,
                                  void *data);
```

设置回调函数。

### `optix_option_set_validator`

```c
void optix_option_set_validator(struct optix_option *option,
                                   optix_validate_fn validator);
```

设置自定义校验器。

## 示例

```c
struct optix_option *opt = optix_add_option(
    parser, 'o', "output", OPTIX_NARGS_1,
    OPTIX_TYPE_STRING, "Output file", "output");

optix_option_set_default(opt, "a.out");
optix_option_set_required(opt, true);
optix_option_set_metavar(opt, "FILE");
```
