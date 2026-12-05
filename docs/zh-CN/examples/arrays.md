---
title: 数组与列表
description: 用 STAR 与 PLUS 两种 nargs 处理多值参数
---

# 数组与列表

用 `nargs=STAR` 与 `nargs=PLUS` 处理多值参数。

## 零个或多个取值

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("cat", "Concatenate files");

    optix_add_option(parser, 'f', "files", OPTIX_NARGS_STAR,
                        OPTIX_TYPE_STRING, "Input files", "files");

    struct optix_result *result = optix_parse(parser, argc, argv);
    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    size_t count = optix_get_count(result, "files");
    printf("Received %zu files:\n", count);

    for (size_t i = 0; i < count; i++) {
        const char *file = optix_get_string_at(result, "files", i);
        printf("  %zu: %s\n", i + 1, file);
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

```bash
$ ./cat -f file1.txt file2.txt file3.txt
Received 3 files:
  1: file1.txt
  2: file2.txt
  3: file3.txt
```

## 一个或多个取值

```c
struct optix *parser = optix_new("compile", "Compile source files");

optix_add_option(parser, 'I', "include", OPTIX_NARGS_PLUS,
                    OPTIX_TYPE_STRING, "Include paths", "includes");
optix_add_positional(parser, OPTIX_NARGS_PLUS, OPTIX_TYPE_STRING,
                        "Source files", "sources");
```

```bash
$ ./compile -I /usr/include /usr/local/include src/main.c src/util.c
```

## Append 动作

```c
struct optix *parser = optix_new("app", "Application");

optix_add_option(parser, 'D', "define", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Define macro", "defines");
optix_option_set_action(/* ... */, OPTIX_APPEND);
```

```bash
$ ./app -D DEBUG -D RELEASE -D VERSION=2
```

## 读取数组

```c
size_t count = optix_get_count(result, "files");
for (size_t i = 0; i < count; i++) {
    const char *val = optix_get_string_at(result, "files", i);
    /* Process val */
}
```

## 位置参数与选项混用

```c
struct optix *parser = optix_new("cp", "Copy files");

optix_add_option(parser, 'r', "recursive", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Recursive copy", "recursive");
optix_add_positional(parser, OPTIX_NARGS_PLUS, OPTIX_TYPE_STRING,
                        "Source files", "sources");
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Destination", "dest");
```

```bash
$ cp -r src/ lib/ /backup/
```
