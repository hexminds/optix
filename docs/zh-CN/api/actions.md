---
title: 动作 API
description: 选项动作决定解析出的值如何存储，以及是否产生副作用
---

# 动作 API

选项动作决定解析出的值如何存储，以及是否产生副作用。

## 可用动作

| 动作 | 说明 |
|--------|-------------|
| `OPTIX_STORE` | 存储取值（默认） |
| `OPTIX_STORE_CONST` | 存储一个常量值 |
| `OPTIX_STORE_TRUE` | 存储 `true`（开关） |
| `OPTIX_STORE_FALSE` | 存储 `false`（开关） |
| `OPTIX_APPEND` | 把取值追加到列表 |
| `OPTIX_COUNT` | 递增计数器 |
| `OPTIX_HELP` | 保留；不打印任何内容并继续解析 |
| `OPTIX_VERSION` | 打印版本并继续解析 |
| `OPTIX_EXTEND` | 用多个取值扩展列表 |

> **注意**：`OPTIX_HELP` 和 `OPTIX_VERSION` 不会退出。请参阅[当前限制](../guide/usage-guide.md#_30-current-limitations)。

## 用法

### Store（默认）

```c
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "output");
```

### Store True / Store False

```c
/* --verbose sets verbose to true */
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose output", "verbose");

/* --no-color sets color to false */
optix_add_option(parser, 0, "no-color", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Disable color", "color");
optix_option_set_action(/* ... */, OPTIX_STORE_FALSE);
```

### Store Const

```c
struct optix_option *opt = optix_add_option(
    parser, 0, "mode", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
    "Special mode", "mode");
optix_option_set_action(opt, OPTIX_STORE_CONST);
optix_option_set_const(opt, "special");
```

### Append

```c
optix_add_option(parser, 'I', "include", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Include path", "includes");
optix_option_set_action(/* ... */, OPTIX_APPEND);

/* -I foo -I bar → includes = ["foo", "bar"] */
```

### Count

```c
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbosity level", "verbose");
optix_option_set_action(/* ... */, OPTIX_COUNT);

/* -v → 1, -vv → 2, -vvv → 3 */
```

### Extend

```c
optix_add_option(parser, 'e', "exclude", OPTIX_NARGS_STAR,
                    OPTIX_TYPE_STRING, "Exclude patterns", "excludes");
optix_option_set_action(/* ... */, OPTIX_EXTEND);

/* --exclude foo bar baz → excludes = ["foo", "bar", "baz"] */
```

### Help / Version

```c
optix_add_option(parser, 'h', "help", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Show help", NULL);
optix_option_set_action(/* ... */, OPTIX_HELP);

optix_add_option(parser, 'V', "version", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Show version", NULL);
optix_option_set_action(/* ... */, OPTIX_VERSION);
```
