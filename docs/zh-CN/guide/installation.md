---
title: 安装
description: 如何安装 optix 并集成到你的项目中
---

# 安装

optix 的设计目标就是易于集成。选择最适合你项目的方式即可。

## 环境要求

- 支持 C99 或更高版本的 **C 编译器**（GCC、Clang、MSVC）
- 支持 C++11 或更高版本的 **C++ 编译器**（用于 C++ 绑定）
- 无外部依赖

## 方式一：直接复制源码（推荐）

最简单的做法——把源码文件直接复制进你的项目：

```
your-project/
├── include/
│   └── optix/
│       └── optix.h
└── src/
    └── optix.c
```

然后与你的项目一起编译：

```bash
gcc -o myapp main.c src/optix.c -Iinclude
```

## 方式二：Git 子模块

把 optix 添加为 git 子模块：

```bash
git submodule add https://github.com/hexminds/optix.git vendor/optix
git submodule update --init --recursive
```

编译命令：

```bash
gcc -o myapp main.c vendor/optix/src/optix.c \
    -Ivendor/optix/include
```

## 方式三：CMake

如果你的项目使用 CMake，把 optix 作为子目录加入：

```cmake
# 在你的 CMakeLists.txt 中
add_subdirectory(vendor/optix)
target_link_libraries(myapp PRIVATE optix)
```

然后在 vendor 目录中拉取源码：

```bash
cd vendor
git clone https://github.com/hexminds/optix.git
```

## 方式四：Makefile

面向基于 Makefile 的项目：

```makefile
CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Iinclude
SOURCES = main.c vendor/optix/src/optix.c

myapp: $(SOURCES)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f myapp
```

## 方式五：Meson

```ini
# meson.build
project('myapp', 'c', version: '1.0')

optix_dep = subproject('optix')
executable('myapp', 'main.c', dependencies: optix_dep.get_dependency('optix'))
```

## 验证安装

写一个最小测试程序：

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    printf("optix version: %s\n", optix_version_string());
    return 0;
}
```

编译并运行：

```bash
gcc -o test test.c src/optix.c -Iinclude
./test
# 输出：optix version: 0.1.0
```

## 各平台说明

### Windows（MSVC）

```cmd
cl /std:c11 /I include main.c src\optix.c
```

### macOS

```bash
clang -o myapp main.c src/optix.c -Iinclude
```

### 交叉编译

```bash
arm-none-eabi-gcc -o myapp main.c src/optix.c -Iinclude
```

## 下一步

- [五分钟上手](./quick-start) - 构建你的第一个 CLI 应用
- [解析器](./parser) - 了解解析器的配置方式
