---
title: "getopt 与 getopt_long 对比"
description: "optix 与 getopt、getopt_long 的相同行为和全部差异，每一项都有可运行示例。"
---

# getopt 与 getopt_long 对比

这个页面面向两种情况：你正在移植现有的 `getopt`/`getopt_long` 程序，或者需要确认一条在其中一个解析器中可用的命令行，在另一个解析器中是否表现一致。下面每个差异都给出了具体命令和两个解析器各自得到的值。配套的 [argparse 与 getopt 对比](./argparse-comparison) 页面补充 cofyc/argparse，并汇总三方视角。

示例假设：

- `-v` / `--verbose` 不带值
- `-o` / `--output` 必须带值
- `-t` / `--tag` 带可选值
- 除非特别说明，`-a` 与 `-b` 是开关

## 不同的起点

`getopt` 是对全局迭代器的循环；`optix` 先声明命令行，再解析到结果对象。

```c
/* getopt_long */
int c;
while ((c = getopt_long(argc, argv, "vo:t::", longopts, NULL)) != -1) {
    switch (c) {
    case 'v': verbose = 1; break;
    case 'o': output = optarg; break;
    case 't': tag = optarg; break;
    case '?': return 1;
    }
}
for (; optind < argc; optind++)
    inputs[input_count++] = argv[optind];
```

```c
/* optix */
struct optix *p = optix_new("prog", NULL);
struct optix_option *verbose =
    optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                     "Verbose output", "verbose");
optix_option_set_action(verbose, OPTIX_STORE_TRUE);
optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                 "Output file", "output");
optix_add_option(p, 't', "tag", OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                 "Tag", "tag");
optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                     "Input files", "inputs");

struct optix_result *r = optix_parse(p, argc, argv);
if (optix_result_error_code(r) != OPTIX_OK) {
    fprintf(stderr, "%s\n", optix_result_error(r));
    return 1;
}
int is_verbose = optix_get_bool(r, "verbose");
const char *output = optix_get_string(r, "output");
const char *tag = optix_get_string(r, "tag");
size_t input_count = optix_get_count(r, "inputs");
```

页面其余部分比较这两个程序接受的命令行语法。

## 一览

| 行为 | getopt / getopt_long | optix |
| --- | --- | --- |
| `-o file`、`-ofile` | 值 `file` | 相同 |
| `--output file`、`--output=file` | 值 `file` | 相同 |
| `-t`、`-tvalue` | 可选值，从不取下一个 token | 相同 |
| `--tag`、`--tag=value` | 可选值，从不取下一个 token | 相同 |
| `-ab 1`（a 是开关，b 必填） | `a` 置位，`b=1` | 相同 |
| `-ba 1`（b 必填） | `b=a`，`1` 是位置参数 | 相同 |
| `--` | 结束选项扫描 | 相同 |
| `-o=file` | `=file` | `file` |
| `-1.44` | 以 `1` 开头的选项词 | 数字时按位置参数处理 |
| `--out` 指向 `--output` | 按唯一前缀接受 | 拒绝 |
| 短选项簇中的可选值选项 | 允许 | 拒绝 |
| 位置参数之后的选项 | GNU 重排，POSIX `+` 停止 | `--` 之前都识别 |
| `-output` | `getopt_long_only` 接受 | 按短选项簇读 |
| 未知选项 | 返回 `?`，循环可继续 | 报错并停止解析 |
| 状态 | 全局 `optind` / `optarg` / `optopt` | 每次解析一个结果对象 |

下面逐节解释所有未标记“相同”的行。

## 行为相同的部分

以下命令在两个解析器中的解释一致。

```bash
prog -o file.txt          # required short value, separate token
prog -ofile.txt           # required short value, attached
prog --output file.txt    # required long value, separate token
prog --output=file.txt    # required long value, after '='
prog -ab 1                # a is a flag, b consumes the next token
prog -ab1                 # a is a flag, b takes the attached 1
prog -ba 1                # b takes "a"; 1 is positional
prog --tag                # optional value absent
prog --tag=release        # optional long value after '='
prog -t                   # optional short value absent
prog -trelease            # optional short value attached
prog -v -- -1.44          # everything after -- is positional
```

另外两种情况结果相同，但报告方式不同：

- `prog --verbose=1` 两者都拒绝。`getopt_long` 返回 `?`；optix 报
  `OPTIX_ERROR_UNEXPECTED_ARGUMENT`，消息为
  `option '--verbose' does not take an argument`。
- 末尾的 `prog --output` 两者都拒绝。`getopt_long` 返回 `?` 或 `:`；optix 报
  `OPTIX_ERROR_MISSING_ARGUMENT`。

必填值会消费下一个 token，即使它看起来像选项：

```bash
prog --output --verbose
```

两个解析器都会把 `--verbose` 当作 output 的值，而不会把它解析成开关。如果确实需要这个名字，请写 `--output=--verbose`，或调整参数顺序。

## 差异 1：短选项上的 `=`

`getopt` 把选项字母之后的全部内容当作值，`=` 对短选项**不是**分隔符。`optix` 会去掉开头的一个 `=`。

| 输入 | getopt | optix |
| --- | --- | --- |
| `-o=file.txt` | `=file.txt` | `file.txt` |
| `-o=x` | `=x` | `x` |
| `-o==x` | `==x` | `=x` |
| `-o=` | `=` | 空串 |
| `-o =file.txt` | `=file.txt` | `=file.txt` |

最后一行是独立 token，两者都不会剥离任何字符。差异只出现在 `=` 紧贴选项词时。同一条规则也适用于可选值：`-t=` 在 getopt 中得到 `"="`，在 optix 中得到空串；`-t=release` 分别得到 `"=release"` 和 `"release"`。

长选项不受影响：`--output=file.txt` 在两者中都得到 `file.txt`，`--output=` 都得到空串。

对于不带值的选项，两者都拒绝紧贴值，但诊断不同：

```bash
prog --verbose=1
# getopt_long: '?' (the option takes no argument)
# optix: OPTIX_ERROR_UNEXPECTED_ARGUMENT

prog -v=1
# getopt: v takes no value, so '?' for the '=' character
# optix: option '-v' does not take an argument
```

如果命令行需要可移植，不要写 `-o=file`；使用 `-o file` 或 `-ofile`，两者都支持。

## 差异 2：负数

使用普通 `optstring` 时，`getopt` 会把 `-` 后的字符当作选项字母，因此负数会以未知选项开始。

`optix` 在以下条件全部满足时把 token 当作位置参数：以 `-` 开头、第一个字符是数字或 `.`、整个 token 能解析为数字，并且该首字符没有声明为短选项。

| 输入 | getopt | optix |
| --- | --- | --- |
| `-1` | 未知选项 `1` | 位置参数 `-1` |
| `-1.44` | 未知选项 `1` | 位置参数 `-1.44` |
| `-.5` | 未知选项 `.` | 位置参数 `-.5` |
| `-1e3` | 未知选项 `1` | 位置参数 `-1e3` |
| `-1x` | 未知选项 `1` | 未知选项 `-1`（不是完整数字） |
| `-- -1.44` | 位置参数 `-1.44` | 位置参数 `-1.44` |

```bash
prog -1.44                 # optix: one positional; getopt: unknown option
prog -- -1.44              # both: one positional
prog -1.44 -1              # optix: two positionals
```

如果程序声明了名为 `1` 的短选项，声明优先：

```c
optix_add_option(p, '1', NULL, OPTIX_NARGS_0, OPTIX_TYPE_NONE, ...);
```

```bash
prog -1                    # optix: option '1', not a positional
```

因此，在 optix 中数字输入通常不需要转义；而 `getopt` 程序往往需要为负数专门说明 `--`。

## 差异 3：长选项缩写

`getopt_long` 接受任何唯一的长选项前缀；`optix` 只接受完整名称，对前缀报错。

假设已声明 `--output` 和 `--verbose`。

| 输入 | getopt_long | optix |
| --- | --- | --- |
| `--out file.txt` | 匹配 `--output`，值 `file.txt` | 警告并记录 `OPTIX_ERROR_ABBREVIATED_OPTION`；值被消费但不应用 |
| `--verb` | 匹配 `--verbose` | 同样的缩写错误 |
| `--out=file.txt` | 匹配 `--output` | 缩写错误；值不应用 |
| `--output file.txt` | 精确匹配 | 精确匹配 |

```bash
prog --out file.txt
# getopt_long: output=file.txt
# optix: warning "option '--out' is abbreviated; use '--output'"
#        OPTIX_ERROR_ABBREVIATED_OPTION, output is not set, parse fails
```

完整选项本应消费的值仍会被消费，因此不会变成位置参数。缩写是硬错误，不是回退。

歧义前缀在两者中都失败，但消息不同。假设声明了 `--color` 和 `--config`：

```bash
prog --co red
# getopt_long: '?' (ambiguous), caller decides how to report it
# optix: OPTIX_ERROR_AMBIGUOUS_OPTION
#        "option '--co' is ambiguous; possibilities: '--color', '--config'"
```

移植提示：如果用户依赖 `--out` 作为简写，请在新接口中保留较短的长名称，或添加显式别名；optix 不会自动推断。

## 差异 4：短选项簇中的可选值选项

`getopt` 允许带可选值的选项出现在短选项簇的任意位置；`optix` 要求它必须是所在词的第**一个**字母。

假设 `-v` 是开关，`-t` 带可选值。

| 输入 | getopt | optix |
| --- | --- | --- |
| `-t` | `t` 无值 | 相同 |
| `-trelease` | `t=release` | 相同 |
| `-vt` | `v` 置位，`t` 无值 | `OPTIX_ERROR_OPTION_NOT_STANDALONE` |
| `-vtrelease` | `v` 置位，`t=release` | `OPTIX_ERROR_OPTION_NOT_STANDALONE` |

```bash
prog -vt
# getopt: v is a flag, t has no value
# optix: error, because "vt" could also be read as t="v"

prog -t -v
# both: t has no value, v is a flag
```

限制的原因是：当字符既可能是开关、又可能是可选值时，`-vt` 存在歧义。若两者都需要，请拆开：

```bash
prog -v -t
```

## 差异 5：位置参数之后的选项

GNU `getopt` 默认重排 `argv`，在位置参数之后继续寻找选项。POSIX 模式（`optstring` 以 `+` 开头，或设置 `POSIXLY_CORRECT`）在第一个位置参数处停止。

`optix` 从不重排 `argv`。固定位置参数（`OPTIX_NARGS_0` 到 `OPTIX_NARGS_3` 以及 `OPTIX_NARGS_QUESTION`）允许选项出现在值之前、之后或中间。贪婪位置参数（`OPTIX_NARGS_STAR` 或 `OPTIX_NARGS_PLUS`）接受同样的位置，并在选项之后继续收集值，因此值的顺序保持不变。

假设 `input.txt` 和 `extra.txt` 是位置参数值。

| 输入 | getopt（GNU） | getopt（POSIX `+`） | optix |
| --- | --- | --- | --- |
| `input.txt -v` | `v` 是选项 | `-v` 是位置参数 | `v` 是选项 |
| `input.txt -- -v` | `-v` 是位置参数 | `-v` 是位置参数 | `-v` 是位置参数 |
| `-v input.txt` | `v` 置位 | `v` 置位 | `v` 置位 |
| `input.txt -v extra.txt`（单个 `STAR`） | `optind` 之后得到两个值 | `-v` 是位置参数 | `[input.txt, extra.txt]`，`v` 置位 |
| `input.txt -- extra.txt`（单个 `STAR`） | 两个值 | 两个值 | 两个值 |

```bash
prog input.txt -v
# GNU getopt: v is an option; argv is permuted
# POSIX getopt: scanning stops at input.txt
# optix: v is an option; argv is untouched

prog input.txt -v extra.txt
# greedy STAR: files = [input.txt, extra.txt]; v is set
```

如果程序依赖 POSIX“在第一个位置参数处停止”的行为，optix 没有对应的单次解析开关。请在需要结束选项扫描的位置使用 `--`。

贪婪位置参数同样遵循顶层分派顺序：值之后的响应文件仍会被展开。但已声明的子命令只在第一个非选项 token 处被识别；位置参数值之后，它就是普通值。要强制按位置参数解析，请使用 `--`。

## 差异 6：单横线长名称

`getopt_long_only` 把 `-output` 当作长选项 `--output`；普通 `getopt` 把它当作短选项簇，optix 也是如此。

假设 `-o` 必须带值，`-v` 是开关。

| 输入 | getopt | getopt_long_only | optix |
| --- | --- | --- | --- |
| `-output file.txt` | `o=utput`；`file.txt` 是位置参数 | `--output=file.txt` | `o=utput`；`file.txt` 是位置参数 |
| `-verbose` | `v` 置位，随后未知 `e` | `--verbose` | `v` 置位，随后未知 `e` |
| `-v` | 开关 | 开关 | 开关 |

```bash
prog -output file.txt
# getopt: o is "utput"; file.txt is a positional
# getopt_long_only: output is "file.txt"
# optix: o is "utput"; file.txt is a positional
```

optix 没有 long-only 模式。长选项请使用两个横线，或显式声明短选项。

## 差异 7：未知选项与歧义选项

`getopt` 返回 `?`，由调用方决定是否继续；循环可以记录错误后继续。`optix` 把第一条诊断存入结果，遇到未知选项时停止解析。

```c
/* getopt: the caller controls continuation and printing */
while ((c = getopt_long(argc, argv, "vo:", longopts, NULL)) != -1) {
    if (c == '?') {
        fprintf(stderr, "invalid option\n");
        return 1;
    }
}
```

```c
/* optix: one check after parsing */
struct optix_result *r = optix_parse(p, argc, argv);
if (optix_result_error_code(r) != OPTIX_OK) {
    fprintf(stderr, "%s\n", optix_result_error(r));
    return 1;
}
```

| 情况 | getopt_long | optix |
| --- | --- | --- |
| 未知选项 | 返回 `?`，调用方打印；`optopt` 保存字母 | `OPTIX_ERROR_UNKNOWN`；消息包含拼写建议 |
| 歧义前缀 | 返回 `?`，除非 `opterr=0` 否则打印消息 | `OPTIX_ERROR_AMBIGUOUS_OPTION`；消息列出候选 |
| 唯一缩写 | 接受 | `OPTIX_ERROR_ABBREVIATED_OPTION`；继续扫描但结果失败 |
| 无参选项带 `=` | 返回 `?` | `OPTIX_ERROR_UNEXPECTED_ARGUMENT` |

只有缩写和歧义路径会继续扫描；未知选项会立即停止。所有情况下都应在 `optix_parse()` 之后检查一次结果，而不是逐 token 判断。

optix 不会自动打印大多数解析错误，而是把消息存入结果，由应用决定是否以及在哪里打印。缩写警告是例外：检测到时会写入 stderr。

## 差异 8：全局状态与结果对象

`getopt` 用全局状态保存 `optind`、`optarg`、`optopt`。嵌套解析或第二次解析需要重置 `optind = 1`（某些平台是 `0`），两个线程也无法安全共用全局迭代器。

`optix` 返回独立的 `optix_result`：

```c
struct optix_result *first = optix_parse(p, argc1, argv1);
struct optix_result *second = optix_parse(p, argc2, argv2);
/* Values are read from each result; no global index is involved. */
```

| getopt | optix |
| --- | --- |
| `optarg` | 按目标键使用 `optix_get_string()` 或类型化 getter |
| `optind` 位置参数循环 | `optix_add_positional()` 加 `optix_get_count()` 和 `optix_get_string_at()` |
| `optopt` | 诊断中的选项名（适用时） |
| `opterr = 0` | 不打印 `optix_result_error()`；消息仍会保存 |
| 重置 `optind = 1` | 不需要；每次解析有自己的结果 |

`getopt` 可能重排 `argv`；optix 从不修改数组或字符串。

## 差异 9：重复选项与校验

`getopt` 每次出现都返回一次，累计需要手工处理；`optix` 可以在结果中累计。

```bash
prog -vvv
```

```c
/* getopt */
case 'v': verbose_count++; break;

/* optix: OPTIX_COUNT */
int verbose_count = optix_get_int(r, "verbose");
```

```bash
prog -I include -I vendor
```

```c
/* optix: OPTIX_APPEND */
size_t count = optix_get_count(r, "include");
for (size_t i = 0; i < count; i++)
    printf("%s\n", optix_get_string_at(r, "include", i));
```

类型与校验不属于 `getopt`：

```bash
prog --count abc
# getopt: optarg = "abc"; atoi() silently yields 0 unless you check
# optix: OPTIX_TYPE_INT rejects it with OPTIX_ERROR_INVALID_VALUE
```

optix 还支持必填选项、枚举、范围校验、环境变量回退、配置文件、响应文件、子命令，以及 help/JSON/manpage 输出；这些都需要 `getopt` 应用自行实现。

## 替换 getopt 循环

页面开头的两个程序在常见场景下行为等价。映射关系如下：

| getopt / getopt_long | optix |
| --- | --- |
| `getopt_long()` 加 `switch` | `optix_add_option()`，再 `optix_parse()` 和 `optix_get_*()` |
| `optarg` | 按目标键取值 |
| `optind` 位置参数循环 | `optix_add_positional()` 加类型化 getter |
| `getopt` 返回 `'?'` 或 `':'` | `optix_result_error_code()` 和 `optix_result_error()` |
| 手工处理重复选项 | `OPTIX_APPEND` 或 `OPTIX_COUNT` |
| 手工范围检查 | `OPTIX_TYPE_*`、枚举、校验器 |
| `getenv()` 回退 | `optix_option_set_env()` 和 `optix_load_config()` |
| 手写 usage 文本 | `optix_print_help()`（可选；不会自动生成 `-h`） |
| 第二次解析前重置 `optind = 1` | 每次解析一个结果，无需重置 |

移植检查清单：

1. 声明每个短名称和长名称；没有缩写回退。
2. 如果命令行需要可移植，把 `-o=value` 改成 `-o value` 或 `-ovalue`。
3. 只有当负数位置值可能与已声明的数字短选项冲突时，才需要在其前面加 `--`。
4. 把每个 `case` 改成目标键加 getter。
5. 把手工累计改成 `OPTIX_COUNT` 或 `OPTIX_APPEND`。
6. 把 `opterr` 处理改成一次 `optix_result_error()` 检查。
7. 不要依赖 `getopt_long_only` 或 POSIX 的“首个位置参数处停止”。

## 错误码映射

| getopt 结果 | optix 错误 |
| --- | --- |
| 未知选项返回 `?` | `OPTIX_ERROR_UNKNOWN` |
| 歧义前缀返回 `?` | `OPTIX_ERROR_AMBIGUOUS_OPTION` |
| 缺少值返回 `?` 或 `:` | `OPTIX_ERROR_MISSING_ARGUMENT` |
| 无参选项带值返回 `?` | `OPTIX_ERROR_UNEXPECTED_ARGUMENT` |
| 接受唯一前缀 | `OPTIX_ERROR_ABBREVIATED_OPTION` |
| 可选值选项不在簇首 | `OPTIX_ERROR_OPTION_NOT_STANDALONE` |

`getopt` 返回字符，消息由调用方负责；`optix` 返回稳定错误码并保存消息，两者都可以在一次解析后从结果中取得。

## 相关文档

- [选项](./options) — `=` 规则的详细说明
- [错误处理](./error-handling) — 读取和打印诊断
- [API：选项](../api/options) — 选项注册与语法
- [完整使用指南](./usage-guide) — 完整语法矩阵
