---
title: 错误处理
description: 优雅地处理解析错误
---

# 错误处理

optix 为参数解析提供了完整的错误处理机制。

## 错误类型

| 错误码 | 说明 |
|------------|------|
| `OPTIX_OK` | 解析成功 |
| `OPTIX_ERROR_UNKNOWN` | 未知错误 |
| `OPTIX_ERROR_MISSING_ARGUMENT` | 缺少必填参数 |
| `OPTIX_ERROR_INVALID_VALUE` | 值转换失败 |
| `OPTIX_ERROR_TOO_MANY_ARGUMENTS` | 参数过多 |
| `OPTIX_ERROR_AMBIGUOUS_OPTION` | 选项存在歧义 |
| `OPTIX_ERROR_CONFLICT` | 选项冲突 |
| `OPTIX_ERROR_OUT_OF_MEMORY` | 内存不足 |
| `OPTIX_ERROR_INVALID_CONFIG` | 配置无效 |

## 基本错误处理

```c
struct optix_result *result = optix_parse(
    parser, argc, argv
);

if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    optix_result_free(result);
    optix_free(parser);
    return 1;
}
```

## 错误信息

### 自动生成的错误信息

optix 会生成描述清晰的错误信息：

```
Error: unrecognized option '--foo'
Error: option '--output' requires an argument
Error: invalid integer value: 'abc'
Error: expected 1 argument, got 2
```

### 补充上下文

```c
if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "Error: %s\n", optix_result_error(result));
    fprintf(stderr, "Run '--help' for usage information\n");
}
```

## 处理退出

### 帮助与版本

```c
if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
    /* --help or --version was invoked */
    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

### 以错误码退出

```c
if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
    int exit_code = optix_result_error_code(result);
    optix_result_free(result);
    optix_free(parser);
    return exit_code;
}
```

## 示例：完整的错误处理

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("server", "HTTP server");

    optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Port number", "PORT");
    optix_add_option(parser, 'H', "host", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Host address", "HOST");

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    /* Handle parse errors */
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        fprintf(stderr, "Try '--help' for more information\n");
        optix_result_free(result);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    /* Handle --help/--version */
    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        int code = optix_result_error_code(result);
        optix_result_free(result);
        optix_free(parser);
        return code;
    }

    /* Validate port range */
    int port = optix_get_int(result, "port");
    if (port < 1 || port > 65535) {
        fprintf(stderr, "Error: Port must be between 1 and 65535\n");
        optix_result_free(result);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    printf("Starting server on %s:%d\n",
           optix_get_string(result, "host"), port);

    optix_result_free(result);
    optix_free(parser);
    return EXIT_SUCCESS;
}
```

## 错误处理最佳实践

1. **始终检查错误** —— 不要假设解析一定成功
2. **给出有用的信息** —— 告诉用户怎么修正
3. **提示用法** —— 引导用户查看 `--help`
4. **解析后再校验** —— 检查取值范围与约束
5. **清理资源** —— 每条退出路径都要释放结果与解析器

## 下一步

- [内存管理](./memory) —— 正确的清理模式
- [API：错误码](../api/errors) —— 完整 API 参考
