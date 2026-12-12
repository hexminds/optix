---
title: 生成 man 手册页
description: 直接从解析器定义生成 groff/troff 格式的 Unix 手册页
---

# 生成 man 手册页

optix 可以直接从解析器定义生成 groff/troff 格式的 Unix 手册页，输出遵循标准 man 手册的章节约定。

## 快速开始

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("myapp", "My application");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Enable verbose output", NULL);
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Input file", "input");

    // Generate to stdout (pipe to man)
    optix_generate_manpage(parser, stdout);

    // Or save to a file
    optix_generate_manpage_file(parser, "myapp.1");

    optix_free(parser);
    return 0;
}
```

## 查看生成的手册页

```bash
# Generate and view directly
./myapp --help | groff -man -Tutf8 | less

# Save and view
./myapp > myapp.1
man ./myapp.1
```

## 生成的章节

生成的手册页包含以下标准章节：

| 章节 | 内容 |
|---------|---------|
| **NAME** | 程序名与简短描述 |
| **SYNOPSIS** | 用法概要，含全部选项与位置参数 |
| **DESCRIPTION** | 完整程序描述 |
| **OPTIONS** | 全部选项的详细列表，含标志、类型与帮助文本 |
| **EXAMPLES** | 用法示例占位 |
| **SEE ALSO** | 相关参考 |
| **AUTHORS** | 程序作者 |

## API 参考

| 函数 | 说明 |
|----------|-------------|
| `optix_generate_manpage(parser, fp)` | 把手册页写入 FILE 流 |
| `optix_generate_manpage_file(parser, filename)` | 把手册页写入文件 |

两个函数成功返回 `0`，失败返回 `-1`。
