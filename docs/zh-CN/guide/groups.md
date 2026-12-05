---
title: 参数分组
description: 把相关参数组织到分组中
---

# 参数分组

分组把相关参数归到一起，让帮助输出更有条理、也便于按功能归类。

## 创建分组

```c
struct optix_group *group = optix_add_group(
    parser,
    "Network Options",
    "Options for network configuration"
);
```

## 往分组里加参数

```c
struct optix_group *net_group = optix_add_group(
    parser,
    "Network Options",
    "Configure network settings"
);

optix_group_add_option(net_group, 'H', "host", OPTIX_NARGS_1,
                          OPTIX_TYPE_STRING, "Server hostname", "HOST");
optix_group_add_option(net_group, 'p', "port", OPTIX_NARGS_1,
                          OPTIX_TYPE_INT, "Server port", "PORT");
optix_group_add_option(net_group, 't', "timeout", OPTIX_NARGS_1,
                          OPTIX_TYPE_INT, "Connection timeout (seconds)", "SEC");
```

## 分组后的帮助输出

```
Usage: myapp [OPTIONS] INPUT

Network Options:
  -H, --host HOST       Server hostname
  -p, --port PORT       Server port
  -t, --timeout SEC     Connection timeout (seconds)

Application Options:
  -v, --verbose         Enable verbose output
  -o, --output FILE     Output file

General Options:
  -h, --help            Show this help message
  -V, --version         Show version
```

## 示例：多分组应用

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("dbtool", "Database management tool");

    /* Connection group */
    struct optix_group *conn = optix_add_group(
        parser, "Connection", "Database connection options"
    );
    optix_group_add_option(conn, 'H', "host", OPTIX_NARGS_1,
                              OPTIX_TYPE_STRING, "Database host", "HOST");
    optix_group_add_option(conn, 'p', "port", OPTIX_NARGS_1,
                              OPTIX_TYPE_INT, "Database port", "PORT");
    optix_group_add_option(conn, 'u', "user", OPTIX_NARGS_1,
                              OPTIX_TYPE_STRING, "Database user", "USER");
    optix_group_add_option(conn, 'd', "database", OPTIX_NARGS_1,
                              OPTIX_TYPE_STRING, "Database name", "DB");

    /* Output group */
    struct optix_group *out = optix_add_group(
        parser, "Output", "Output formatting options"
    );
    optix_group_add_option(out, 'f', "format", OPTIX_NARGS_1,
                              OPTIX_TYPE_STRING, "Output format (csv,json,table)", "FMT");
    optix_group_add_option(out, 'o', "output", OPTIX_NARGS_1,
                              OPTIX_TYPE_STRING, "Output file", "FILE");

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return 0;
    }

    printf("Connecting to %s:%d as %s@%s\n",
           optix_get_string(result, "host"),
           optix_get_int(result, "port"),
           optix_get_string(result, "user"),
           optix_get_string(result, "database"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 下一步

- [子命令](./subcommands) —— 嵌套命令结构
- [帮助排版](./help-formatting) —— 自定义帮助输出
- [API：分组](../api/groups) —— 完整 API 参考
