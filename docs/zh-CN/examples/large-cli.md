---
title: 大型命令行应用
description: 复杂命令行工具的真实项目结构
---

# 大型命令行应用

复杂命令行工具的真实项目结构。

## 项目结构

```
myapp/
├── CMakeLists.txt
├── include/
│   └── myapp/
│       ├── app.h
│       ├── commands.h
│       └── config.h
├── src/
│   ├── main.c
│   ├── app.c
│   ├── commands/
│   │   ├── init.c
│   │   ├── build.c
│   │   └── deploy.c
│   └── config.c
└── tests/
    └── test_main.c
```

## 主入口

```c
/* src/main.c */
#include <optix/optix.h>
#include <stdio.h>

/* Forward declarations */
void register_init(struct optix *parser);
void register_build(struct optix *parser);
void register_deploy(struct optix *parser);

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("mytool",
        "A comprehensive project management tool");

    optix_set_epilog(parser,
        "Examples:\n"
        "  mytool init --name myproject\n"
        "  mytool build --target release\n"
        "  mytool deploy --env production");

    /* Register global options */
    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", "verbose");
    optix_add_option(parser, 'q', "quiet", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Quiet mode", "quiet");
    optix_add_option(parser, 0, "config", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Config file", "config");

    /* Register commands */
    register_init(parser);
    register_build(parser);
    register_deploy(parser);

    /* Parse */
    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 注册子命令

```c
/* src/commands/init.c */
#include <optix/optix.h>
#include <stdio.h>

static void init_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    const char *name = optix_get_string(result, "name");
    const char *template = optix_get_string(result, "template");
    bool force = optix_get_bool(result, "force");

    printf("Initializing project: %s\n", name ? name : ".");
    if (template) printf("  Template: %s\n", template);
    if (force) printf("  (forced)\n");
}

void register_init(struct optix *parser) {
    struct optix_command *cmd = optix_add_command(
        parser, "init", "Initialize a new project", init_callback);
    struct optix *sub = optix_command_get_parser(cmd);

    optix_add_option(sub, 'n', "name", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Project name", "name");
    optix_add_option(sub, 't', "template", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Project template", "template");
    optix_add_option(sub, 'f', "force", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Force initialization", "force");
}
```

```c
/* src/commands/build.c */
#include <optix/optix.h>
#include <stdio.h>

static void build_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    const char *target = optix_get_string(result, "target");
    bool release = optix_get_bool(result, "release");
    int jobs = optix_get_int(result, "jobs");

    printf("Building project...\n");
    printf("  Target: %s\n", target ? target : "default");
    printf("  Mode: %s\n", release ? "release" : "debug");
    if (jobs > 0) printf("  Jobs: %d\n", jobs);
}

void register_build(struct optix *parser) {
    struct optix_command *cmd = optix_add_command(
        parser, "build", "Build the project", build_callback);
    struct optix *sub = optix_command_get_parser(cmd);

    optix_add_option(sub, 't', "target", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Build target", "target");
    optix_add_option(sub, 'r', "release", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Release build", "release");
    optix_add_option(sub, 'j', "jobs", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Parallel jobs", "jobs");
}
```

## 最佳实践

1. **命令模块化**：每个子命令一个文件
2. **共享选项**：用辅助函数统一注册公共选项
3. **配置加载**：在解析命令行参数之前先加载配置
4. **错误处理**：各子命令保持一致的错误报告方式
5. **帮助组织**：选项较多时用分组
6. **测试**：每个子命令独立测试

## 与 CMake 集成

```cmake
# CMakeLists.txt
cmake_minimum_required(VERSION 3.20)
project(mytool VERSION 1.0.0 LANGUAGES C)

add_executable(mytool
    src/main.c
    src/commands/init.c
    src/commands/build.c
    src/commands/deploy.c
)

target_include_directories(mytool PRIVATE include)
target_link_libraries(mytool PRIVATE optix-static)

# Install
install(TARGETS mytool DESTINATION bin)
```
