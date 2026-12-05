---
title: 分组 API
description: 把选项归入逻辑分组，改善帮助输出
---

# 分组 API

把选项归入逻辑分组，让帮助输出更有条理。

## 函数

### `optix_add_group`

```c
struct optix_group *optix_add_group(struct optix *parser,
                                          const char *title,
                                          const char *description);
```

创建新的参数分组。

**参数：**
- `title` —— 帮助输出中显示的分组标题
- `description` —— 标题下方的可选描述

**返回：** 分组指针；失败返回 NULL。

### `optix_group_add_option`

```c
void optix_group_add_option(struct optix_group *group,
                               struct optix_option *option);
```

把选项加入分组。

## 示例

```c
struct optix *parser = optix_new("myapp", "Application");

/* Create a group */
struct optix_group *network = optix_add_group(parser,
    "Network Options", "Configure network settings");

/* Add options to the group */
struct optix_option *host_opt = optix_add_option(parser,
    'H', "host", OPTIX_NARGS_1, OPTIX_TYPE_STRING,
    "Server host", "host");
optix_group_add_option(network, host_opt);

struct optix_option *port_opt = optix_add_option(parser,
    'p', "port", OPTIX_NARGS_1, OPTIX_TYPE_INT,
    "Server port", "port");
optix_group_add_option(network, port_opt);
```

帮助输出：

```
usage: myapp [-h] [-H HOST] [-p PORT]

Application

Network Options:
  Configure network settings
  -H, --host HOST  Server host
  -p, --port PORT  Server port
```

## 注意事项

- 未加入任何分组的选项出现在默认的 "options" 分组中
- 分组按创建顺序显示
- 分组可以与互斥组配合使用
