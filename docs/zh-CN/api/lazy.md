---
title: 惰性默认值 API
description: 选项的惰性默认值求值
---

# 惰性默认值 API

选项的惰性默认值求值。

## 函数

### `optix_option_set_lazy_default`

```c
void optix_option_set_lazy_default(struct optix_option *option,
                                      optix_lazy_default_fn fn,
                                      void *user_data);
```

为选项设置惰性默认值函数。在 apply_defaults 阶段（解析之后），对任何未在命令行上显式给出的选项，该函数会被调用。

| 参数 | 说明 |
|-----------|-------------|
| `option` | 要配置的选项 |
| `fn` | 惰性默认函数，传 `NULL` 表示清除 |
| `user_data` | 每次调用 `fn` 时传入的不透明指针 |

## 类型

### `optix_lazy_default_fn`

```c
typedef const char *(*optix_lazy_default_fn)(void *user_data);
```

返回默认值字符串的函数。仅在选项未在命令行上给出时调用。

## 行为说明

- 惰性默认值在解析之后求值
- 选项已被显式给出时，惰性函数不会被调用
- 惰性默认值优先于静态默认值
- 配置文件里的取值优先于惰性默认值（ADR-0006），见[配置 API](config.md#优先级顺序)
- 惰性默认值优先于声明的默认值，且不会设置「已给出」标记
- 把 `fn` 设为 `NULL` 即清除惰性默认值
