---
title: Unicode 支持
description: 参数名、帮助文本与取值的 UTF-8 与 Unicode 支持。
---

# Unicode 支持

optix 对参数名、描述、帮助文本与取值提供完整的 UTF-8 支持。

## 概览

optix 中所有字符串都按 UTF-8 编码处理。库能正确处理：

- 选项名与描述中的多字节 UTF-8 字符
- 全角字符（CJK），确保帮助输出的对齐正确
- 不占显示宽度的零宽字符

## 显示宽度计算

`optix_utf8_strlen` 用于计算 UTF-8 字符串在终端中的显示宽度（以列计）：

```c
#include <optix/optix.h>

size_t width = optix_utf8_strlen("Hello, 世界");
/* Returns 14 (5 ASCII + 1 comma + 1 space + 4 CJK columns) */
```

### 计算规则

- ASCII 字符计 1 列
- CJK（中日韩）字符计 2 列
- 组合字符（重音、变音符号）计 0 列
- 零宽字符计 0 列

## 帮助文本中的 Unicode

```c
struct optix *parser = optix_new("unicode-app", "支持Unicode的应用程序");

optix_add_option(parser, 'n', "name", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "你的名字", "name");
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "输出文件", "output");

optix_print_help(parser);
```

输出：

```
usage: unicode-app [-h] [-n NAME] [-o OUTPUT]

支持Unicode的应用程序

options:
  -n, --name NAME    你的名字
  -o, --output OUTPUT 输出文件
```

## 取值中的 Unicode

optix 会原样保留 UTF-8 取值：

```c
struct optix *parser = optix_new("test", NULL);
optix_add_option(parser, 'n', "name", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, NULL, "name");

const char *argv[] = {"test", "--name", "José García"};
struct optix_result *result = optix_parse(parser, 3, argv);

const char *name = optix_get_string(result, "name");
/* name points to "José García" — UTF-8 preserved */
```

## 跨平台说明

### Windows

在 Windows 上，optix 全程使用 UTF-8。要在 Windows Terminal 中正常显示，请确保：

- 程序以 UTF-8 支持编译
- 终端使用 UTF-8 代码页（`chcp 65001`）

### macOS/Linux

这些平台原生支持 UTF-8，无需额外配置。

## 字符串校验

optix 不校验输入字符串的 UTF-8 合法性。若需要校验，请在把字符串交给解析器之前，用第三方库或自行实现校验。
