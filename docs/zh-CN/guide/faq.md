---
title: 常见问题
description: optix 常见问题解答
---

# 常见问题

optix 的常见问题解答。

## 通用

### optix 是什么？

optix 是一个生产级的 C/C++ 命令行参数解析库，提供简洁的 API 来定义命令行选项、位置参数、子命令等。

### 需要哪个 C 标准？

optix 要求 C99 或更高版本；C++ 包装层要求 C++20。

### 有依赖吗？

没有。optix 是零依赖库，只使用 C 标准库。

### 线程安全吗？

解析器实例**不是**线程安全的，每个线程应各自创建解析器。解析结果（`optix_result`）一旦创建，就可以在多线程中并发读取。

## 用法

### 怎么把选项设为必填？

```c
struct optix_option *opt = optix_add_option(parser, 'o', "output",
    OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output file", "output");
optix_option_set_required(opt, true);
```

### 怎么加一个布尔开关？

```c
/* --verbose sets verbose to true */
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose output", "verbose");
```

### 怎么处理未知选项？

解析后检查错误码：

```c
struct optix_result *result = optix_parse(parser, argc, argv);
if (optix_result_error_code(result) == OPTIX_ERROR_AMBIGUOUS_OPTION) {
    fprintf(stderr, "Unknown option: %s\n", optix_result_error(result));
}
```

### 能不能从字符串而不是 argv 解析？

optix 从 `argc`/`argv` 数组解析。若要从字符串解析，请先把它拆成数组。

### 怎么取多值选项的全部值？

```c
optix_add_option(parser, 'f', "files", OPTIX_NARGS_STAR,
                    OPTIX_TYPE_STRING, "Input files", "files");

/* After parsing */
size_t count = optix_get_count(result, "files");
for (size_t i = 0; i < count; i++) {
    const char *file = optix_get_string_at(result, "files", i);
    printf("File %zu: %s\n", i, file);
}
```

### 怎么加子命令？

```c
struct optix_command *cmd = optix_add_command(parser, "init",
    "Initialize project", init_callback);
struct optix *sub_parser = optix_command_get_parser(cmd);
optix_add_option(sub_parser, 'f', "force", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Force init", NULL);
```

## 错误

### `OPTIX_ERROR_OUT_OF_MEMORY` 是什么意思？

内存分配失败。可能的原因：

- 使用了返回 NULL 的自定义分配器
- 系统内存不足
- 解析器的选项/参数过多

### 怎么拿到详细的错误信息？

```c
const char *error = optix_result_error(result);
optix_error_code code = optix_result_error_code(result);
fprintf(stderr, "Error (%d): %s\n", code, error);
```

### 可以自定义错误信息吗？

不能直接改。库生成的是标准化错误信息。你可以在应用中检查错误码并输出自己的信息。

## 构建

### 怎么配合 CMake 使用？

```cmake
include(FetchContent)
FetchContent_Declare(
  optix
  GIT_REPOSITORY https://github.com/hexminds/optix.git
  GIT_TAG v0.1.0
)
FetchContent_MakeAvailable(optix)
target_link_libraries(your_target PRIVATE optix::optix)
```

### 怎么只构建静态库？

```bash
cmake -B build -DOPTIX_BUILD_SHARED=OFF -DOPTIX_BUILD_STATIC=ON
```

### 怎么用 sanitizer 跑测试？

```bash
cmake -B build \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined" \
  -DOPTIX_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build
```

## 参与贡献

### 在哪里报 bug？

使用 GitHub 上的 [bug 报告模板](https://github.com/hexminds/optix/issues/new?template=bug_report.yml)。

### 怎么运行格式化工具？

```bash
./scripts/format.sh
```

### 怎么运行静态分析？

```bash
./scripts/lint.sh
```
