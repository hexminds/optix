---
title: 内置校验器 API
description: 用于范围检查与模式匹配的内置校验器
---

# 内置校验器 API

用于范围检查与模式匹配的内置校验器。

## 范围校验器

### `optix_validate_int_range`

```c
bool optix_validate_int_range(const char *value, char *error_buf,
                                 size_t error_buf_size);
```

整数范围校验器。检查解析后的整数值是否落在通过 `optix_option_set_range_int()` 为该选项配置的范围内。合法返回 true。

### `optix_validate_float_range`

```c
bool optix_validate_float_range(const char *value, char *error_buf,
                                   size_t error_buf_size);
```

浮点数范围校验器。检查解析后的浮点值是否落在通过 `optix_option_set_range_float()` 为该选项配置的范围内。合法返回 true。

## 模式校验器

### `optix_validate_pattern`

```c
bool optix_validate_pattern(const char *value, char *error_buf,
                               size_t error_buf_size);
```

基于 glob 风格匹配的模式校验器。支持 `?`（任意单个字符）与 `*`（任意序列）。模式取自通过 `optix_option_set_pattern()` 设置的选项字段。合法返回 true。

## 便捷配置函数

### `optix_option_set_range_int`

```c
void optix_option_set_range_int(struct optix_option *option,
                                   int min_val, int max_val);
```

配置整数范围约束，并挂上对应的范围校验器。

### `optix_option_set_range_float`

```c
void optix_option_set_range_float(struct optix_option *option,
                                     float min_val, float max_val);
```

配置浮点数范围约束，并挂上对应的范围校验器。

### `optix_option_set_pattern`

```c
void optix_option_set_pattern(struct optix_option *option,
                                 const char *pattern);
```

配置 glob 模式约束，并挂上模式校验器。

## 非空校验器

### `optix_validate_nonempty`

```c
bool optix_validate_nonempty(const char *value, char *error_buf,
                                size_t error_buf_size);
```

校验字符串非空。字符串有内容时返回 true。
