---
title: 配置文件
description: 从 JSON、INI、YAML 与 TOML 配置文件加载参数
---

# 配置文件

optix 支持从配置文件读取选项值，让用户不必每次都敲命令行参数就能设定默认值。

## 概览

配置文件让用户可以持久化常用选项。优先级顺序是：

1. **命令行参数**（最高）
2. **环境变量**
3. **配置文件**
4. **惰性默认值**
5. **声明的默认值**（最低）

配置文件里的取值优先于惰性默认值：持久化的取值是一个决定，而惰性默认值是代码算出的兜底（ADR-0006）。

## 加载配置文件

```c
optix_error_code err = optix_load_config(parser, "config.ini");
if (err != OPTIX_OK) {
    fprintf(stderr, "Failed to load config: %s\n", optix_error_string(err));
}
```

## 支持的格式

### INI 格式

```ini
# This is a comment
[general]
verbose = true
output = result.txt
count = 42

[advanced]
log-level = debug
timeout = 30
```

### 键值格式

```
# Lines starting with # are comments
verbose = true
output = result.txt
count = 42
log-level = debug
```

### 布尔取值

布尔选项接受：

- `true`、`false`
- `yes`、`no`
- `on`、`off`
- `1`、`0`

## 示例

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "Application with config");

    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose mode", "verbose");
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Repeat count", "count");

    /* Load config file (before parsing) */
    optix_load_config(parser, ".myapp.conf");

    /* Parse command line (overrides config file values) */
    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    const char *output = optix_get_string(result, "output");
    bool verbose = optix_get_bool(result, "verbose");
    int count = optix_get_int(result, "count");

    printf("Output: %s\n", output ? output : "(none)");
    printf("Verbose: %s\n", verbose ? "yes" : "no");
    printf("Count: %d\n", count);

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 配置文件查找

optix 不会自动搜索配置文件，查找策略由你按应用需要实现：

```c
void load_config(struct optix *parser) {
    /* Check current directory */
    if (optix_load_config(parser, ".myapp.conf") == OPTIX_OK) {
        return;
    }

    /* Check home directory */
    const char *home = getenv("HOME");
    if (home) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/.myapp.conf", home);
        optix_load_config(parser, path);
    }
}
```

## 注意事项

- 选项未在命令行上给出时使用配置文件中的值；这不会把选项标记为「已给出」
- 命令行参数总是覆盖配置文件的值
- 环境变量（若已配置）覆盖配置文件的值
- 配置文件的取值覆盖惰性默认值与声明的默认值
- 加载配置文件不会改动声明的默认值，`--json` 与手册页仍然报告它
- 配置文件不存在时，`optix_load_config` 返回错误（可以安全地忽略）
