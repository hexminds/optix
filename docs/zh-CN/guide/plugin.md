---
title: 插件系统
description: 注册自定义类型处理器，扩展内置类型体系
---

# 插件系统

插件系统允许你注册自定义的类型处理器，扩展内置的类型体系。注册之后，任意解析器都可以使用这些自定义类型。

## 注册自定义类型

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

// Custom parse function for IP addresses
static bool parse_ip(const char *value, void *output,
                     char *error_buf, size_t error_buf_size) {
    int a, b, c, d;
    if (sscanf(value, "%d.%d.%d.%d", &a, &b, &c, &d) != 4 ||
        a < 0 || a > 255 || b < 0 || b > 255 ||
        c < 0 || c > 255 || d < 0 || d > 255) {
        snprintf(error_buf, error_buf_size, "invalid IP address: %s", value);
        return false;
    }
    // Store as a simple struct or string
    *(const char **)output = value;
    return true;
}

int main(int argc, const char **argv) {
    // Register the custom type globally
    optix_register_type("ip", parse_ip);

    struct optix *parser = optix_new("netapp", "Network application");

    // Use the custom type with OPTIX_TYPE_CUSTOM_BASE + offset
    optix_add_option(parser, 'b', "bind", OPTIX_NARGS_1,
                        (optix_type)(OPTIX_TYPE_CUSTOM_BASE),
                        "Bind address", "IP");

    struct optix_result *result = optix_parse(parser, argc, argv);
    // ... use results ...
    optix_result_free(result);
    optix_free(parser);

    // Clean up
    optix_unregister_type("ip");
    return 0;
}
```

## 自定义类型 ID

内置类型占用 0–7 号 ID。自定义类型应从 `OPTIX_TYPE_CUSTOM_BASE`（1000）起编号，以免冲突：

```c
#define OPTIX_TYPE_CUSTOM_BASE 1000
```

## API 参考

### `optix_register_type(type_name, parse_fn)`

全局注册一个自定义类型处理器。

| 参数 | 说明 |
|-----------|-------------|
| `type_name` | 类型名称（内部会复制一份） |
| `parse_fn` | 解析期间调用的解析函数 |

成功返回 `0`，失败返回 `-1`（注册表已满或内存分配失败）。

**注册数量上限：** 32

### `optix_unregister_type(type_name)`

移除一个自定义类型处理器。若该类型未注册，则不做任何事。

## 解析函数签名

```c
typedef bool (*optix_type_parse_fn)(const char *value, void *output,
                                       char *error_buf, size_t error_buf_size);
```

| 参数 | 说明 |
|-----------|-------------|
| `value` | 待解析的字符串 |
| `output` | 存放解析结果的输出缓冲区指针 |
| `error_buf` | 失败时写入错误信息的缓冲区 |
| `error_buf_size` | 错误缓冲区大小 |

成功返回 `true`，失败返回 `false`（并把错误信息写入 `error_buf`）。

## 注意事项

- 自定义类型是全局注册的，不隶属于某个解析器
- 用已存在的名字注册会替换原有处理器
- 自定义类型的注册上限是 32
- 注册过程不是线程安全的
