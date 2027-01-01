# optix — 现代 C/C++ 命令行参数解析库

> 本文为 [README.md](README.md) 的简体中文导览入口；四仓治理与新增文档以英文为唯一事实源，历史归档不改写。

`optix` 是一个零第三方运行时依赖的命令行参数解析库，兼容 C99、C11、C17、C23，C++20 可通过 `extern "C"` 头文件直接消费；支持 Linux、Windows 与 macOS（含 Apple Silicon `arm64`，原生 CI 验证待实施）。核心能力包括：

- **核心解析**：短/长选项、必选与可选位置参数、类型校验、分组与互斥组、子命令、帮助/用法/版本输出、结构化错误码与 UTF-8 宽度处理；
- **国际化**：`optix_i18n` 帮助文本本地化支持；
- **项目脚手架**：`tools/optix init` 基于 Python 3 标准库生成分层 C/C++ CMake 工程；
- **可嵌入性**：仅依赖 C 标准库，支持自定义分配器与 `@file` 响应文件展开。

## 快速开始

```cmake
include(FetchContent)
FetchContent_Declare(optix
    GIT_REPOSITORY https://github.com/hexminds/optix.git
    GIT_TAG v0.1.0)
FetchContent_MakeAvailable(optix)
target_link_libraries(your_target PRIVATE optix::static)
```

## 文档与治理

- 英文文档入口：[README.md](README.md)、[docs/index.md](docs/index.md)
- 简体中文用户文档：[docs/zh-Hans/index.md](docs/zh-Hans/index.md)、[docs/zh-Hans/](docs/zh-Hans/)
- 协作契约：[AGENTS.md](AGENTS.md)
- 许可：Apache-2.0，见 [LICENSE](LICENSE) 与 [NOTICE](NOTICE)
