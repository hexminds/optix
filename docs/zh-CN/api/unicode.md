---
title: Unicode API
description: UTF-8 字符串支持与字符宽度检测
---

# Unicode API

UTF-8 字符串支持与字符宽度检测。

## 函数

### `optix_utf8_strlen`

```c
size_t optix_utf8_strlen(const char *str);
```

取 UTF-8 字符串在终端中的显示宽度（以列计）。会考虑宽字符（CJK、emoji）与零宽字符（组合符号）。

**参数：**
- `str` —— 待测量的 UTF-8 字符串。不得为 NULL。

**返回：** 以列计的显示宽度。

## 注意事项

- optix 中所有字符串处理都感知 UTF-8
- 帮助文本排版在计算对齐时会把宽字符（CJK、emoji）计入
- 显示宽度按 Unicode 东亚宽度语义与零宽语义计算
- 库不校验 UTF-8 序列的合法性；非法序列按单字节处理
- 每个非法字节计 1 列宽度

## 示例

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    printf("ASCII: %zu\n", optix_utf8_strlen("hello"));     /* 5 */
    printf("Accent: %zu\n", optix_utf8_strlen("\xC3\xA9"));  /* 1 (é) */
    printf("CJK: %zu\n", optix_utf8_strlen("\xE4\xB8\xAD")); /* 1 (one CJK code point) */
    return 0;
}
```
