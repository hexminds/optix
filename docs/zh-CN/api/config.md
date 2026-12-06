---
title: 配置 API
description: 配置文件与环境变量支持
---

# 配置 API

配置文件与环境变量支持。

## 函数

### `optix_set_env_prefix`

```c
void optix_set_env_prefix(struct optix *parser, const char *prefix);
```

设置环境变量前缀。设置之后，对于命令行上没有出现的选项，解析器会查找名为 `PREFIX_OPTIONNAME` 的环境变量。

**示例：** 前缀为 "MYAPP"、选项为 `--output-file` 时，解析器会查 `MYAPP_OUTPUT_FILE`。

### `optix_option_set_env`

```c
void optix_option_set_env(struct optix_option *option,
                             const char *env_var);
```

为某个选项指定具体的环境变量（覆盖基于前缀的推导）。

### `optix_load_config`

```c
optix_error_code optix_load_config(struct optix *parser,
                                         const char *filename);
```

从配置文件加载选项取值。

**支持的格式：**
- 以 `#` 开头的行是注释
- `option = value` 用于设置选项取值
- 形如 `[section]` 的段落标记会被忽略
- 布尔选项：`option = true` 或 `option = false`

## 优先级顺序

1. **命令行参数**（最高）
2. **环境变量**
3. **配置文件**
4. **惰性默认值**
5. **声明的默认值**（最低）

配置文件里的取值优先于惰性默认值：操作者写入文件的是一个决定，而惰性默认值是代码在别无信息时的兜底（ADR-0006）。加载配置文件也不会改动 `default_value`，因此帮助、手册页与 `--json` 仍然报告声明的默认值。

## 示例

```c
#include <optix/optix.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "Application");

    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose mode", "verbose");
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Count", "count");

    /* Set environment prefix */
    optix_set_env_prefix(parser, "MYAPP");

    /* Load config file */
    optix_load_config(parser, ".myapp.conf");

    /* Parse command line (overrides env and config) */
    struct optix_result *result = optix_parse(parser, argc, argv);

    /* Access values */
    const char *output = optix_get_string(result, "output");
    bool verbose = optix_get_bool(result, "verbose");
    int count = optix_get_int(result, "count");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 环境变量命名

环境变量名按以下步骤推导：

1. 把选项名转为大写
2. 把连字符替换为下划线
3. 前置前缀

| 选项 | 前缀 | 环境变量 |
|--------|--------|---------------------|
| `--output-file` | `MYAPP` | `MYAPP_OUTPUT_FILE` |
| `--verbose` | `MYAPP` | `MYAPP_VERBOSE` |
| `-o` | `MYAPP` | （有长名则用长名） |

## 注意事项

- 配置文件取值的优先级低于命令行参数
- 配置文件不存在时，`optix_load_config` 返回错误
- 环境变量覆盖配置文件取值
- 环境变量前缀会被内部复制一份
