---
title: 概览
description: optix 架构与核心概念的高层概览
---

# 概览

本页从高层介绍 optix 的工作方式与核心概念。

## 架构

optix 采用简单的架构：

```
┌─────────────┐     ┌──────────────┐     ┌─────────────────┐
│   Program   │────▶│    Parser    │────▶│     Result      │
│  (argc/argv)│     │  (defines)   │     │  (parsed args)  │
└─────────────┘     └──────────────┘     └─────────────────┘
                           │
                    ┌──────┴──────┐
                    ▼             ▼
              ┌──────────┐ ┌──────────┐
              │ Options  │ │Positional│
              └──────────┘ └──────────┘
```

## 核心概念

### 解析器（Parser）

解析器是中心对象。它定义：

- 程序名称与描述
- 可用的选项与位置参数
- 解析行为与输出格式

```c
struct optix *parser = optix_new("myapp", "My application");
```

### 选项（Options）

选项是修改行为的具名标志：

```c
// Boolean flag: -v, --verbose
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Enable verbose mode", NULL);

// String option: -o, --output FILE
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "FILE");
```

### 位置参数（Positional Arguments）

位置参数通过出现顺序识别：

```c
// Required input file
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "INPUT");

// Optional output file
optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                        "Output file (default: stdout)", "OUTPUT");
```

### 结果（Result）

结果对象承载全部解析出的值：

```c
struct optix_result *result = optix_parse(parser, argc, argv);

// Check for errors
if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "%s\n", optix_result_error(result));
}

// Get values
const char *input = optix_get_string(result, "INPUT");
int verbose = optix_get_bool(result, "verbose");
```

## 数据流

1. **定义** —— 创建解析器，加入选项与位置参数
2. **解析** —— 把命令行参数交给解析器
3. **取值** —— 从结果中取出带类型的值
4. **清理** —— 释放结果与解析器

## 生命周期

```c
// 1. Create parser
struct optix *parser = optix_new("prog", "Description");

// 2. Add arguments
optix_add_option(parser, ...);
optix_add_positional(parser, ...);

// 3. Parse
struct optix_result *result = optix_parse(parser, argc, argv);

// 4. Use results
const char *val = optix_get_string(result, "name");

// 5. Cleanup
optix_result_free(result);
optix_free(parser);
```

## 关键设计取舍

| 决策 | 理由 |
|------|------|
| 仅依赖 C99 | 最大化可移植性 |
| 堆分配 | 支持复杂的参数结构 |
| 独立结果对象 | 解析与取值清晰分离 |
| 按名访问 | 用名字而非下标取值，更直观 |
| 帮助/版本格式化 | 提供打印函数，选项需自行添加 |

## 与其他库的对比

| 能力 | optix | getopt | docopt.c |
|------|------------|--------|----------|
| 帮助文本格式化（可选） | ✅ | ❌ | ✅ |
| 类型校验 | ✅ | ❌ | ❌ |
| 子命令 | ✅ | ❌ | ✅ |
| Shell 补全 | ✅ | ❌ | ❌ |
| 零依赖 | ✅ | ✅ | ❌ |
| C++ 支持 | ✅ | ❌ | ❌ |

语法层面的差异（缩写、负数、`=` 等）见[与 getopt 和 getopt_long 的差异](./usage-guide#_31-与-getopt-和-getopt-long-的差异)。

## 下一步

- [解析器](./parser) —— 配置解析器行为
- [参数](./arguments) —— 定义参数类型
- [API 参考](../api/overview) —— 完整 API 文档
