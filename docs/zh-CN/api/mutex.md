---
title: 互斥 API
description: 互斥选项组用于阻止同时指定多个冲突选项
---

# 互斥 API

互斥选项组用于阻止在命令行上同时指定多个互相冲突的选项。

## 函数

### `optix_add_mutex`

```c
struct optix_mutex *optix_add_mutex(struct optix *parser,
                                          struct optix_group *group);
```

创建新的互斥选项组。组内最多只能有一个选项出现在命令行上。

**参数：**
- `parser` —— 要挂载互斥组的解析器。不得为 NULL。
- `group` —— 帮助输出中使用的可选展示分组。可以为 NULL。

**返回：** 新互斥组的指针；分配失败返回 NULL。

### `optix_mutex_add_option`

```c
void optix_mutex_add_option(struct optix_mutex *mutex,
                               struct optix_option *option);
```

把选项加入互斥组。

**参数：**
- `mutex` —— 互斥组。不得为 NULL。
- `option` —— 要加入的选项。不得为 NULL。

## 示例

```c
#include <optix/optix.h>

int main(void) {
    struct optix *parser = optix_new("tool", "Example tool");

    struct optix_group *grp = optix_add_group(parser, "Output", "Output format");
    struct optix_mutex *mutex = optix_add_mutex(parser, grp);

    struct optix_option *json_opt = optix_add_option(
        parser, 'j', "json", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Output as JSON", NULL);
    struct optix_option *csv_opt = optix_add_option(
        parser, 'c', "csv", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Output as CSV", NULL);

    optix_mutex_add_option(mutex, json_opt);
    optix_mutex_add_option(mutex, csv_opt);

    const char *argv[] = {"tool", "-j", "-c"};
    struct optix_result *result = optix_parse(parser, 3, argv);
    /* result->error_code == OPTIX_ERROR_CONFLICT */

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```
