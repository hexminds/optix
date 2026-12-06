---
title: 项目脚手架
description: 使用 optix init 创建可直接构建的 C 或 C++ 项目
---

# 项目脚手架

`optix init` 会创建一个分层组织的 C 或 C++ 项目：它已经接入 optix，使用
CMake 构建，并自带一个 CTest 冒烟测试。这是从安装好工具链到拥有一个可解析
命令行参数的程序之间最快的路径。

该命令位于本仓库的 `tools/optix`。它是开发工具：不会随库一起安装，不会改变
公开 API，并且只使用 Python 3 标准库。

## 环境要求

- Python 3.7 或更高版本
- CMake 3.23 或更高版本
- C99 或 C++20 编译器
- 生成项目使用 FetchContent 时需要 Git

## 不写 `python` 也能运行

在仓库克隆目录中可以直接使用启动器：

```sh
# Windows
tools\optix.cmd init myapp

# Unix：先赋予一次可执行权限，然后运行
chmod +x tools/optix
tools/optix init myapp
```

把 `tools` 目录加入 `PATH` 后，无需安装即可在任意目录输入 `optix init`。

发行包名为 `optix-cli`，安装后提供 `optix` 命令。在仓库根目录执行：

```sh
pipx install .
# 或者
python -m pip install --user .
```

之后在任意目录都可以使用 `optix init myapp`。拉取新代码后，用
`pipx install --force .` 或 `python -m pip install --user --force-reinstall .`
重新安装。

原有的 `python tools/optix init myapp` 方式仍然可用。

## 创建项目

在本仓库的克隆目录中运行：

```sh
python tools/optix init myapp
```

或者，在启用上面的启动器后运行：

```sh
optix init myapp
```

命令会依次询问项目名、语言、构建系统和依赖模式，然后写入项目。直接按回车
即可接受默认值。依赖模式默认是 vendor；传入 `--optix-fetchcontent` 或
`--optix-package` 可以切换。

要在当前目录中生成，省略目录参数：

```sh
python tools/optix init
```

要跳过全部提问，传入 `-y`；没有通过参数提供的答案都会使用默认值：

```sh
python tools/optix init myapp -y
```

## 选项

| 选项 | 含义 | 默认值 |
| --- | --- | --- |
| `DIRECTORY` | 目标目录。 | `.` |
| `--name NAME` | 项目名和可执行文件名。 | 目录名 |
| `--lang {c,cpp}` | 项目语言。 | `c` |
| `--build-system cmake` | 构建系统。优先实现 CMake，后续会扩展。 | `cmake` |
| `--optix-vendor` | 将 optix 源码复制到 `third_party/optix`，用于离线构建。 | 开启 |
| `--optix-fetchcontent` | 在配置阶段用 FetchContent 下载 optix。 | 关闭 |
| `--optix-package` | 使用已安装的 optix 包，调用 `find_package`。 | 关闭 |
| `--optix-tag TAG` | FetchContent 或 vendor 下载使用的 Git 引用。 | `v0.1.0` |
| `-y`, `--yes` | 不提问，接受默认值。 | 关闭 |
| `--force` | 允许写入非空目录。 | 关闭 |

除非传入 `--force`，否则工具会拒绝写入非空目录。传入 `--force` 时，旧的
`third_party/optix` 会被替换，其他已有文件不会被删除。项目名会在写入任何
内容之前校验。

## 生成的目录结构

两种语言生成相同的分层结构。扩展名随语言变化：C 使用 `.c`/`.h`，C++ 使用
`.cpp`/`.hpp`。

```
myapp/
  CMakeLists.txt
  .gitignore
  README.md
  include/myapp/app.h
  src/app.c
  src/main.c
  tests/CMakeLists.txt
  tests/test_app.c
  third_party/optix/    # 仅在使用 --optix-vendor 时
```

`src/app.c` 放置一个由测试覆盖的小函数。`src/main.c` 创建一个解析器，包含
`-h/--help`、`-V/--version`、`-v/--verbose`、`-n/--count` 以及一个可选的位置
参数 name。C++ 模板通过 `optix_c::Parser` 包装层使用同样的选项。

## 构建、运行与测试

默认的 vendor 模式既不需要 Git，也不需要网络。FetchContent 模式在首次配置时
两者都需要：

```sh
cd myapp
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

```sh
./build/myapp --help
./build/myapp World
./build/myapp -n 3 --verbose Alice
```

在 Windows 上，可执行文件是 `build/myapp.exe`。

## 使用已安装的 optix

传入 `--optix-package` 即可生成调用 `find_package` 的项目：

```sh
python tools/optix init myapp --optix-package
```

然后让 CMake 指向 optix 的安装前缀：

```sh
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/optix
```

所有模式都会优先链接 `optix::static`，不存在时回退到 `optix::optix`，因此
仅静态或仅共享的安装都可以工作。

## Vendor 源码（默认）

默认就是 vendor 模式，因此 `optix init myapp` 已经会把 optix 复制到
`third_party/optix`。传入 `--optix-vendor` 可以显式选择该模式：

```sh
python tools/optix init myapp --optix-vendor
```

命令在 optix 仓库中运行时，会复制当前检出的源码；作为已安装命令运行时，
会从 GitHub 下载 `--optix-tag` 对应的归档。生成的项目调用
`add_subdirectory(third_party/optix EXCLUDE_FROM_ALL)`，并关闭 optix 的测试、
示例、基准和安装规则。配置和构建都不需要网络，也不会写入 `build/_deps`。

代价是仓库体积增大：vendor 后的源码会随项目一起提交。更新时可使用
`--force` 重新生成，或用更新的源码替换 `third_party/optix`。

如果希望改为配置阶段下载，传入 `--optix-fetchcontent`：

```sh
python tools/optix init myapp --optix-fetchcontent
```

这种布局会下载到 `build/_deps`，首次配置需要 Git 和网络访问。

## 退出码

| 退出码 | 含义 |
| --- | --- |
| `0` | 项目创建成功。 |
| `1` | 项目名非法、目标不可用或写入失败。 |
| `2` | 命令行用法错误，例如不支持的构建系统或语言。 |
| `130` | 交互过程被中断。 |

## 增加构建系统

命令在 `tools/optix` 中使用渲染器注册表，CMake 是第一项。增加 Meson 或其他
构建系统时，只需增加一个返回“路径到内容”映射的渲染器，并补充测试和文档；
现有的命令行选项和退出码保持不变。
