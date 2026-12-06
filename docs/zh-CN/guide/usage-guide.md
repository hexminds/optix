---
title: 完整使用指南
description: 从安装到高级扩展，逐功能给出经过验证的完整示例
---

# 完整使用指南

本指南是 [API 参考](../api/overview) 的实操 companion。下面每个示例都使用本版本真实实现的公开 API，每段 C 示例都是可以编译运行的完整程序。

> [!IMPORTANT]
> optix **不会**自动添加 `-h` / `--help`。请自行注册帮助选项并调用 `optix_print_help()`，参见[帮助、用法与版本输出](#帮助、用法与版本输出)。

## 目录

- [1. 安装与链接](#_1-安装与链接)
- [2. 五步生命周期](#_2-五步生命周期)
- [3. 选项与参数语法](#_3-选项与参数语法)
- [4. 位置参数](#_4-位置参数)
- [5. 类型与取值](#_5-类型与取值)
- [6. 动作](#_6-动作)
- [7. 默认值、必填项与枚举选项](#_7-默认值、必填项与枚举选项)
- [8. 校验器](#_8-校验器)
- [9. 参数组与互斥组](#_9-参数组与互斥组)
- [10. 子命令](#_10-子命令)
- [11. 回调](#_11-回调)
- [12. 帮助、用法与版本输出](#帮助、用法与版本输出)
- [13. 错误处理](#_13-错误处理)
- [14. 环境变量与配置文件](#_14-环境变量与配置文件)
- [15. 响应文件](#_15-响应文件)
- [16. Shell 补全](#_16-shell-补全)
- [17. Unicode](#_17-unicode)
- [18. 自定义分配器](#_18-自定义分配器)
- [19. 彩色输出](#_19-彩色输出)
- [20. 线程安全](#_20-线程安全)
- [21. 惰性默认值](#_21-惰性默认值)
- [22. 批量注册](#_22-批量注册)
- [23. JSON 导出](#_23-json-导出)
- [24. Man Page 生成](#_24-man-page-生成)
- [25. 国际化](#_25-国际化)
- [26. 自定义类型注册](#_26-自定义类型注册)
- [27. C++ 封装](#_27-c-封装)
- [28. 版本查询](#_28-版本查询)
- [29. 测试解析器](#_29-测试解析器)
- [30. 当前限制](#_30-当前限制)
- [31. 与 getopt 和 getopt_long 的差异](#_31-与-getopt-和-getopt-long-的差异)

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

使用 pkg-config：

```bash
cc myapp.c -o myapp $(pkg-config --cflags --libs optix)
```

统一头文件是 `<optix/optix.h>`。C++ 封装是独立头文件 `<optix/optix.hpp>`，需要 C++20。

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
| `OPTIX_HELP` | 保留；当前不打印帮助 | 见第 12 节 |
| `OPTIX_VERSION` | 打印库版本，但不会终止解析 | 见第 12 节 |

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

## 8. 校验器

校验器签名为 `bool (*)(const char *value, char *error_buf, size_t size)`。内置辅助函数覆盖整数/浮点范围与 glob 风格模式。

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static bool validate_prefix(const char *value, char *error_buf, size_t size)
{
  if (strncmp(value, "app-", 4) != 0) {
    snprintf(error_buf, size, "must start with 'app-'");
    return false;
  }
  return true;
}

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("validators", "Validator demo");

  struct optix_option *name =
      optix_add_option(p, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Name", "name");
  optix_option_set_validator(name, validate_prefix);

  struct optix_option *level =
      optix_add_option(p, 'l', "level", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                       "Level (1-10)", "level");
  optix_option_set_range_int(level, 1, 10);

  struct optix_option *file =
      optix_add_option(p, 'f', "file", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Output file (*.txt)", "file");
  optix_option_set_pattern(file, "*.txt");

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("name=%s level=%d file=%s\n",
         optix_get_string(r, "name"), optix_get_int(r, "level"),
         optix_get_string(r, "file") ? optix_get_string(r, "file") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./validators --name app-a --level 5 --file out.txt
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

`optix_set_prefix_chars(p, "/")` 可以切换到斜杠风格选项。`optix_set_usage()` 会保存字符串，但当前格式化器仍自动生成用法行；请改用 `optix_set_prog()` 与 `optix_option_set_metavar()` 调整。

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

## 14. 环境变量与配置文件

环境变量覆盖配置文件的值；命令行参数又覆盖两者。请在冻结解析器之前加载配置。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("settings", "Env and config demo");
  optix_set_env_prefix(p, "SETTINGS");

  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Output file", "output");
  struct optix_option *t =
      optix_add_option(p, 't', "timeout", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                       "Timeout", "timeout");
  optix_option_set_env(t, "APP_TIMEOUT"); /* 显式名称覆盖前缀推导 */

  if (optix_load_config(p, "settings.conf") != OPTIX_OK) {
    fprintf(stderr, "Error: cannot load settings.conf\n");
    optix_free(p);
    return 1;
  }

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("output=%s timeout=%d\n",
         optix_get_string(r, "output") ? optix_get_string(r, "output") : "-",
         optix_get_int(r, "timeout"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```text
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

## 16. Shell 补全

```c
#include <optix/optix.h>
#include <string.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("complete", "Completion demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");

  if (argc > 2 && strcmp(argv[1], "--completion") == 0) {
    if (strcmp(argv[2], "zsh") == 0)
      optix_complete_zsh(p, argc, argv);
    else if (strcmp(argv[2], "fish") == 0)
      optix_complete_fish(p, argc, argv);
    else if (strcmp(argv[2], "powershell") == 0)
      optix_complete_powershell(p, argc, argv);
    else
      optix_complete_bash(p, argc, argv);
    optix_free(p);
    return 0;
  }

  struct optix_result *r = optix_parse(p, argc, argv);
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./complete --completion bash > complete.bash
source complete.bash
```

传入 `"bash"`、`"zsh"`、`"fish"` 或 `"powershell"` 即可生成对应脚本。

### 只补全完整名称

解析时绝不应用缩写形式的长选项。只要拼写不是已注册的完整名称，就会向 stderr 打印告警、设置诊断码，并继续解析以便检查后续选项。唯一前缀会设置 `OPTIX_ERROR_ABBREVIATED_OPTION`；多个匹配会设置 `OPTIX_ERROR_AMBIGUOUS_OPTION` 并列出所有候选。请检查 `optix_result_error_code()`，当它不是 `OPTIX_OK` 时不要执行命令。

```c
const char *matches[16];
size_t n = optix_complete_matches(p, "--nam", matches, 16);
/* n == 1, matches[0] == "--name" */
```

返回的指针仅在下次调用 `optix_complete_matches()` 之前有效；需要长期保存时请自行复制。`completion` 示例把这个辅助函数与告警策略结合起来：

```bash
./completion --completion --nam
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

### 18.1 可选 arena

arena 把解析过程中的分配归入同一个所有权域。与全局分配器不同，它适合在一批工作结束后整体 reset。创建 arena，把它的分配器视图传给库，并在释放所有解析器与结果对象后再销毁它。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void)
{
  optix_arena *arena = optix_arena_create(64 * 1024);
  optix_set_default_allocator(optix_arena_allocator(arena));

  struct optix *p = optix_new("arena", "Arena demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");
  const char *argv[] = {"arena", "--output", "file.txt"};
  struct optix_result *r = optix_parse(p, 3, argv);
  printf("%s\n", optix_get_string(r, "output"));

  optix_result_free(r);
  optix_free(p);
  optix_set_default_allocator(NULL);
  optix_arena_destroy(arena);
  return 0;
}
```

`optix_arena_reset()` 保留一个块，丢弃自创建或上次 reset 以来的全部分配。绝不要在由该 arena 创建的解析器或结果对象仍存活时 reset 或销毁它。arena 不是线程安全的，`free` 回调是空操作。

## 19. 彩色输出

颜色支持需要显式开启，通过 `optix_print_colored()` 写入 ANSI 序列（Windows 上等价序列）。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void)
{
  optix_color_enable(1);
  printf("enabled=%d\n", optix_color_enabled());
  optix_print_colored(stdout, "success", OPTIX_COLOR_GREEN);
  optix_print_colored(stderr, "warning", OPTIX_COLOR_YELLOW);
  printf("\n");
  optix_color_enable(0);
  return 0;
}
```

## 20. 线程安全

配置期间解析器不是线程安全的。先冻结，再用 `optix_parse_threadsafe()` 多线程解析；每个线程拥有自己的结果对象。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("threads", "Frozen parser demo");
  optix_add_option(p, 'i', "id", OPTIX_NARGS_1, OPTIX_TYPE_INT, "Worker id", "id");
  optix_freeze(p);

  printf("frozen=%d\n", optix_is_frozen(p));
  struct optix_result *r = optix_parse_threadsafe(p, argc, argv);
  if (!r) {
    printf("parse_threadsafe rejected an unfrozen parser\n");
    optix_free(p);
    return 1;
  }
  printf("id=%d\n", optix_get_int(r, "id"));
  optix_result_free(r);
  return 0;
}
```

注意：冻结后 `optix_free()` 不会释放解析器，变更类函数也会变成空操作。如果需要每次运行后清理，请改为每个线程各建一个解析器。

## 21. 惰性默认值

惰性默认值只在命令行没有提供该选项时计算。回调返回的字符串会被 optix 复制进结果。

```c
#include <optix/optix.h>
#include <stdio.h>

static const char *make_default(void *user_data)
{
  static char buffer[32];
  int base = *((int *)user_data);
  snprintf(buffer, sizeof(buffer), "host-%d", base);
  return buffer;
}

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("lazy", "Lazy default demo");
  int base = 7;
  struct optix_option *host =
      optix_add_option(p, 'H', "host", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                       "Host name", "host");
  optix_option_set_lazy_default(host, make_default, &base);

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("host=%s\n", optix_get_string(r, "host") ? optix_get_string(r, "host") : "-");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./lazy
# host=host-7
./lazy --host other
# host=other
```

## 22. 批量注册

`optix_option_def` 可以一次注册多个相似选项。字段顺序为：短名、长名、目标键、帮助、占位符、默认值、nargs、类型、动作、是否必填。

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("batch", "Batch registration demo");
  optix_option_def defs[] = {
      {'v', "verbose", "verbose", "Verbose", NULL, NULL,
       OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_STORE_TRUE, false},
      {'q', "quiet", "quiet", "Quiet", NULL, NULL,
       OPTIX_NARGS_0, OPTIX_TYPE_NONE, OPTIX_STORE_TRUE, false},
      {'j', "jobs", "jobs", "Parallel jobs", "N", "4",
       OPTIX_NARGS_1, OPTIX_TYPE_INT, OPTIX_STORE, false},
  };
  if (optix_add_options_batch(p, defs, sizeof(defs) / sizeof(defs[0])) != 0) {
    fprintf(stderr, "Error: batch registration failed\n");
    optix_free(p);
    return 1;
  }

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  printf("verbose=%d quiet=%d jobs=%d\n", optix_get_bool(r, "verbose"),
         optix_get_bool(r, "quiet"), optix_get_int(r, "jobs"));
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./batch -v -j 8
# verbose=1 quiet=0 jobs=8
```

## 23. JSON 导出

可以把解析器 schema 或解析结果导出到 `FILE *`，也可以导出到指定路径。

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

int main(int argc, const char **argv)
{
  struct optix *p = optix_new("jsondemo", "JSON export demo");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output", "output");

  if (argc > 1 && strcmp(argv[1], "--schema") == 0) {
    optix_export_json_schema(p, stdout);
    optix_free(p);
    return 0;
  }

  struct optix_result *r = optix_parse(p, argc, argv);
  if (!r || optix_result_error_code(r) != OPTIX_OK) {
    if (r) fprintf(stderr, "Error: %s\n", optix_result_error(r));
    optix_result_free(r);
    optix_free(p);
    return 1;
  }
  optix_export_json_values(r, stdout);
  printf("\n");
  optix_result_free(r);
  optix_free(p);
  return 0;
}
```

```bash
./jsondemo --schema        # 打印解析器 schema
./jsondemo --output a.txt  # 把解析结果打印为 JSON
```

`optix_export_json_schema_file()` 和 `optix_export_json_values_file()` 直接写入路径。

## 24. Man Page 生成

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void)
{
  struct optix *p = optix_new("manual", "A tiny command");
  optix_add_option(p, 'o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                   "Output file", "output");
  optix_add_positional(p, OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file", "input");
  optix_generate_manpage(p, stdout);
  optix_free(p);
  return 0;
}
```

```bash
./manual > manual.1
man ./manual.1
```

`optix_generate_manpage_file(p, "manual.1")` 可直接写入文件。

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

## 26. 自定义类型注册

注册接口存在，但本版本**不会**在解析时调用已注册的处理函数。请使用 `OPTIX_TYPE_STRING` 加校验器，或解析后自行转换，参见[校验器](#_8-校验器)。

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static bool parse_tag(const char *value, void *output, char *error_buf, size_t size)
{
  if (strlen(value) < 2) {
    snprintf(error_buf, size, "tag too short");
    return false;
  }
  *(const char **)output = value;
  return true;
}

int main(void)
{
  if (optix_register_type("tag", parse_tag) != 0) {
    fprintf(stderr, "Error: registration failed\n");
    return 1;
  }
  printf("registered=1\n");
  optix_unregister_type("tag");
  return 0;
}
```

最多注册 32 个自定义类型，注册操作不是线程安全的。

## 27. C++ 封装

包含 `<optix/optix.hpp>` 并使用 `optix_c::Parser`。它返回 `std::optional`，并通过 RAII 释放资源。

```cpp
#include <optix/optix.hpp>
#include <iostream>

int main(int argc, const char **argv)
{
  optix_c::Parser parser("cppdemo", "C++ wrapper demo");
  parser.add_option('v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
                    "Verbose", "verbose")
      .action(OPTIX_STORE_TRUE)
      .required(false);
  parser.add_option('o', "output", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                    "Output file", "output")
      .metavar("FILE");
  parser.add_positional(OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Input file", "input");

  auto result = parser.parse(argc, argv);
  if (result.has_error()) {
    std::cerr << "Error: " << result.error() << '\n';
    return 1;
  }

  std::cout << "verbose=" << result.get_bool("verbose").value_or(false)
            << " output=" << result.get_string("output").value_or("-")
            << " input=" << result.get_string("input").value_or("-") << '\n';
  return 0;
}
```

```bash
./cppdemo -v -o out.txt in.txt
# verbose=1 output=out.txt input=in.txt
```

`Parser::add_group()` 和 `Parser::add_mutex()` 分别提供参数组与互斥组封装。请使用 `cxx_std_20` 或更高标准编译。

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

- 不会自动安装 `-h` / `--help`；`OPTIX_HELP` 当前为空操作，`OPTIX_VERSION` 只打印而不终止解析。
- `optix_set_usage()` 会保存字符串，但格式化器尚未使用。
- 自定义类型注册表只保存处理函数，解析时不会调用。
- `optix_utf8_strlen()` 统计码点，不是终端显示列宽。
- 冻结后的解析器不会被 `optix_free()` 释放。
- 更换全局默认分配器后再调用 `optix_register_type()` 或 `optix_i18n_set()` 可能崩溃；使用这些全局注册表的程序请保留默认分配器。
- 配置读取器只处理 `KEY = VALUE` 文件；不会把 JSON、INI 节、YAML、TOML 当作配置格式解析。

## 31. 与 getopt 和 getopt_long 的差异

optix 实现了常见的 `getopt`/`getopt_long` 命令行语法，但对若干歧义场景采用不同规则，并通过结果对象报告失败。下表假设 `-v` 是开关，`-o`/`--output` 带值，`-t`/`--tag` 带可选值。

| 场景 | getopt / getopt_long | optix |
| --- | --- | --- |
| 短选项必填值 | `-o file`、`-ofile` | 相同 |
| 短选项必填值带 `=` | `-o=file` 得到 `"=file"` | `-o=file` 得到 `"file"` |
| 长选项必填值 | `--output file`、`--output=file` | 相同 |
| 长选项可选值 | `--tag`、`--tag=value`；从不取下一个 token | 相同 |
| 短选项可选值 | `-t`、`-tvalue`；从不取下一个 token | 相同 |
| 短选项簇 | `-ab 1` 得到 `a`、`b=1` | 相同 |
| `--` 终止符 | 结束选项扫描 | 相同 |
| 负数 | 除非 `--` 或 `optstring` 以 `-`/`+` 开头，否则 `-1` 是选项 | 未声明 `'1'` 且整个词是数字时，按位置参数处理 |
| 无参长选项带 `=value` | 报错：该选项不接受参数 | 报错：该选项不接受参数 |
| 唯一长选项前缀 | 静默接受 | 输出警告并记录 `OPTIX_ERROR_ABBREVIATED_OPTION`；不应用值；最终解析失败 |
| 歧义长选项前缀 | 报错 | 报错并列出候选；不应用值 |
| 位置参数之后的选项 | GNU getopt 会重排；POSIX `+` 在首个位置参数处停止 | `--` 之前任何位置都识别选项 |
| 单横线长名称 | `getopt_long_only` 接受；普通 `getopt` 按短选项簇读 | 始终按短选项簇读；没有 long-only 模式 |
| 未知选项 | 返回 `?`，由调用方决定是否继续 | `OPTIX_ERROR_UNKNOWN` 并给出拼写建议；停止解析 |
| 状态 | 全局 `optind`、`optarg`、`optopt` | 每次解析一个 `optix_result` |
| 内置能力 | 无 | 类型、必填、枚举、环境变量/配置文件、响应文件、子命令、帮助/JSON/manpage |

```bash
# 两者行为相同
prog --output out.txt
prog --output=out.txt
prog -o out.txt
prog -oout.txt
prog -v -- -1.44
prog --verbose=1    # 两者都拒绝：该选项不接受参数

# optix 的处理不同
prog -o=out.txt      # optix: out.txt；getopt: =out.txt
prog -1.44           # optix: 位置参数；getopt: 选项 '1'
prog --out out.txt   # optix: 警告 + 错误（缩写），值不应用
prog input.txt -v    # optix: v 仍是选项；POSIX getopt 在 input.txt 停止
```

未知选项会停止解析，并把第一条诊断保存在 `optix_result` 中。缩写长选项是例外：它会记录错误但继续扫描，因此结果仍然失败。请只在 `optix_parse()` 之后检查一次 `optix_result_error_code()`，不要逐 token 判断。

### 31.1 替换 getopt 循环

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

## 下一步

- [API 参考](../api/overview) - 完整函数索引
- [示例](../examples/) - 简短、聚焦的演示
- [常见问题](./faq) - 常见问题与解答
