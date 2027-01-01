---
title: 完整使用指南
description: 从安装到高级扩展，逐功能给出经过验证的完整示例
---

# 完整使用指南

本指南是 [API 参考](../api/overview) 的实操 companion。下面每个示例都使用本版本真实实现的公开 API，每段 C 示例都是可以编译运行的完整程序。

> [!IMPORTANT]
> optix **不会**自动添加 `-h` / `--help`。请自行注册帮助选项并调用 `optix_print_help()`，参见[帮助、用法与版本输出](#帮助、用法与版本输出)。

## 目录

- [完整使用指南](#完整使用指南)
  - [目录](#目录)
  - [1. 安装与链接](#1-安装与链接)
    - [从源码使用 CMake](#从源码使用-cmake)
    - [作为项目依赖](#作为项目依赖)
  - [2. 五步生命周期](#2-五步生命周期)
  - [3. 选项与参数语法](#3-选项与参数语法)
  - [4. 位置参数](#4-位置参数)
  - [5. 类型与取值](#5-类型与取值)
  - [6. 动作](#6-动作)
  - [7. 默认值、必填项与枚举选项](#7-默认值必填项与枚举选项)
  - [9. 参数组与互斥组](#9-参数组与互斥组)
  - [10. 子命令](#10-子命令)
  - [11. 回调](#11-回调)
  - [帮助、用法与版本输出](#帮助用法与版本输出)
  - [13. 错误处理](#13-错误处理)
  - [15. 响应文件](#15-响应文件)
  - [17. Unicode](#17-unicode)
  - [18. 自定义分配器](#18-自定义分配器)
  - [25. 国际化](#25-国际化)
  - [28. 版本查询](#28-版本查询)
  - [29. 测试解析器](#29-测试解析器)
  - [30. 当前限制](#30-当前限制)
  - [31. 与 getopt 和 getopt\_long 的差异](#31-与-getopt-和-getopt_long-的差异)
  - [下一步](#下一步)

## 1. 安装与链接

### 从源码使用 CMake

```bash
git clone https://github.com/hexminds/optix.git
cmake -S optix -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake --install build --prefix /path/to/prefix
```

### 作为项目依赖

```cmake
include(FetchContent)
FetchContent_Declare(optix
  GIT_REPOSITORY https://github.com/hexminds/optix.git
  GIT_TAG v0.1.0)
FetchContent_MakeAvailable(optix)

target_link_libraries(myapp PRIVATE optix::static)  # 动态库用 optix::optix
```

安装后可以用 `find_package`：

```cmake
find_package(optix CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE optix::optix)   # 动态库
# target_link_libraries(myapp PRIVATE optix::static) # 静态库
```


统一头文件是 `<optix/optix.h>`；C++ 消费方直接以 `extern "C"` 链接包含该头文件。

## 2. 五步生命周期

所有程序都遵循同一流程：创建解析器、定义参数、解析、读取值、释放两个对象。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  /* 1. 创建 */
  struct optix *parser = optix_new("copy", "Copy one file");

  /* 2. 定义 */
  struct optix_option *verbose =
      optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Enable verbose output", "verbose");
  optix_option_set_action(verbose, OPTIX_STORE_TRUE);
  optix_add_option(parser, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Output file", "output");
  optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Input file", "input");

  /* 3. 解析 */
  struct optix_result *result = optix_parse(parser, argc, argv);
  if (!result) {
    optix_free(parser);
    return 1;
  }
  if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    optix_result_free(result);
    optix_free(parser);
    return 1;
  }

  /* 4. 读取 */
  const char *input = optix_get_string(result, "input");
  const char *output = optix_get_string(result, "output");
  printf("input=%s output=%s verbose=%s\n",
         input ? input : "(none)",
         output ? output : "(none)",
         optix_get_bool(result, "verbose") ? "true" : "false");

  /* 5. 释放 */
  optix_result_free(result);
  optix_free(parser);
  return 0;
}
```

```bash
./copy -v -o out.txt in.txt
# input=in.txt output=out.txt verbose=true
```

`optix_add_option()` / `optix_add_positional()` 的最后一个参数是 `optix_get_*()` 使用的**结果键名**，不是帮助信息中的占位符。如需不同的占位符，请调用 `optix_option_set_metavar()`。

## 3. 选项与参数语法

选项可以只有短名、只有长名，或两者都有。没有短名传 `0`，没有长名传 `NULL`。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("syntax", "Option syntax demo");

  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose output", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);
  struct optix_option *o =
      optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Output file", "output");
  optix_option_set_metavar(o, "FILE");
  optix_add_option(p, 0, "color", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Color mode", "color"); /* 只有长名 */

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  printf("verbose=%d output=%s color=%s\n",
         optix_get_bool(r, "verbose"),
         optix_get_string(r, "output") ? optix_get_string(r, "output") : "-",
         optix_get_string(r, "color") ? optix_get_string(r, "color") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./syntax -o out.txt --color=auto -v
./syntax -v -o out.txt
./syntax -v --color auto
./syntax -- -o             # -- 之后全部按位置参数处理
```

- 长选项支持 `--name=value` 写法。
- 单独的 `--` 会结束选项扫描：它之后的内容全部按位置参数处理，即使写成 `-t`、`-5` 或 `--tag=x` 也一样。
- 整个词是一个数字、且其后第一个字母不是已声明短选项时，不加 `--` 也按位置参数处理：`-5`、`-0.5`、`-.5`、`-1`、`-1.44`、`-1e3` 都能填充位置槽；`-- -1.44` 是最明确的写法。拼写错误仍然报错（`-q`、`-5x`、`-inf`）；没有空闲位置槽时数字报 `unexpected positional argument`；把 `'1'` 声明为短选项会恢复选项读法。
- 短选项可以合并（`-vv`）；带值的短选项支持 `-oFILE`。
- 在短选项簇中，第一个需要值的字母会吞掉本词剩余部分；如果它位于词尾，则取下一个 token。设 `-a` 无值、`-b FILE` 带值，则 `-ab 1`、`-ab1`、`-ab=1` 都会置位 `a` 并把 `1` 存入 `b`。若 `-b` 在前，`-ba 1` 会把 `a` 存入 `b`，并让 `1` 成为位置参数。词尾带值选项若没有下一个 token，报 `option requires an argument`。
- 带 `OPTIX_NARGS_QUESTION` 的选项不参与合并：它必须是所在词中的第一个选项字母，取词内剩余部分（或 `=` 之后的文本），且从不吞掉下一个 token。`-t` 表示无值，`-t=` 表示空串，`-vt` 会报 `OPTIX_ERROR_OPTION_NOT_STANDALONE`。
- 零参数选项如果使用默认的 `OPTIX_STORE` 动作，并不会自动变成布尔 `true`；请显式设置 `OPTIX_STORE_TRUE`（或 `OPTIX_COUNT`）。这类选项只接受裸形式：`--verbose=1` 和 `-v=1` 会报 `OPTIX_ERROR_UNEXPECTED_ARGUMENT`。

下表列出全部写法，假设 `-v` 是开关，`-o`/`-b` 带值，`-t`/`--tag` 带可选值：

| 形式 | 含义 | 示例 |
| --- | --- | --- |
| `-v` | 短选项开关 | `-v` |
| `-o FILE` | 短选项，值在下一个 token | `-o out.txt` |
| `-oFILE` | 短选项，值紧贴在本词后 | `-oout.txt` |
| `-o=FILE` | 短选项，剥掉一个前导 `=` | `-o=out.txt` 得到 `out.txt` |
| `-ab 1` / `-ab1` / `-ab=1` | 选项簇；词尾带值选项得到 `1` | `a` 置位，`b=1` |
| `--output FILE` | 长选项，值在下一个 token | `--output out.txt` |
| `--output=FILE` | 长选项，值用 `=` 连接 | `--output=out.txt` |
| `--tag` / `--tag=` / `--tag=FILE` | 长选项可选值：无值、空串、`FILE` | `--tag=auto` |
| `-t` / `-tFILE` / `-t=` | 短选项可选值：无值、紧贴、空串 | `-tauto` |
| `--` | 结束选项扫描 | `-- -5` |
| `--verbose=1` | 零参数选项带紧贴文本：拒绝 | `OPTIX_ERROR_UNEXPECTED_ARGUMENT` |
| `-1`、`-1.44` | 未声明 `'1'` 时的负位置参数 | `prog -1.44` |
| `prog input.txt -v` | 位置参数之后的选项（GNU 风格） | `v` 置位 |

名称查找先于数字规则：声明 `-1` 或 `-o` 会改变对应 token 的读法。

## 4. 位置参数

位置参数按注册顺序消费。`OPTIX_NARGS_1` 表示必填；`OPTIX_NARGS_QUESTION` 和 `OPTIX_NARGS_STAR` 表示可选。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("files", "Positional arguments demo");
  optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Source file", "src");
  optix_add_positional(p, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                       "Destination file", "dst");
  optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING,
                       "Extra files", "extra");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  const char *dst = optix_get_string(r, "dst");
  printf("src=%s dst=%s\n", optix_get_string(r, "src"), dst ? dst : "(none)");
  size_t n = optix_get_count(r, "extra");
  for (size_t i = 0; i < n; i++) {
    printf("extra[%zu]=%s\n", i, optix_get_string_at(r, "extra", i));
  }
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./files a.txt b.txt c.txt d.txt
# src=a.txt dst=b.txt
# extra[0]=c.txt
# extra[1]=d.txt
```

`OPTIX_NARGS_STAR` 和 `OPTIX_NARGS_PLUS` 是贪婪的：选项、`--` 或响应文件可以出现在值之间，槽位随后继续收集下一个值。贪婪位置参数应声明在所有固定位置参数之后；注册在它之后的位置参数无法被填充。子命令只在第一个非选项 token 处被识别；位置参数值之后，它就是普通值。

## 5. 类型与取值

| 类型 | 取值函数 | 可接受的值 |
| --- | --- | --- |
| `OPTIX_TYPE_NONE` | `optix_get_bool` | 无值；配合 `OPTIX_STORE_TRUE` |
| `OPTIX_TYPE_STRING` | `optix_get_string` | 任意 UTF-8 字节 |
| `OPTIX_TYPE_INT` | `optix_get_int` | 有符号十进制 |
| `OPTIX_TYPE_UINT` | `optix_get_uint` | 无符号十进制 |
| `OPTIX_TYPE_FLOAT` | `optix_get_float` | 浮点数 |
| `OPTIX_TYPE_DOUBLE` | `optix_get_double` | 浮点数 |
| `OPTIX_TYPE_BOOL` | `optix_get_bool` | `true/false`、`1/0`、`yes/no`、`on/off` |
| `OPTIX_TYPE_ENUM` | `optix_get_enum` | 配置好的枚举值之一 |

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("types", "Type demo");

  struct optix_option *flag =
      optix_add_option(p, 'f', "flag", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Boolean switch", "flag");
  optix_option_set_action(flag, OPTIX_STORE_TRUE);
  optix_add_option(p, 's', "str", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "String", "str");
  optix_add_option(p, 'i', "int", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Integer", "int");
  optix_add_option(p, 'u', "uint", OPTIX_NARGS_1, OPTIX_TYPE_UINT, "Unsigned", "uint");
  optix_add_option(p, 'r', "ratio", OPTIX_NARGS_1, OPTIX_TYPE_FLOAT, "Float", "ratio");
  optix_add_option(p, 'd', "double", OPTIX_NARGS_1, OPTIX_TYPE_DOUBLE, "Double", "double");
  optix_add_option(p, 'b', "bool", OPTIX_NARGS_1, OPTIX_TYPE_BOOL, "Bool", "bool");

  const char *choices[] = {"json", "csv", "text"};
  struct optix_option *fmt =
      optix_add_option(p, 'F', "format", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Format", "format");
  optix_option_set_choices(fmt, choices, 3);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  printf("flag=%d str=%s int=%d uint=%u\n",
         optix_get_bool(r, "flag"),
         optix_get_string(r, "str") ? optix_get_string(r, "str") : "-",
         optix_get_int(r, "int"), optix_get_uint(r, "uint"));
  printf("ratio=%.2f double=%.3f bool=%d format=%s\n",
         optix_get_float(r, "ratio"), optix_get_double(r, "double"),
         optix_get_bool(r, "bool"),
         optix_get_enum(r, "format") ? optix_get_enum(r, "format") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./types -f -s hello -i -42 -u 7 -r 0.5 -d 3.14159 -b yes -F json
# flag=1 str=hello int=-42 uint=7
# ratio=0.50 double=3.142 bool=1 format=json
```

## 6. 动作

动作决定选项被匹配时发生什么。

| 动作 | 效果 | 读取方式 |
| --- | --- | --- |
| `OPTIX_STORE` | 存储值（默认） | 对应 getter |
| `OPTIX_STORE_CONST` | 存储 `optix_option_set_const()` 设置的常量 | `optix_get_string` |
| `OPTIX_STORE_TRUE` | 设为布尔真 | `optix_get_bool` |
| `OPTIX_STORE_FALSE` | 设为布尔假 | `optix_get_bool` |
| `OPTIX_APPEND` | 每次出现追加到列表 | `optix_get_count` / `optix_get_string_at` |
| `OPTIX_COUNT` | 每次出现计数器加一 | `optix_get_int` |
| `OPTIX_EXTEND` | 把多值参数展开追加 | `optix_get_count` |
| `OPTIX_HELP` | 保留；当前不打印帮助 | 见第 12 节和[第 30 节](#_30-当前限制) |
| `OPTIX_VERSION` | 打印库版本，但不会终止解析 | 见第 12 节和[第 30 节](#_30-当前限制) |

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("actions", "Action demo");

  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);
  struct optix_option *q =
      optix_add_option(p, 'q', "quiet", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Quiet", "quiet");
  optix_option_set_action(q, OPTIX_STORE_FALSE);
  struct optix_option *c =
      optix_add_option(p, 'c', "color", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Color mode", "color");
  optix_option_set_action(c, OPTIX_STORE_CONST);
  optix_option_set_const(c, "always");
  struct optix_option *d =
      optix_add_option(p, 'd', "debug", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Debug level", "debug");
  optix_option_set_action(d, OPTIX_COUNT);
  struct optix_option *I =
      optix_add_option(p, 'I', "include", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Include path", "include");
  optix_option_set_action(I, OPTIX_APPEND);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  printf("verbose=%d quiet=%d color=%s debug=%d\n",
         optix_get_bool(r, "verbose"), optix_get_bool(r, "quiet"),
         optix_get_string(r, "color") ? optix_get_string(r, "color") : "-",
         optix_get_int(r, "debug"));
  size_t n = optix_get_count(r, "include");
  for (size_t i = 0; i < n; i++) {
    printf("include[%zu]=%s\n", i, optix_get_string_at(r, "include", i));
  }
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./actions -v -ddd -I /src -I /usr/include --color
# verbose=1 quiet=0 color=always debug=3
# include[0]=/src
# include[1]=/usr/include
```

## 7. 默认值、必填项与枚举选项

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("config", "Constraint demo");

  struct optix_option *out =
      optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Output file", "output");
  optix_option_set_default(out, "result.txt");
  optix_option_set_metavar(out, "FILE");

  struct optix_option *token =
      optix_add_option(p, 't', "token", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "API token", "token");
  optix_option_set_required(token, true);

  const char *modes[] = {"fast", "safe", "exact"};
  struct optix_option *mode =
      optix_add_option(p, 'm', "mode", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Mode", "mode");
  optix_option_set_choices(mode, modes, 3);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("output=%s token=%s mode=%s\n",
         optix_get_string(r, "output"), optix_get_string(r, "token"),
         optix_get_enum(r, "mode") ? optix_get_enum(r, "mode") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./config --token abc --mode safe
# output=result.txt token=abc mode=safe
./config --token abc --mode wrong
# Error: invalid choice 'wrong' (choose from fast, safe, exact)
```

# name=app-a level=5 file=out.txt
./validators --name app-a --level 50 --file out.txt
# Error: value 50 out of range [1, 10]
```

另外还有 `optix_option_set_range_float()` 和 `optix_validate_nonempty()`。

## 9. 参数组与互斥组

参数组只影响帮助信息排版；互斥组会限制组内选项最多出现一个。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("groups", "Group demo");

  struct optix_group *io = optix_add_group(p, "I/O options", "Input and output");
  struct optix_option *in =
      optix_add_option(p, 'i', "input", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Input file", "input");
  struct optix_option *out =
      optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Output file", "output");
  optix_group_add_option(io, in);
  optix_group_add_option(io, out);

  struct optix_mutex *m = optix_add_mutex(p, NULL);
  struct optix_option *fast =
      optix_add_option(p, 'f', "fast", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Fast mode", "fast");
  optix_option_set_action(fast, OPTIX_STORE_TRUE);
  struct optix_option *slow =
      optix_add_option(p, 's', "slow", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Slow mode", "slow");
  optix_option_set_action(slow, OPTIX_STORE_TRUE);
  optix_mutex_add_option(m, fast);
  optix_mutex_add_option(m, slow);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("fast=%d slow=%d\n", optix_get_bool(r, "fast"), optix_get_bool(r, "slow"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./groups -i a.txt -f
# fast=1 slow=0
./groups -f -s
# Error: conflicting options in mutually exclusive group
```

## 10. 子命令

每个子命令拥有自己的解析器，其解析结果会复制到父结果中。

```c
#include <optix/optix.h>
#include <stdio.h>

static int did_commit = 0;
static int did_push = 0;

static void on_commit(struct optix *parser, void *data)
{
  (void)parser;
  (void)data;
  did_commit = 1;
}

static void on_push(struct optix *parser, void *data)
{
  (void)parser;
  (void)data;
  did_push = 1;
}

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("gitlike", "Mini VCS");
  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);

  struct optix_command *commit = optix_add_command(p, "commit", "Record changes", on_commit);
  optix_add_positional(optix_command_get_parser(commit), OPTIX_NARGS_1,
                       OPTIX_TYPE_STRING, "Message", "message");
  struct optix_command *push = optix_add_command(p, "push", "Upload changes", on_push);
  optix_add_option(optix_command_get_parser(push), 'r', "remote", OPTIX_NARGS_1,
                   OPTIX_TYPE_STRING, "Remote name", "remote");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("commit=%d push=%d verbose=%d message=%s remote=%s\n",
         did_commit, did_push, optix_get_bool(r, "verbose"),
         optix_get_string(r, "message") ? optix_get_string(r, "message") : "-",
         optix_get_string(r, "remote") ? optix_get_string(r, "remote") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./gitlike -v commit "initial import"
# commit=1 push=0 verbose=1 message=initial import remote=-
./gitlike push --remote origin
# commit=0 push=1 verbose=0 message=- remote=origin
```

回调在选项或子命令匹配时触发，而不是在解析结束后触发。

## 11. 回调

```c
#include <optix/optix.h>
#include <stdio.h>

static int saw_flag = 0;

static void on_flag(struct optix *parser, void *data)
{
  (void)parser;
  saw_flag += *((int *)data);
}

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("callback", "Callback demo");
  int step = 2;
  struct optix_option *f =
      optix_add_option(p, 'f', "flag", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Trigger callback", "flag");
  optix_option_set_action(f, OPTIX_STORE_TRUE);
  optix_option_set_callback(f, on_flag, &step);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("saw_flag=%d\n", saw_flag);
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./callback -f -f
# saw_flag=4
```

## 帮助、用法与版本输出

optix 不会自动添加 `-h` / `--help`。请注册为 `OPTIX_STORE_TRUE` 选项，并在解析成功后调用格式化函数。`OPTIX_HELP` 目前不打印任何内容；`OPTIX_VERSION` 会打印库版本但不会终止解析。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("helppdemo", "Help formatting demo");
  optix_set_epilog(p, "Report bugs to bugs@example.com");

  struct optix_option *h =
      optix_add_option(p, 'h', "help", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Show this help", "help");
  optix_option_set_action(h, OPTIX_STORE_TRUE);
  struct optix_option *V =
      optix_add_option(p, 'V', "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Show version", "version");
  optix_option_set_action(V, OPTIX_STORE_TRUE);
  optix_add_positional(p, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                       "Input file", "input");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  if (optix_get_bool(r, "help")) {
    optix_print_help(p);
  } else if (optix_get_bool(r, "version")) {
    optix_print_version(p);
  } else {
    printf("input=%s\n",
           optix_get_string(r, "input") ? optix_get_string(r, "input") : "-");
  }
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./helppdemo --help            # 打印自动生成的用法、选项和尾注
./helppdemo --version         # 打印 0.1.0
./helppdemo [OPTIONS] FILE    # 可随时调用 optix_print_usage(p)
```

`optix_set_prefix_chars(p, "/")` 可以切换到斜杠风格选项。`optix_set_usage()` 会保存字符串，但当前格式化器仍自动生成用法行；请改用 `optix_set_prog()` 与 `optix_option_set_metavar()` 调整。见[当前限制](#_30-当前限制)。

## 13. 错误处理

除内存分配失败外，`optix_parse()` 总会返回结果对象。读取值前请检查错误码。长选项在拼写接近时会给出 "did you mean" 提示。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("errors", "Error handling demo");
  optix_add_option(p, 'c', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Count", "count");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r) {
    fprintf(stderr, "Error: out of memory\n");
    optix_free(p);
    return 1;
  }

  optix_error_code code = optix_result_error_code(r);
  if (code != OPTIX_OK) {
    fprintf(stderr, "Error %d (%s): %s\n", (int)code,
            optix_error_string(code), optix_result_error(r));
    optix_print_usage(p);
    optix_result_free(r);
    optix_free(p);
    return 1;
  }

  printf("count=%d\n", optix_get_int(r, "count"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./errors --count abc
# Error 4 (invalid value): invalid integer value 'abc'
./errors --cont 3
# Error 1 (unknown error): unknown option '--cont', did you mean '--count'?
```

# settings.conf
output = from-file.txt
timeout = 10
```

```bash
SETTINGS_OUTPUT=from-env.txt APP_TIMEOUT=20 ./settings
# output=from-env.txt timeout=20
SETTINGS_OUTPUT=from-env.txt APP_TIMEOUT=20 ./settings --output cli.txt
# output=cli.txt timeout=20
```

配置格式为每行 `name = value`；`#` 开头是注释，`[section]` 行会被忽略。前缀为 `SETTINGS` 时，选项 `--output-file` 对应环境变量 `SETTINGS_OUTPUT_FILE`。

## 15. 响应文件

启用前缀字符后，传入 `@filename` 即可展开文件中按空白分隔的参数；`#` 开始注释。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("response", "Response file demo");
  optix_set_fromfile_prefix_chars(p, "@");

  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Output", "output");
  optix_add_positional(p, OPTIX_NARGS_STAR, OPTIX_TYPE_STRING, "Inputs", "inputs");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("verbose=%d output=%s inputs=%zu\n", optix_get_bool(r, "verbose"),
         optix_get_string(r, "output") ? optix_get_string(r, "output") : "-",
         optix_get_count(r, "inputs"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```text
# args.rsp
--verbose --output result.txt
a.txt b.txt
```

```bash
./response @args.rsp
# verbose=1 output=result.txt inputs=2
```

`@file` 在 `--` 之前的任意位置都会被展开，包括位置参数值之后。响应文件内部的 token 只作为值或选项处理，不会分发子命令。

# --name
./completion --completion
# --name
# --port
# --verbose
# --version
./completion --nam foo
# complete-demo: warning: option '--nam' is abbreviated; use '--name'
# error: option '--nam' is abbreviated; use '--name'
./completion --name foo --port 80
# name=foo
# port=80
```

## 17. Unicode

optix 的字符串都是 UTF-8 字节串，内容会被原样保存。`optix_utf8_strlen()` 统计的是 Unicode 码点数量，不是终端列宽；它不实现东亚字符宽度计算。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("unicode-demo", "UTF-8 demo");
  optix_add_option(p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Name", "name");

  printf("code points in two accented letters: %zu\n",
         optix_utf8_strlen("\xc3\xa9\xc3\xa9"));

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("name=%s\n", optix_get_string(r, "name") ? optix_get_string(r, "name") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./unicode-demo --name $'caf\xc3\xa9'
# code points in two accented letters: 2
```

Windows 下请使用 UTF-8 终端代码页（`chcp 65001`）。optix 不校验输入字节串是否为合法 UTF-8。

## 18. 自定义分配器

在创建解析器之前设置默认分配器；分配器对象必须在整个进程生命周期内存活；退出前恢复内置分配器。

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

static size_t allocations = 0;

static void *counting_alloc(size_t size, void *user_data)
{
  (void)user_data;
  allocations++;
  return malloc(size);
}

static void counting_free(void *ptr, void *user_data)
{
  (void)user_data;
  free(ptr);
}

int main(int argc, const char **argv)
{
  static optix_allocator allocator = {counting_alloc, counting_free, NULL};
  optix_set_default_allocator(&allocator);

  struct optix *p = optix_new("alloc", "Allocator demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
  struct optix_result *r = optix_parse(p, argc, argv);

  printf("allocations=%zu output=%s\n", allocations,
         (r && optix_get_string(r, "output")) ? optix_get_string(r, "output") : "-");
  optix_result_free(r);
  optix_free(p);
  optix_set_default_allocator(NULL);
  return 0;
}
```

默认分配器是全局状态，不是线程安全的。不要在解析器或结果对象仍存活时更换它。本版本中，也不要把自定义默认分配器与全局类型注册表或 i18n 注册表混用（见[当前限制](#_30-当前限制)）。

# host=host-7
./lazy --host other
# host=other
```

# verbose=1 quiet=0 jobs=8
```

## 25. 国际化

翻译是按 locale 注册的全局数据。打印帮助前先设置当前 locale。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  optix_i18n_set("es", OPTIX_MSG_USAGE, "Uso");
  optix_i18n_set("es", OPTIX_MSG_OPTIONS, "Opciones");
  optix_i18n_set("es", OPTIX_MSG_POSITIONAL, "Argumentos posicionales");

  struct optix *p = optix_new("i18ndemo", "Demostracion");
  optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                   "Salida detallada", "verbose");
  optix_set_locale("es");

  struct optix_result *r = optix_parse(p, argc, argv);
  printf("locale=%s usage=%s options=%s\n", optix_get_locale(),
         optix_i18n_get(OPTIX_MSG_USAGE), optix_i18n_get(OPTIX_MSG_OPTIONS));
  optix_print_help(p);
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

查找顺序是：当前 locale、英文、键名本身。可用键包括 `OPTIX_MSG_USAGE`、`OPTIX_MSG_OPTIONS`、`OPTIX_MSG_POSITIONAL`、`OPTIX_MSG_COMMANDS`、`OPTIX_MSG_HELP`、`OPTIX_MSG_VERSION`、`OPTIX_MSG_ERROR`、`OPTIX_MSG_REQUIRED`、`OPTIX_MSG_INVALID`、`OPTIX_MSG_MISSING`、`OPTIX_MSG_UNEXPECTED`、`OPTIX_MSG_CONFLICT`。


## 28. 版本查询

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void)
{
  int major = 0, minor = 0, patch = 0;
  optix_version(&major, &minor, &patch);
  printf("runtime=%s compile-time=%s components=%d.%d.%d\n",
         optix_version_string(), OPTIX_VERSION_STRING, major, minor, patch);
#if OPTIX_VERSION_NUM(0, 1, 0) <= OPTIX_VERSION_NUM(OPTIX_VERSION_MAJOR, OPTIX_VERSION_MINOR, OPTIX_VERSION_PATCH)
  printf("version is at least 0.1.0\n");
#endif
  return 0;
}
```

## 29. 测试解析器

测试使用内置的 cmocka。用 `OPTIX_BUILD_TESTS=ON` 构建，然后运行 `ctest --test-dir build --output-on-failure`。解析器测试就是普通的 C 测试：

```c
#include <optix/optix.h>
#include <stddef.h>
#include <cmocka.h>

static void test_flag_is_set(void **state)
{
  (void)state;
  struct optix *p = optix_new("test", NULL);
  struct optix_option *v =
      optix_add_option(p, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                       "Verbose", "verbose");
  optix_option_set_action(v, OPTIX_STORE_TRUE);

  const char *argv[] = {"test", "--verbose"};
  struct optix_result *r = optix_parse(p, 2, argv);

  assert_int_equal(OPTIX_OK, optix_result_error_code(r));
  assert_true(optix_get_bool(r, "verbose"));
  optix_result_free(r);
  optix_free(p);
}

int main(void)
{
  const struct CMUnitTest tests[] = {cmocka_unit_test(test_flag_is_set)};
  return cmocka_run_group_tests(tests, NULL, NULL);
}
```

优先使用合成的 `argv` 数组，不要改动进程的真实参数；务必释放结果和解析器。

## 30. 当前限制

以下是当前实现的客观行为，不是使用建议：

- 不会自动安装 `-h` / `--help`；请自行注册 `OPTIX_STORE_TRUE` 帮助选项并调用 `optix_print_help()`。
- `optix_set_usage()` 会保存字符串，但格式化器尚未使用。
- `optix_utf8_strlen()` 统计码点，不是终端显示列宽。

## 31. 与 getopt 和 getopt_long 的差异

optix 实现了常见的 `getopt`/`getopt_long` 命令行语法，但对若干歧义场景采用不同规则，并通过结果对象报告失败。专门的 [getopt 与 getopt_long 对比](./getopt-comparison) 页面逐一列出了相同行为、所有差异和可运行示例，包括 `=`、负数、缩写、重排、单横线长名称和错误映射。配套的 [argparse 与 getopt 对比](./argparse-comparison) 页面补充 cofyc/argparse 这一维度，并汇总三方视角。

最可能改变现有命令行的差异如下：

| 场景 | getopt / getopt_long | optix |
| --- | --- | --- |
| 短选项必填值带 `=` | `-o=file` 得到 `"=file"` | `-o=file` 得到 `"file"` |
| 负数 | `-1.44` 被当作选项词 | 未声明 `'1'` 且整个词是数字时，按位置参数处理 |
| 唯一长选项前缀 | `--out` 静默匹配 `--output` | `OPTIX_ERROR_ABBREVIATED_OPTION`；最终解析失败 |
| 位置参数之后的选项 | GNU 会重排；POSIX `+` 停止 | `--` 之前任何位置都识别选项 |
| 单横线长名称 | `getopt_long_only` 接受 `-output` | 始终按短选项簇读 |
| 错误状态 | 全局 `optind` / `optarg` / `optopt` | 每次解析一个 `optix_result` |

完整的对照矩阵、迁移指南和错误码映射见 [getopt 与 getopt_long 对比](./getopt-comparison)。

## 下一步

- [API 参考](../api/overview) - 完整函数索引
- [示例](../examples/) - 简短、聚焦的演示
- [常见问题](./faq) - 常见问题与解答


