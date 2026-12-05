---
title: 错误处理
description: 演示完整的错误处理与详细诊断
---

# 错误处理

演示完整的错误处理与详细诊断。

## 运行

```bash
./error_handling --port abc              # Invalid value
./error_handling --name foo --name bar   # Too many values
./error_handling                         # Missing required option
./error_handling --unknown-flag          # Unknown option
./error_handling --verbose               # Missing value for --name
```

## 演示要点

- 错误码枚举（`OPTIX_OK`、`OPTIX_ERROR_INVALID_VALUE` 等）
- 用 `optix_result_error()` 取人类可读的错误信息
- 用 `optix_result_error_code()` 做程序化分支
- 对拼错的选项给出「你是不是想用……」的建议
- 必填选项的校验

## 完整代码

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("error_handling",
        "Demonstrate error handling");

    struct optix_option *name_opt = optix_add_option(
        parser, 'n', "name", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "User name", "name");
    optix_option_set_required(name_opt, true);

    optix_add_option(parser, 'p', "port", OPTIX_NARGS_1,
        OPTIX_TYPE_INT, "Port number", "port");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
        OPTIX_TYPE_NONE, "Verbose", NULL);

    const char *argv[] = {"error_handling", "--port", "abc"};
    struct optix_result *result = optix_parse(parser, 3, argv);

    switch (optix_result_error_code(result)) {
    case OPTIX_OK:
        printf("Parsed successfully\n");
        break;
    case OPTIX_ERROR_MISSING_ARGUMENT:
        fprintf(stderr, "Missing required argument: %s\n",
                optix_result_error(result));
        break;
    case OPTIX_ERROR_INVALID_VALUE:
        fprintf(stderr, "Invalid value: %s\n",
                optix_result_error(result));
        break;
    case OPTIX_ERROR_UNKNOWN:
        fprintf(stderr, "Unknown option: %s\n",
                optix_result_error(result));
        break;
    case OPTIX_ERROR_AMBIGUOUS_OPTION:
        fprintf(stderr, "Ambiguous option: %s\n",
                optix_result_error(result));
        break;
    default:
        fprintf(stderr, "Error (%d): %s\n",
                optix_result_error_code(result),
                optix_result_error(result));
        break;
    }

    printf("Error string: %s\n",
           optix_error_string(optix_result_error_code(result)));

    optix_result_free(result);
    optix_free(parser);
    return optix_result_error_code(result) != OPTIX_OK ? 1 : 0;
}
```
