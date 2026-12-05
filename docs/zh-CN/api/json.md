---
title: JSON 导出 API
description: 不依赖外部库的 schema 与取值导出
---

# JSON 导出 API

不依赖任何外部库导出 schema 与解析取值。

## 函数

### `optix_export_json_schema`

```c
int optix_export_json_schema(const struct optix *parser, FILE *fp);
```

把解析器 schema 以 JSON 写入 FILE 流。成功返回 0，失败返回 -1。

### `optix_export_json_schema_file`

```c
int optix_export_json_schema_file(const struct optix *parser,
                                     const char *filename);
```

把解析器 schema 以 JSON 写入文件。成功返回 0，失败返回 -1。

### `optix_export_json_values`

```c
int optix_export_json_values(const struct optix_result *result,
                                FILE *fp);
```

把解析出的值以 JSON 写入 FILE 流。成功返回 0，失败返回 -1。

### `optix_export_json_values_file`

```c
int optix_export_json_values_file(const struct optix_result *result,
                                     const char *filename);
```

把解析出的值以 JSON 写入文件。成功返回 0，失败返回 -1。
