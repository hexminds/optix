---
title: 选项 API
description: 创建与配置选项及位置参数
---

# 选项 API

创建与配置选项及位置参数。

## 添加选项

### `optix_add_option`

```c
struct optix_option *optix_add_option(
    struct optix *parser,
    char short_name,
    const char *long_name,
    optix_nargs nargs,
    optix_type type,
    const char *help,
    const char *dest);
```

添加一个可选参数。`short_name` 与 `long_name` 至少要提供一个。

**参数：**
- `short_name` —— 单字符短名（例如 `'v'`），或 0
- `long_name` —— 不带前缀的长名（例如 `"verbose"`），或 NULL
- `nargs` —— 期望的取值个数
- `type` —— 取值类型
- `help` —— 帮助文本
- `dest` —— 目标名称（为 NULL 时自动生成）

**返回：** 供后续配置使用的选项指针；失败返回 NULL。

### 可选参数（`OPTIX_NARGS_QUESTION`）

以 `OPTIX_NARGS_QUESTION` 注册的选项只从同一个 argv 元素取值，从不吞掉下一个元素：

- `-tvalue` 与 `-t=value` 都得到 `value`；`-t` 表示无值；`-t=` 表示空串；`-t==value` 得到 `=value`。
- 长选项写法：`--tag=value`、`--tag=`（空串）、`--tag`（无值）。后面的词不会被消费，所以 `--tag file` 会把 `file` 当作位置参数。
- 所有短选项都把首个 `=` 当作分隔符，因此 `-I=path` 等同于 `-Ipath`；作为独立词给出的值保持原样：`-I =path` 得到 `=path`。
- 这一点与 GNU getopt 不同：getopt 把选项字母之后的整段都当作值，`-t=x` 得到 `"=x"`，`-t==x` 得到 `"==x"`，`-t=` 得到 `"="`。optix 只剥掉开头的一个 `=`，同样输入分别得到 `"x"`、`"=x"`、`""`。零参数选项只接受裸形式：`-a=` 与 `-a=1` 报 `option '-a' does not take an argument`，长选项 `--verbose=1` 报 `option '--verbose' does not take an argument`（`OPTIX_ERROR_UNEXPECTED_ARGUMENT`）。

| 输入 | optix | GNU getopt |
| --- | --- | --- |
| `-t=` | 空串 | `"="` |
| `-t==x` | `"=x"` | `"==x"` |
| `-t=x` | `"x"` | `"=x"` |
| `-a=`（`a` 无参） | `option '-a' does not take an argument` | invalid option `=` |
| `--verbose=1`（无参） | `option '--verbose' does not take an argument` | option does not allow an argument |
| `-I =path` | `"=path"` | `"=path"` |

- 该选项必须是所在词中的第一个选项字母。`-vt` 与 `-vta` 会报 `OPTIX_ERROR_OPTION_NOT_STANDALONE`，因为这类词存在两种都成立的读法。
- `optix_was_given()` 报告目标是否由命令行 token 提供，用于区分「无值」与「从未给出」；默认值、惰性默认、环境变量与配置文件的值都不算「给出」。

单独的 `--` 之后的任何内容都按位置参数处理，包括 `-t`、`-5` 与 `--tag=x`。该终止符结束当前命令行的选项扫描；若出现在响应文件中，则结束该文件中后续内容的选项扫描。

以 `-` 开头的词，只有当其后第一个字母是已声明的短选项时，才按短选项簇解析。若它不指向任何已声明选项，但整个词是一个数字——`-5`、`-0.5`、`-.5`、`-1`、`-1.44`、`-1e3`——则按位置参数处理，因此计数、偏移这类位置参数不必借助 `--` 就能接受负数；`-- -1.44` 是最明确的写法。其余未声明的词保持原诊断：`-q`、`-5x`、`-inf` 报 `OPTIX_ERROR_UNKNOWN`；数字形态的词若没有空闲位置槽，报 `OPTIX_ERROR_UNEXPECTED_ARGUMENT`。若把 `-5`（或 `'1'`）声明为选项，则恢复选项读法，因为显式声明优先。

### `optix_add_positional`

```c
struct optix_option *optix_add_positional(
    struct optix *parser,
    optix_nargs nargs,
    optix_type type,
    const char *help,
    const char *dest);
```

添加一个位置参数。

## 选项配置

### `optix_option_set_default`

```c
void optix_option_set_default(struct optix_option *option,
                                 const char *default_value);
```

设置默认值。

### `optix_option_set_const`

```c
void optix_option_set_const(struct optix_option *option,
                               const char *const_value);
```

为 `STORE_CONST` 动作设置常量值。

### `optix_option_set_choices`

```c
void optix_option_set_choices(struct optix_option *option,
                                 const char **choices,
                                 size_t count);
```

限定可选取值（会同时把类型设为 ENUM）。

### `optix_option_set_required`

```c
void optix_option_set_required(struct optix_option *option,
                                  bool required);
```

标记为必填。

### `optix_option_set_metavar`

```c
void optix_option_set_metavar(struct optix_option *option,
                                 const char *metavar);
```

设置帮助输出中的占位名。

### `optix_option_set_action`

```c
void optix_option_set_action(struct optix_option *option,
                                optix_action action);
```

覆盖默认动作。

### `optix_option_set_callback`

```c
void optix_option_set_callback(struct optix_option *option,
                                  optix_callback_fn callback,
                                  void *data);
```

设置回调函数。

### `optix_option_set_validator`

```c
void optix_option_set_validator(struct optix_option *option,
                                   optix_validate_fn validator);
```

设置自定义校验器。

## 示例

```c
struct optix_option *opt = optix_add_option(
    parser, 'o', "output", OPTIX_NARGS_1,
    OPTIX_TYPE_STRING, "Output file", "output");

optix_option_set_default(opt, "a.out");
optix_option_set_required(opt, true);
optix_option_set_metavar(opt, "FILE");
```
