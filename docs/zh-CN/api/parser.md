---
title: 解析器 API
description: 解析器生命周期与配置函数
---

# 解析器 API

解析器生命周期与配置函数。

## 函数

### `optix_new`

```c
struct optix *optix_new(const char *prog, const char *description);
```

创建新的参数解析器。

**参数：**
- `prog` —— 帮助输出中显示的程序名。为 NULL 时默认使用 "program"。
- `description` —— 帮助中显示的描述。为 NULL 表示不显示。

**返回：** 解析器指针；分配失败返回 NULL。

**示例：**
```c
struct optix *parser = optix_new("myapp", "My application");
```

### `optix_free`

```c
void optix_free(struct optix *parser);
```

释放解析器及其全部关联资源。传入 NULL 也是安全的。

### `optix_set_prog`

```c
void optix_set_prog(struct optix *parser, const char *prog);
```

设置帮助输出中显示的程序名。

### `optix_set_description`

```c
void optix_set_description(struct optix *parser, const char *description);
```

设置帮助输出中显示的描述。

### `optix_set_epilog`

```c
void optix_set_epilog(struct optix *parser, const char *epilog);
```

设置参数列表之后的附注。

### `optix_set_usage`

```c
void optix_set_usage(struct optix *parser, const char *usage);
```

覆盖自动生成的用法行。

### `optix_set_prefix_chars`

```c
void optix_set_prefix_chars(struct optix *parser, const char *chars);
```

设置可选参数的前缀字符（默认 `-`）。

### `optix_set_fromfile_prefix_chars`

```c
void optix_set_fromfile_prefix_chars(struct optix *parser, const char *chars);
```

设置 from-file 展开的前缀字符（例如 `@`）。

## 生命周期

```
optix_new()
    ↓
[configure: add options, set properties]
    ↓
optix_parse()  ← can be called multiple times
    ↓
optix_free()
```

## 线程安全

- 解析器的创建与配置**不是**线程安全的
- 解析器在不被修改的前提下，可以被多个线程解析
- 每个线程应使用自己的 `optix_result`
