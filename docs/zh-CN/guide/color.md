---
title: 彩色输出
description: 帮助与错误信息的终端彩色输出支持
---

# 彩色输出

optix 支持为帮助信息与错误诊断输出彩色文本。

## 启用彩色

```c
#include <optix/optix.h>

// Enable colored output globally
optix_color_enable(true);

// Disable it (e.g., for piped output)
optix_color_enable(false);
```

当输出流是 TTY 时，彩色默认开启。

## 可用颜色

| 颜色 | 常量 | 说明 |
|------|----------|------|
| 红色 | `OPTIX_COLOR_RED` | 错误信息 |
| 绿色 | `OPTIX_COLOR_GREEN` | 成功提示 |
| 黄色 | `OPTIX_COLOR_YELLOW` | 警告 |
| 蓝色 | `OPTIX_COLOR_BLUE` | 信息 |
| 洋红 | `OPTIX_COLOR_MAGENTA` | 强调 |
| 青色 | `OPTIX_COLOR_CYAN` | 次要文本 |
| 加粗 | `OPTIX_COLOR_BOLD` | 粗体强调 |
| 默认 | `OPTIX_COLOR_DEFAULT` | 恢复默认 |

## 打印彩色文本

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    optix_color_enable(true);

    optix_print_colored(stderr, "Error: ", OPTIX_COLOR_RED);
    optix_print_colored(stderr, "file not found\n", OPTIX_COLOR_DEFAULT);

    optix_print_colored(stdout, "Warning: ", OPTIX_COLOR_YELLOW);
    optix_print_colored(stdout, "deprecated option\n", OPTIX_COLOR_DEFAULT);

    return 0;
}
```

## 直接取 ANSI 转义码

```c
const char *code = optix_color_code(OPTIX_COLOR_RED);
printf("%sRed text%s\n", code, optix_color_code(OPTIX_COLOR_DEFAULT));
```

彩色关闭时、或对 `OPTIX_COLOR_DEFAULT` 取值时，返回空字符串。

## TTY 检测

`optix_print_colored()` 会自动判断输出流是否为 TTY。当输出被管道或重定向到文件时，转义序列会被自动抑制。你也可以用 `optix_color_enable(false)` 显式关闭彩色。
