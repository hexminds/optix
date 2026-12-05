---
title: 内部实现
description: 内部架构与实现细节
---

# 内部实现

optix 内部工作机制的技术细节。

## 架构

optix 按模块化组件组织：

```
src/
├── optix_parser.c      # Core parser lifecycle
├── optix_argument.c    # Option and positional creation
├── optix_namespace.c   # Parse result and value access
├── optix_action.c      # Action implementations
├── optix_validator.c   # Validation framework
├── optix_group.c       # Argument groups
├── optix_mutex.c       # Mutually exclusive groups
├── optix_command.c     # Subcommand support
├── optix_format.c      # Help output formatting
├── optix_error.c       # Error handling
├── optix_memory.c      # Custom allocator support
├── optix_config.c      # Config file loading
├── optix_complete.c    # Shell completion generation
├── optix_unicode.c     # UTF-8 support
├── optix_version.c     # Version information
├── optix_internal.c    # Internal utilities
└── optix_internal.h    # Internal data structures
```

## 数据结构

### 解析器（`struct optix`）

解析器是中心对象，其中持有：

- 程序名称与描述
- 选项与位置参数列表
- 分组列表
- 子命令列表
- 配置项（前缀字符、环境变量前缀等）

### 选项（`struct optix_option`）

每个选项保存：

- 短名与长名
- nargs、类型、动作
- 默认值与常量值
- 可选取值集合（用于枚举类型）
- 回调函数与数据
- 校验函数
- 帮助文本与 metavar
- 必填标志

### 结果（`struct optix_result`）

解析结果是解析值的一份不可变快照：

- 目标名称到值的映射
- 错误码与错误信息
- 子命令信息

## 解析算法

1. **初始化**：把所有选项置为默认值
2. **遍历**：逐个令牌扫描 argv
3. **选项匹配**：把令牌与短名/长名比对
4. **取值消费**：按 nargs 消费相应数量的后续令牌
5. **类型转换**：把字符串值转成选项声明的类型
6. **校验**：执行内置校验（类型、可选取值）与自定义校验器
7. **存储**：把转换后的值写入结果命名空间
8. **约束检查**：核对互斥分组与必填选项
9. **生成结果**：构建不可变的结果对象

## 内存管理

optix 采用两阶段内存模型：

1. **解析器生命周期**：所有解析器配置（选项、分组等）与解析器同生共死
2. **结果生命周期**：解析结果是独立对象，拥有自己的内存

字符串一律复制，因此解析器与结果都不会保留指向 argv 的指针。

## 线程安全

- 解析器的创建与修改**不是**线程安全的
- 解析结果可以**并发只读**
- 默认分配器是**全局状态** —— 必须在创建解析器之前设置

## 错误处理

错误存放在解析结果中，而不是使用 longjmp 或全局 errno。这样做的好处：

- 错误传播路径清晰
- 可携带多处错误细节
- 错误处理本身是线程安全的

## 后续考虑

- 编译期选项注册（C11 `_Generic`）
- 基于 arena 的分配，实现零堆分配
- 针对超大参数列表的流式解析模式
