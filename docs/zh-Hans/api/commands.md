---
title: 命令 API
description: 多命令命令行应用的子命令支持
---

# 命令 API

多命令命令行应用的子命令支持。

## 函数

### `optix_add_command`

```c
struct optix_command *optix_add_command(struct optix *parser,
                                              const char *name,
                                              const char *help,
                                              optix_callback_fn callback);
```

添加一个自带解析器的子命令。

**参数：**
- `name` —— 命令行上出现的子命令名称
- `help` —— 该子命令的帮助文本
- `callback` —— 选中该子命令时调用的函数

**返回：** 命令指针；失败返回 NULL。

### `optix_command_get_parser`

```c
struct optix *optix_command_get_parser(struct optix_command *command);
```

取子命令的解析器，以便为其添加专属选项。

## 示例

```c
#include <optix/optix.h>
#include <stdio.h>

void init_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    printf("Initializing project...\n");
    bool force = optix_get_bool(result, "force");
    if (force) printf("Forced initialization\n");
}

void build_callback(struct optix *parser, void *data) {
    struct optix_result *result = (struct optix_result *)data;
    const char *target = optix_get_string(result, "target");
    printf("Building target: %s\n", target ? target : "default");
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("mytool", "Build tool");

    /* Add init subcommand */
    struct optix_command *init_cmd = optix_add_command(
        parser, "init", "Initialize project", init_callback);
    struct optix *init_parser = optix_command_get_parser(init_cmd);
    optix_add_option(init_parser, 'f', "force", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Force init", "force");

    /* Add build subcommand */
    struct optix_command *build_cmd = optix_add_command(
        parser, "build", "Build project", build_callback);
    struct optix *build_parser = optix_command_get_parser(build_cmd);
    optix_add_option(build_parser, 't', "target", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Build target", "target");

    /* Parse and execute */
    struct optix_result *result = optix_parse(parser, argc, argv);
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

用法：

```bash
mytool init --force
mytool build --target release
```

## 注意事项

- 每个子命令都有自己独立的解析器
- 子命令与父级之间不共享选项
- 子命令的回调收到的是父级的解析结果
- 只有子命令自身参数解析成功后才调用回调；解析失败时通过结果返回错误，不调用回调
- 子命令可以再带子命令（嵌套）
