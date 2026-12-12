---
title: 排版 API
description: 帮助、用法与版本信息的输出排版 API
---

# 排版 API

帮助输出与版本信息的排版。

## 函数

### `optix_print_help`

```c
void optix_print_help(const struct optix *parser);
```

把完整帮助信息打印到 stdout，包含：

- 程序名与用法行
- 描述
- 各选项分组及其选项
- 附注

### `optix_print_usage`

```c
void optix_print_usage(const struct optix *parser);
```

把单行用法摘要打印到 stdout。

### `optix_print_version`

```c
void optix_print_version(const struct optix *parser);
```

把版本信息打印到 stdout。

## 示例

```c
struct optix *parser = optix_new("myapp", "My application");
optix_set_epilog(parser, "Examples:\n  myapp -o file.txt input.dat");

/* Add options... */

/* Print help manually */
optix_print_help(parser);
```

输出：

```
usage: myapp [-h] [-o OUTPUT] [-v] input

My application

positional arguments:
  input              Input file

options:
  -h, --help         Show this help message and exit
  -o, --output FILE  Output file
  -v, --verbose      Verbose output

Examples:
  myapp -o file.txt input.dat
```

## 注意事项

- 输出写入 stdout
- 输出会按 80 列宽度排版
- Unicode 字符通过显示宽度计算实现正确对齐
- `--help` 选项的帮助信息会自动生成
- 通过 `optix_set_usage()` 设置的用法字符串尚未被格式化器使用；请参阅[当前限制](../guide/usage-guide.md#_30-current-limitations)
