---
title: 环境变量与配置
description: 演示从环境变量与配置文件读取选项值
---

# 环境变量与配置

演示如何从环境变量与配置文件读取选项值。

## 运行

```bash
MYAPP_OUTPUT_DIR=./out MYAPP_VERBOSE=1 ./env_config
./env_config --output-dir /custom/path
MYAPP_COLOR=blue ./env_config
```

## 演示要点

- 用 `optix_set_env_prefix()` 自动按前缀查找环境变量
- 用 `optix_option_set_env()` 显式绑定环境变量
- 优先级：命令行参数 > 环境变量 > 默认值
- 配置文件加载的常见写法

## 完整代码

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("env_config",
        "Demonstrate env vars and config files");

    optix_set_env_prefix(parser, "MYAPP");

    struct optix_option *output_opt = optix_add_option(
        parser, 'o', "output-dir", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Output directory", "output_dir");
    optix_option_set_env(output_opt, "MYAPP_OUTPUT_DIR");
    optix_option_set_default(output_opt, "/tmp/output");

    struct optix_option *verbose_opt = optix_add_option(
        parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Verbose output", NULL);
    optix_option_set_action(verbose_opt, OPTIX_STORE_TRUE);
    optix_option_set_env(verbose_opt, "MYAPP_VERBOSE");

    struct optix_option *color_opt = optix_add_option(
        parser, 'c', "color", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Color", "color");
    optix_option_set_env(color_opt, "MYAPP_COLOR");
    optix_option_set_default(color_opt, "auto");

    const char *argv[] = {"env_config"};
    struct optix_result *result = optix_parse(parser, 1, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("output-dir: %s\n", optix_get_string(result, "output_dir"));
    printf("verbose:    %s\n",
           optix_get_bool(result, "verbose") ? "yes" : "no");
    printf("color:      %s\n", optix_get_string(result, "color"));

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```
