---
title: 惰性默认值
description: 在解析时按需计算默认值，而不是预先写死
---

# 惰性默认值

惰性默认值让你在解析时按需计算默认值，而不是预先指定静态默认值。当默认值依赖运行期状态（环境变量、当前目录或其他选项）时，这种方式很有用。

## 工作机制

当某个选项没有在命令行上给出时，惰性默认函数会被调用来算出取值。该函数收到注册时设定的用户数据，返回一个字符串作为该选项的值。

## 示例

```c
#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

// Lazy default that reads from an environment variable
static const char *env_default(void *user_data) {
    const char *env_name = (const char *)user_data;
    const char *val = getenv(env_name);
    return val ? val : "unknown";
}

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "App with lazy defaults");

    struct optix_option *opt = optix_add_option(
        parser, 'o', "output", OPTIX_NARGS_1,
        OPTIX_TYPE_STRING, "Output file", "output");

    // Set lazy default: falls back to OUTPUT_FILE env var
    optix_option_set_lazy_default(opt, env_default, "OUTPUT_FILE");

    struct optix_result *result = optix_parse(parser, argc, argv);

    // If --output was not given, the lazy function was called
    const char *output = optix_get_string(result, "output");
    printf("Output: %s\n", output ? output : "(none)");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 行为说明

- 惰性默认值在解析**之后**的 apply_defaults 阶段求值
- 若选项已在命令行上显式给出，惰性函数**不会**被调用
- 同时设置了静态默认值与惰性默认值时，惰性默认值优先
- 配置文件里的取值优先于惰性默认值；完整顺序是命令行、环境变量、配置文件、惰性默认值、声明的默认值（ADR-0006）
- 把 `fn` 设为 `NULL` 即清除惰性默认值

## API

```c
void optix_option_set_lazy_default(struct optix_option *option,
                                      optix_lazy_default_fn fn,
                                      void *user_data);
```

| 参数 | 说明 |
|-----------|-------------|
| `option` | 要配置的选项 |
| `fn` | 惰性默认函数，传 `NULL` 表示清除 |
| `user_data` | 每次调用 `fn` 时传入的不透明指针 |

惰性默认函数的签名是：

```c
typedef const char *(*optix_lazy_default_fn)(void *user_data);
```
