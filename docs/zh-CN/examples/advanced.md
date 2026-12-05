---
title: 高级特性
description: 演示回调、store_const、必填选项与多特性组合
---

# 高级特性

演示回调、store_const、必填选项，以及把它们组合到一个真实命令行工具里。

## 运行

```bash
./advanced --log
./advanced --log-level debug
./advanced --config /etc/myapp.conf
./advanced --dry-run --verbose
```

## 演示要点

- 用 `optix_option_set_callback()` 设置选项回调
- 用 `OPTIX_STORE_CONST` 动作写入常量
- 用 `optix_option_set_required()` 设置必填选项
- 在同一个命令行工具中组合多种特性

## 完整代码

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

static int dry_run = 0;
static int log_enabled = 0;

static void on_log(struct optix *parser, void *data) {
    (void)parser; (void)data;
    log_enabled = 1;
    printf("[callback] Logging enabled\n");
}

static void on_dry_run(struct optix *parser, void *data) {
    (void)parser; (void)data;
    dry_run = 1;
    printf("[callback] Dry run mode\n");
}

int main(void) {
    struct optix *parser = optix_new("advanced",
        "Demonstrate advanced features");

    struct optix_option *log_opt = optix_add_option(
        parser, 'l', "log", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Enable logging", NULL);
    optix_option_set_action(log_opt, OPTIX_STORE_TRUE);
    optix_option_set_callback(log_opt, on_log, NULL);

    struct optix_option *log_level_opt = optix_add_option(
        parser, 0, "log-level", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Log level", "level");
    optix_option_set_default(log_level_opt, "info");
    const char *levels[] = {"debug", "info", "warn", "error"};
    optix_option_set_choices(log_level_opt, levels, 4);

    struct optix_option *config_opt = optix_add_option(
        parser, 0, "config", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
        "Config file", "file");
    optix_option_set_required(config_opt, true);

    struct optix_option *dry_run_opt = optix_add_option(
        parser, 0, "dry-run", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Dry run mode", NULL);
    optix_option_set_action(dry_run_opt, OPTIX_STORE_CONST);
    optix_option_set_const(dry_run_opt, "true");
    optix_option_set_callback(dry_run_opt, on_dry_run, NULL);

    struct optix_option *verbose_opt = optix_add_option(
        parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Verbose output", NULL);
    optix_option_set_action(verbose_opt, OPTIX_STORE_TRUE);

    const char *argv[] = {"advanced", "--config", "/etc/myapp.conf",
                          "--dry-run", "--verbose"};
    struct optix_result *result = optix_parse(parser, 5, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    printf("config:   %s\n", optix_get_string(result, "config"));
    printf("verbose:  %s\n",
           optix_get_bool(result, "verbose") ? "yes" : "no");
    printf("dry_run:  %s\n", dry_run ? "yes" : "no");
    printf("log:      %s\n", log_enabled ? "yes" : "no");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```
