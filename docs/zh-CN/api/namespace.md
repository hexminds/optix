---
title: 命名空间 / 结果 API
description: 解析参数并从结果中读取带类型的值
---

# 命名空间 / 结果 API

解析参数，以及读取解析出的值。

## 解析

### `optix_parse`

```c
struct optix_result *optix_parse(struct optix *parser,
                                       int argc,
                                       const char **argv);
```

解析命令行参数。

**返回：** 解析结果。调用方必须用 `optix_result_free()` 释放。

### `optix_result_free`

```c
void optix_result_free(struct optix_result *result);
```

释放解析结果。传入 NULL 也是安全的。

## 标量取值

### `optix_get_string`

```c
const char *optix_get_string(const struct optix_result *result,
                                const char *dest);
```

取字符串值。未设置时返回 NULL。

### `optix_get_int`

```c
int optix_get_int(const struct optix_result *result, const char *dest);
```

取整数值。未设置时返回 0。

### `optix_get_uint`

```c
unsigned int optix_get_uint(const struct optix_result *result,
                               const char *dest);
```

取无符号整数。未设置时返回 0。

### `optix_get_float`

```c
float optix_get_float(const struct optix_result *result,
                         const char *dest);
```

取 float 值。未设置时返回 0.0f。

### `optix_get_double`

```c
double optix_get_double(const struct optix_result *result,
                           const char *dest);
```

取 double 值。未设置时返回 0.0。

### `optix_get_bool`

```c
bool optix_get_bool(const struct optix_result *result, const char *dest);
```

取布尔值。未设置时返回 false。

### `optix_get_enum`

```c
const char *optix_get_enum(const struct optix_result *result,
                              const char *dest);
```

取枚举字符串值。未设置时返回 NULL。

## 数组取值

### `optix_get_count`

```c
size_t optix_get_count(const struct optix_result *result,
                          const char *dest);
```

取多值选项的取值个数。

### `optix_get_string_at`

```c
const char *optix_get_string_at(const struct optix_result *result,
                                   const char *dest,
                                   size_t index);
```

取指定下标的字符串。

### `optix_get_int_at`

```c
int optix_get_int_at(const struct optix_result *result,
                        const char *dest,
                        size_t index);
```

取指定下标的整数。

## 示例

```c
struct optix_result *result = optix_parse(parser, argc, argv);

if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    optix_result_free(result);
    return 1;
}

const char *name = optix_get_string(result, "name");
int count = optix_get_int(result, "count");
bool verbose = optix_get_bool(result, "verbose");

optix_result_free(result);
```
