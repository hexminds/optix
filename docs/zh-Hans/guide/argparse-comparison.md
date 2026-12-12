---
title: "argparse 与 getopt 对比"
description: "optix 与 cofyc/argparse、glibc getopt/getopt_long 的对比，附三方速览表，并为每个共同行为与差异给出具体示例。"
---

# argparse 与 getopt 对比

本页把 optix 与两个广泛使用的 C 语言参数解析库进行对比：
[cofyc/argparse](https://github.com/cofyc/argparse) 与 glibc 的
`getopt`/`getopt_long`。optix 与 getopt 的差异另有专页
（[与 getopt 对比](./getopt-comparison)）；本页补充 argparse 这一维度，并汇总三方视角。

三个库分别落在"功能 ↔ 体积"光谱的不同位置：`getopt` 是最小的 POSIX 循环，
`argparse` 是零分配的声明式静态表，optix 是面向生产、带结果对象的构建器。
下文逐一梳理具体差异。

## 速览

| 行为 | getopt / getopt_long | cofyc/argparse | optix |
| --- | --- | --- | --- |
| 是否改写 argv | 是（重排） | 否 | 否 |
| 短选项簇聚 | `-abc` = `-a -b -c` | 开关可簇聚；带值选项吞掉余下字符 | `-abc` = `-a -b -c` |
| 短选项上的 `=` | 保留（`-o=x` → `=x`） | 保留（`-o=x` → `=x`） | 剥离（`x`） |
| 可选值 | `::`（仅紧贴） | 不支持 | `?`（仅紧贴，且必须为该词首字母） |
| 长选项缩写 | 接受唯一前缀 | 不支持 | 拒绝并告警 |
| 负数作为位置参数 | 否（当作选项） | 否（当作未知选项） | 是（数值 token） |
| 未知选项建议 | 无 | 无 | did-you-mean（Levenshtein ≤ 3） |
| 可编程错误码 | 无（`?` / `:`） | 无 | 12 个错误码 |
| 类型转换 / 校验 | 无 | int / float / string / bool，无校验 | 8 种类型 + 校验器 + 范围 |
| 子命令 | 无 | 无（需手动） | 内置 |
| 环境变量 / 配置 / `@file` | 无 | 无 | 内置 |
| 补全 / man page / i18n / JSON | 无 | 无 | 内置 |
| 线程安全 | 否（全局状态） | 单实例否 | `freeze` 之后 |
| 内存分配 | 无 | 无 | 有（自定义分配器 / arena） |
| 代码规模 | 一个函数族 | 两个文件 | 20+ 个源文件 |

## 设计模型与状态

`getopt` 是对全局迭代器（`optind`、`optarg`、`opterr`、`optopt`）的循环。每次调用返回一个字符或状态码，调用方自己维护 `switch`。由于状态是全局的，`getopt` 不可重入，也无法安全地在多线程中解析。

`argparse` 是一张以 `ARGPARSE_END` 结尾的声明式静态表（`struct argparse_option`）。匹配到的值通过 `void *value` 指针直接写入用户变量，写入后可选地触发回调。一次 `argparse_parse` 调用扫描整条命令行。状态保存在 `struct argparse` 实例中，因此单个实例不能跨线程共享，但每个线程可以持有自己的实例。

optix 把解析器（`struct optix`）与结果（`struct optix_result`）分离。先用 `optix_add_option` / `optix_add_positional` / `optix_add_command` 构建解析器，再让 `optix_parse` 返回一个独立的结果对象，按名字查询。正是这种分离让 optix 可重入、可 `freeze` 后并发解析、并按名字取值。

## argv：重排、拷贝还是原样

- `getopt`（GNU 默认）会**重排输入** `argv`，让选项出现在位置参数之前。这会改动调用方的数组，因此不能用于 `const char **` 或只读内存。`POSIXLY_CORRECT`（或 `optstring` 开头加 `+`）会在第一个非选项处停止。
- `argparse` **不修改**原数组；非选项参数被拷贝进 `out` 缓冲区，作为剩余参数列表返回。
- optix **完全不动**原数组。它接受 `const char **`，从左到右扫描，并按声明顺序通过位置游标填充位置参数。

## 短选项：簇聚与 `=`

假设 `-a`、`-b` 是开关，`-o` 必填值：

| 输入 | getopt | argparse | optix |
| --- | --- | --- | --- |
| `-ab` | `-a` 和 `-b` | `-a` 和 `-b`（两者都是开关时）；若 `-a` 带值则 `b` 为其值 | `-a` 和 `-b` |
| `-ofile` | `o` = `file` | `o` = `file` | `o` = `file` |
| `-o file` | `o` = `file` | `o` = `file` | `o` = `file` |
| `-o=file` | `o` = `=file` | `o` = `=file` | `o` = `file` |

有两个差异值得注意：

1. **簇聚。** 三个解析器都会把多个不带值的短选项合并（`-ab`）。在 `argparse` 中，第一个带值的选项会吞掉词的剩余部分，因此带值选项之后不能再跟同一短横线内的其他短选项。
2. **短选项上的 `=`。** 只有 optix 把 `=` 当作短选项的分隔符，所以 `-o=file` 得到 `file`。`getopt` 与 `argparse` 都保留它：`-o=file` 得到 `=file`。

## 可选参数：最大的差异

可选值表示"可有可无"，而不是"带空格必填"。`getopt` 与 optix 都要求值必须**紧贴**，绝不从下一个 token 取。

| 输入 | getopt（`t::`） | argparse | optix（`?`） |
| --- | --- | --- | --- |
| `-t` | 无值 | 不适用 | 无值 |
| `-tfoo` | 值 `foo` | 不适用 | 值 `foo` |
| `-t=foo` | 值 `=foo` | 不适用 | 值 `foo` |
| `--tag` | 无值 | 不适用 | 无值 |
| `--tag=x` | 值 `x` | 不适用 | 值 `x` |
| `--tag x` | 无值，`x` 为位置参数 | 不适用 | 无值，`x` 为位置参数 |

`argparse` 完全没有可选值形式：一个选项要么带值，要么不带值。optix 比 `getopt` 多一条安全规则：带可选值的短选项必须是所在词的**第一个**字母。`-vt`（开关 `v` 后跟可选值 `t`）会以 `OPTIX_ERROR_OPTION_NOT_STANDALONE` 拒绝，因为该簇有两种合理解读。`getopt` 允许这种簇，并隐式地解析它。

对长选项而言，"紧贴"意味着在 `=` 之后。在 `parse_long_option` 中，值只在 `eq ? eq + 1 : NULL` 处设置一次；随后 `OPTIX_NARGS_QUESTION` 分支只把下标越过选项词本身，**从不消费下一个元素**。因此 `--tag x` 会把 `x` 留给下一条规则（通常是位置参数）。这与 GNU 对 `::` 的约定一致。

## 长选项与缩写

| 输入 | getopt_long | argparse | optix |
| --- | --- | --- | --- |
| `--output file` | `file` | `file` | `file` |
| `--output=file` | `file` | `file` | `file` |
| `--out file` | 接受唯一前缀 | 不支持 | 告警 + `OPTIX_ERROR_ABBREVIATED_OPTION` |
| `--co x`（有歧义） | 报错 | 不支持 | `OPTIX_ERROR_AMBIGUOUS_OPTION`，列出候选 |

`getopt_long` 接受长选项的任意唯一前缀。`argparse` 要求完整名称。optix 只接受完整名称，并对前缀给出诊断——既不静默接受，也不静默拒绝：值仍会被消费（因此不会漏进位置参数），但不会被应用。

## `--`、单独的 `-` 与负数

| 输入 | getopt | argparse | optix |
| --- | --- | --- | --- |
| `--` | 结束选项扫描 | 结束选项扫描 | 结束选项扫描 |
| `-` | 位置参数 | 位置参数 | 位置参数 |
| `-5` | 选项 `5`（未知 → 报错） | 未知选项（除非忽略） | 位置参数值 |

负数是 optix 最实用的分歧点。在 `token_is_option` 中，optix 先检查首字符是否为已声明的短选项（声明优先），否则当 token 以 `-` 开头、以数字或 `.` 起首、且整体能解析为数字（`-5`、`-0.5`、`-.5`、`-1e3`）时，把它当作位置参数。`getopt` 和 `argparse` 看到开头的 `-` 都会尝试匹配选项，因此数值输入通常需要显式加 `--`。

## 未知选项与诊断

- `getopt`：固定的 `invalid option -- 'x'` 文本（`opterr=0` 可关闭）。
- `argparse`：固定的 `unknown option` 一类消息加用法说明；没有建议。
- optix：三个层次——用 Levenshtein 距离不超过 3 计算出的 did-you-mean 候选（`unknown option '--nam', did you mean '--name'?`）、歧义前缀的候选列表、以及 `optix_error_code` 枚举中针对每种失败类的类型化错误码。前两者只返回一个 `?` 码；optix 允许程序按具体错误分支处理。

## 类型、校验与溢出

| | getopt | argparse | optix |
| --- | --- | --- | --- |
| 转换 | 无 | `strtol` / `strtof` 写入用户内存；v1.1.0 拒绝 `ERANGE` | 带 `errno` 与范围检查的 `strtol` / `strtoul` |
| 可选值 / 枚举 | 无 | 无 | `OPTIX_TYPE_ENUM` + `choices` |
| 校验器 | 无 | 无 | `optix_validate_fn` |
| 范围 / 模式 | 无 | 无 | `range_min/max`、`pattern` |

`argparse` 用 `strtol` 转换整数、用 `strtof` 转换浮点数；v1.1.0 会对 `ERANGE` 与尾部垃圾字符调用 `argparse_error`，v1.0.0 也会拒绝尾部垃圾字符。optix 使用 `strtol`/`strtoul` 并结合 `errno` 与 `INT_MIN`/`INT_MAX` 边界，越界值通过结果错误码报告，而不是直接退出。两者都不使用 `atoi` 转换。

## 内存与线程安全

- `getopt`：不分配内存，但有全局状态且会改写 argv。
- `argparse`：不分配、无泄漏，但值通过裸 `void *` 指针写入——类型契约由用户自行负责，且一个实例不能并发解析。
- optix：分配结果对象（字符串与数组），但支持自定义分配器与 arena 以约束分配；冻结后的解析器只读、可并发解析，每次调用返回独立结果。

## 子命令

`getopt` 与 `argparse` 都没有内置子命令，调用方需手动重新分派。optix 通过 `optix_add_command` 把完整 `struct optix *` 挂到命令名上；匹配时递归进入子解析器解析，并把子结果合并回父结果，可选地触发成功回调。

## 决策指南

- **`getopt` / `getopt_long`**——适合只需最小、零依赖、接受手写 `switch` 循环并遵循 POSIX 语义的工具。
- **cofyc/argparse**——适合嵌入或受限目标，零分配与小静态表比功能更重要。
- **optix**——适合面向用户的 CLI：需要类型、子命令、校验、Shell 补全、i18n 与高质量诊断，且能接受更大的库和每次解析的小额分配。

一句话总结：`getopt` 是最小的标准选项，`argparse` 是最轻的声明式表，optix 是最完整、最可诊断的。
