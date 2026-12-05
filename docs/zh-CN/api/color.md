---
title: 彩色输出 API
description: 帮助与错误信息的彩色终端输出支持
---

# 彩色输出 API

帮助与错误信息的彩色终端输出支持。

## 函数

### `optix_color_enable`

```c
void optix_color_enable(bool enable);
```

全局启用或关闭彩色输出。

### `optix_color_enabled`

```c
bool optix_color_enabled(void);
```

查询当前是否已启用彩色输出。

### `optix_color_code`

```c
const char *optix_color_code(optix_color color);
```

取某个颜色对应的 ANSI 转义序列。彩色关闭时、或对 `OPTIX_COLOR_DEFAULT` 取值时返回空字符串。

### `optix_print_colored`

```c
void optix_print_colored(FILE *fp, const char *text, optix_color color);
```

把彩色文本打印到 FILE 流。当输出不是 TTY 时会自动抑制转义序列。

## 枚举

### `optix_color`

| 取值 | 说明 |
|-------|-------------|
| `OPTIX_COLOR_DEFAULT` | 恢复默认 |
| `OPTIX_COLOR_RED` | 红色文本 |
| `OPTIX_COLOR_GREEN` | 绿色文本 |
| `OPTIX_COLOR_YELLOW` | 黄色文本 |
| `OPTIX_COLOR_BLUE` | 蓝色文本 |
| `OPTIX_COLOR_MAGENTA` | 洋红文本 |
| `OPTIX_COLOR_CYAN` | 青色文本 |
| `OPTIX_COLOR_BOLD` | 粗体文本 |
