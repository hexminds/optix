---
title: 插件系统 API
description: 用于扩展类型体系的自定义类型处理器注册表
---

# 插件系统 API

用于扩展类型体系的自定义类型处理器注册表。

> **注意**：`optix_register_type()` 会存储处理器以供后续使用，但 0.1.0 版本的解析过程不会调用它。请参阅[当前限制](../guide/usage-guide.md#_30-current-limitations)。

## 函数

### `optix_register_type`

```c
int optix_register_type(const char *type_name,
                            optix_type_parse_fn parse_fn);
```

全局注册自定义类型处理器。成功返回 0，失败返回 -1。注册上限 32 个类型。用重复的名字注册会替换原有处理器。

### `optix_unregister_type`

```c
void optix_unregister_type(const char *type_name);
```

移除自定义类型处理器。该类型未注册时不做事。

## 类型

### `optix_type_parse_fn`

```c
typedef bool (*optix_type_parse_fn)(const char *value, void *output,
                                       char *error_buf, size_t error_buf_size);
```

自定义类型的解析回调。成功返回 `true`，出错返回 `false` 并把错误信息写入 `error_buf`。

## 常量

### `OPTIX_TYPE_CUSTOM_BASE`

```c
#define OPTIX_TYPE_CUSTOM_BASE 1000
```

自定义类型标识的基准值。自定义类型应使用大于等于 1000 的 ID，以免与内置类型冲突。
