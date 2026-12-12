---
title: 示例
description: 浏览演示 optix 各项能力的示例程序
---

# 示例

浏览演示 optix 各项能力的示例程序。

## 示例列表

| 示例 | 说明 | 难度 |
|---------|-------------|------------|
| [基本用法](basic.md) | 简单的选项与位置参数解析 | 入门 |
| [标志与开关](flags.md) | 布尔标志与计数选项 | 入门 |
| [选项与类型](options.md) | 全部选项类型与自定义默认值 | 入门 |
| [枚举](enums.md) | 用枚举限定可选取值 | 入门 |
| [错误处理](error-handling.md) | 完整的错误诊断 | 入门 |
| [环境变量与配置](env-config.md) | 环境变量与配置文件加载 | 进阶 |
| [校验器](validators.md) | 自定义取值校验 | 进阶 |
| [参数分组](groups.md) | 更有条理的帮助输出 | 进阶 |
| [数组与列表](arrays.md) | 多值参数 | 进阶 |
| [子命令](subcommands.md) | 多命令的命令行应用 | 进阶 |
| [高级特性](advanced.md) | 回调、store_const、必填选项 | 高级 |
| [C++ 集成](cpp.md) | 现代 C++ 用法 | 高级 |
| [大型命令行应用](large-cli.md) | 贴近真实项目的结构 | 高级 |

## 构建示例

```bash
cmake -B build -DOPTIX_BUILD_EXAMPLES=ON
cmake --build build --parallel
```

## 快速开始

每个示例都是可直接运行的完整程序。复制代码、编译、运行：

```bash
gcc -o example examples/basic.c -Iinclude -Lbuild -loptix
./example --help
```
