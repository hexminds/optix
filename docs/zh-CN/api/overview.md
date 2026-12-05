---
title: API 概览
description: optix 公共 API 的完整参考
---

# API 概览

optix 公共 API 的完整参考。

## 头文件

```c
#include <optix/optix.h>  /* Convenience header */
```

也可以按需包含单独的头文件。

## 快速索引

### 创建解析器

```c
struct optix *parser = optix_new("prog", "Description");
```

### 添加选项

```c
/* Short option only */
optix_add_option(parser, 'v', NULL, OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose", "verbose");

/* Long option only */
optix_add_option(parser, 0, "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "output");

/* Both short and long */
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "output");
```

### 添加位置参数

```c
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "input");
```

### 解析

```c
struct optix_result *result = optix_parse(parser, argc, argv);
```

### 读取取值

```c
const char *str = optix_get_string(result, "name");
int num = optix_get_int(result, "count");
bool flag = optix_get_bool(result, "verbose");
```

### 清理

```c
optix_result_free(result);
optix_free(parser);
```

## API 模块

| 模块 | 头文件 | 说明 |
|--------|--------|-------------|
| [解析器](parser.md) | `optix_argument.h` | 解析器生命周期与配置 |
| [选项](options.md) | `optix_argument.h` | 选项创建与配置 |
| [命名空间](namespace.md) | `optix_namespace.h` | 解析与取值访问 |
| [分组](groups.md) | `optix_group.h` | 参数分组 |
| [互斥](mutex.md) | `optix_mutex.h` | 互斥选项组 |
| [命令](commands.md) | `optix_command.h` | 子命令 |
| [校验器](validators.md) | `optix_validator.h` | 自定义校验 |
| [内置校验器](validator-extra.md) | `optix_validator_extra.h` | 内置范围/模式校验器 |
| [动作](actions.md) | `optix_types.h` | 选项动作 |
| [排版](format.md) | `optix_format.h` | 帮助输出 |
| [内存](memory.md) | `optix_memory.h` | 自定义分配器 |
| [错误](errors.md) | `optix_error.h` | 错误处理 |
| [配置](config.md) | `optix_config.h` | 配置文件与环境变量 |
| [补全](completion.md) | `optix_complete.h` | Shell 补全 |
| [版本](version.md) | `optix_version.h` | 版本信息 |
| [彩色](color.md) | `optix_color.h` | 彩色终端输出 |
| [线程](thread.md) | `optix_thread.h` | 线程安全解析 |
| [批量](batch.md) | `optix_batch.h` | 批量注册选项 |
| [Unicode](unicode.md) | `optix_unicode.h` | UTF-8 字符串支持 |
| [惰性默认值](lazy.md) | `optix_lazy.h` | 按需计算默认值 |
| [国际化](i18n.md) | `optix_i18n.h` | 国际化 |
| [Man 手册](manpage.md) | `optix_manpage.h` | 手册页生成 |
| [JSON](json.md) | `optix_json.h` | JSON 导出 |
| [插件](plugin.md) | `optix_plugin.h` | 自定义类型插件 |
