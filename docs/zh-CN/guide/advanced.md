---
title: 进阶用法
description: 面向高阶用户的高级特性与模式
---

# 进阶用法

本指南介绍面向高阶用户的高级特性与常见模式。

## 目录

- [从文件展开参数](#从文件展开参数)
- [自定义错误处理](#自定义错误处理)
- [可复用的解析器组件](#可复用的解析器组件)
- [动态注册选项](#动态注册选项)
- [线程安全](#线程安全)
- [嵌入到库中](#嵌入到库中)
- [测试策略](#测试策略)

## 从文件展开参数

启用 `@file` 展开后，可以从文件读取参数：

```c
optix_set_fromfile_prefix_chars(parser, "@");

struct optix_result *result = optix_parse(parser, argc, argv);
```

这样用户就可以写：

```bash
myapp @args.txt
```

其中 `args.txt` 的内容是：

```
--output result.txt
--verbose
input.dat
```

每行被当作一个独立参数；以 `#` 开头的行是注释。

## 自定义错误处理

通过检查错误码覆盖默认的错误行为：

```c
struct optix_result *result = optix_parse(parser, argc, argv);
optix_error_code code = optix_result_error_code(result);

switch (code) {
case OPTIX_OK:
    /* Parse successful */
    break;

case OPTIX_ERROR_MISSING_ARGUMENT:
    fprintf(stderr, "Missing required argument: %s\n",
            optix_result_error(result));
    optix_print_usage(parser);
    break;

case OPTIX_ERROR_INVALID_VALUE:
    fprintf(stderr, "Invalid value: %s\n",
            optix_result_error(result));
    break;

case OPTIX_ERROR_CONFLICT:
    fprintf(stderr, "Conflicting options: %s\n",
            optix_result_error(result));
    break;

default:
    fprintf(stderr, "Parse error (%d): %s\n", code,
            optix_result_error(result));
    break;
}

optix_result_free(result);
```

## 可复用的解析器组件

把解析器配置拆成可组合的模块：

```c
/* common_options.h - Shared option setup */
void add_common_options(struct optix *parser) {
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", "verbose");
    optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Quiet mode", "quiet");
    optix_add_option(parser, 0, "log-level", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Log level", "log_level");
}

/* main.c - Use the shared setup */
int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "My application");
    add_common_options(parser);
    /* Add app-specific options... */
}
```

## 动态注册选项

按运行期配置注册选项：

```c
void add_dynamic_options(struct optix *parser, const char **option_names,
                         size_t count) {
    for (size_t i = 0; i < count; i++) {
        char dest[64];
        snprintf(dest, sizeof(dest), "opt_%zu", i);
        optix_add_option(parser, 0, option_names[i], OPTIX_NARGS_1,
                            OPTIX_TYPE_STRING, NULL, dest);
    }
}
```

## 线程安全

optix 的解析器实例**不是**线程安全的。需要并发时：

1. **独立实例**：每个线程应有自己的解析器
2. **只读共享**：解析器创建完成后，若只做只读访问便可共享
3. **结果相互独立**：每个 `optix_result` 都是独立的

```c
/* Thread-safe pattern */
void *thread_func(void *arg) {
    struct optix *my_parser = optix_new("worker", "Worker thread");
    /* Each thread creates its own parser */
    optix_add_option(my_parser, 'i', "id", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Worker ID", "id");

    struct optix_result *result = optix_parse(my_parser, argc, argv);
    /* Process result... */
    optix_result_free(result);
    optix_free(my_parser);
    return NULL;
}
```

## 嵌入到库中

在库中使用 optix 时：

1. **不要全局安装解析器** —— 每个库组件应自己持有解析器
2. **给 dest 加命名空间前缀** —— 用 `prefix_option` 避免名称冲突
3. **隐藏实现细节** —— 公开 API 里用不透明指针

```c
/* mylib.h */
typedef struct mylib_config mylib_config;

mylib_config *mylib_config_parse(int argc, const char **argv);
void mylib_config_free(mylib_config *config);

/* mylib.c */
struct mylib_config {
    struct optix_result *result;
};

mylib_config *mylib_config_parse(int argc, const char **argv) {
    struct optix *parser = optix_new("mylib", "My library");
    /* Configure options with "mylib_" prefix */
    optix_add_option(parser, 'v', "mylib-verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose", "mylib_verbose");

    struct optix_result *result = optix_parse(parser, argc, argv);
    if (optix_result_error_code(result) != OPTIX_OK) {
        optix_result_free(result);
        optix_free(parser);
        return NULL;
    }

    mylib_config *config = malloc(sizeof(mylib_config));
    config->result = result;
    optix_free(parser);  /* Parser can be freed after parsing */
    return config;
}
```

## 测试策略

### 单元测试解析器

```c
#include <assert.h>
#include <optix/optix.h>

void test_verbose_flag(void) {
    struct optix *parser = optix_new("test", NULL);
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, NULL, "verbose");

    const char *argv[] = {"test", "--verbose"};
    struct optix_result *result = optix_parse(parser, 2, argv);

    assert(optix_result_error_code(result) == OPTIX_OK);
    assert(optix_get_bool(result, "verbose") == true);

    optix_result_free(result);
    optix_free(parser);
}
```

### 测试错误场景

```c
void test_missing_required(void) {
    struct optix *parser = optix_new("test", NULL);
    struct optix_option *opt = optix_add_positional(
        parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING, NULL, "input");
    optix_option_set_required(opt, true);

    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);

    assert(optix_result_error_code(result) == OPTIX_ERROR_MISSING_ARGUMENT);

    optix_result_free(result);
    optix_free(parser);
}
```

### 配合临时配置文件测试

```c
void test_config_loading(void) {
    /* Create temp config file */
    FILE *f = fopen("test.conf", "w");
    fprintf(f, "output = result.txt\nverbose = true\n");
    fclose(f);

    struct optix *parser = optix_new("test", NULL);
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, NULL, "output");
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, NULL, "verbose");

    optix_error_code err = optix_load_config(parser, "test.conf");
    assert(err == OPTIX_OK);

    /* Parse without command-line args (uses config values) */
    const char *argv[] = {"test"};
    struct optix_result *result = optix_parse(parser, 1, argv);

    assert(strcmp(optix_get_string(result, "output"), "result.txt") == 0);
    assert(optix_get_bool(result, "verbose") == true);

    optix_result_free(result);
    optix_free(parser);
    remove("test.conf");
}
```
