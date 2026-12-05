---
title: 性能
description: optix 的性能特征与优化建议
---

# 性能

optix 的性能特征与优化建议。

## 基准测试

运行内置基准：

```bash
cmake -B build -DOPTIX_BUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/benchmarks/bench_optix
```

### 典型结果

| 操作 | 耗时 |
|------|------|
| 创建解析器（5 个选项） | ~30 μs |
| 解析 6 个参数 | ~5 μs |
| 解析 20 个选项 | ~15 μs |
| 带子命令的解析器 | ~8 μs |

## 性能特征

- **创建解析器**：O(n)，n 为选项数量
- **解析**：O(n)，n 为参数数量
- **内存**：O(n)，n 为选项数加解析值数量
- **字符串处理**：尽量零拷贝

## 优化建议

### 1. 复用解析器

解析器创建一次，反复使用：

```c
/* Good: create once */
struct optix *parser = create_parser();

for (int i = 0; i < batch_size; i++) {
    struct optix_result *result = optix_parse(parser, argc, argv);
    process(result);
    optix_result_free(result);
}

optix_free(parser);

/* Bad: creating parser for each parse */
for (int i = 0; i < batch_size; i++) {
    struct optix *parser = create_parser(); /* Wasteful! */
    struct optix_result *result = optix_parse(parser, argc, argv);
    optix_result_free(result);
    optix_free(parser);
}
```

### 2. 使用静态分配器

批量处理时，用 arena 分配器：

```c
static char arena[1024 * 1024];
static size_t arena_offset = 0;

void *arena_alloc(size_t size, void *user_data) {
    (void)user_data;
    size = (size + 7) & ~(size_t)7;
    if (arena_offset + size > sizeof(arena)) return NULL;
    void *ptr = &arena[arena_offset];
    arena_offset += size;
    return ptr;
}

void arena_free(void *ptr, void *user_data) {
    (void)ptr; (void)user_data;
}
```

### 3. 减少选项数量

选项越少，解析越快。可以考虑把相关选项归组，或改用子命令。

### 4. 优先用短选项

短选项（`-v`）的匹配比长选项（`--verbose`）略快。

## 内存占用

- 每个解析器：基础约 512 字节，每个选项约 128 字节
- 每个解析结果：基础约 256 字节，每个解析值约 64 字节
- 字符串会被复制进结果，不保留指向原 argv 的指针

## 与手写解析的对比

对简单场景，optix 相比手写的 `getopt` 风格解析多出约 2–5 μs 开销。这个开销对绝大多数应用可以忽略，而换来的是：

- 类型检查与转换
- 帮助生成
- 错误处理
- Unicode 支持
- 配置文件支持

对于对性能极其敏感的路径（例如要解析上百万组参数），可以考虑手写解析，并在面向用户的接口层用 optix 做校验。
