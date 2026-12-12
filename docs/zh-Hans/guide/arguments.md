---
title: 参数
description: 理解参数类型与配置
---

# 参数

optix 支持两类参数：**选项**（具名标志）与**位置参数**（按位置识别的值）。

## 参数类型一览

| 类型 | 示例 | 说明 |
|------|------|------|
| 选项（Option） | `--verbose`、`-v` | 修改行为的具名标志 |
| 位置参数（Positional） | `input.txt` | 按出现位置识别的值 |

## 定义参数

### 选项

选项可用短名与长名定义：

```c
// Short only
optix_add_option(parser, 'v', NULL, OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);

// Long only
optix_add_option(parser, '\0', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);

// Both
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose mode", NULL);
```

### 位置参数

位置参数按定义顺序识别：

```c
// Required (exactly one)
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "INPUT");

// Optional (zero or one)
optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                        "Output file", "OUTPUT");

// Variable (zero or more)
optix_add_positional(parser, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                        "Additional files", "FILES");
```

## 参数属性

| 属性 | 说明 |
|------|------|
| `dest` | 取值时使用的内部名称 |
| `help` | 帮助文本中显示的描述 |
| `type` | 参数的数据类型 |
| `nargs` | 期望的取值个数 |
| `default` | 未提供时的默认值 |
| `required` | 是否必填 |

## 读取值

```c
struct optix_result *result = optix_parse(parser, argc, argv);

/* String values */
const char *name = optix_get_string(result, "name");

/* Integer values */
int count = optix_get_int(result, "count");

/* Boolean values */
int verbose = optix_get_bool(result, "verbose");

/* Float values */
double ratio = optix_get_float(result, "ratio");
```

## 参数命名

### dest 名称

`dest` 参数决定你如何取到这个值：

```c
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "output_file");

/* Access using dest name */
const char *file = optix_get_string(result, "output_file");
```

### dest 命名规则

- 在所有参数中必须唯一
- 作为 `optix_get_*()` 系列函数的键
- 未提供时会自动生成

## 下一步

- [选项](./options) —— 深入了解选项配置
- [位置参数](./positional) —— 位置参数细节
- [类型](./types) —— 可用的数据类型
