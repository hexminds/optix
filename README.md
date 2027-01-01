<div align="center">

# optix

<a href="https://hexminds.github.io/optix/"><img src="https://img.shields.io/badge/docs-hexminds.github.io-blue" alt="Documentation"></a>
<a href="https://github.com/hexminds/optix"><img src="https://img.shields.io/badge/C-C99%20%7C%20C11%20%7C%20C17%20%7C%20C23-blue.svg?logo=c" alt="C Standard"></a>
<a href="https://github.com/hexminds/optix"><img src="https://img.shields.io/github/stars/hexminds/optix" alt="GitHub stars"></a>
<a href="https://github.com/hexminds/optix/issues"><img src="https://img.shields.io/github/issues/hexminds/optix" alt="GitHub issues"></a>
<a href="https://github.com/hexminds/optix/pulls"><img src="https://img.shields.io/github/issues-pr/hexminds/optix" alt="GitHub pull requests"></a>
<a href="https://github.com/hexminds/optix"><img src="https://img.shields.io/github/last-commit/hexminds/optix" alt="GitHub last commit"></a>
<a href="https://github.com/hexminds/optix"><img src="https://img.shields.io/github/license/hexminds/optix" alt="License"></a>
<a href="https://github.com/hexminds/optix/actions/workflows/ci.yml"><img src="https://github.com/hexminds/optix/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
<img src="https://img.shields.io/badge/platforms-linux%20%7C%20windows%20%7C%20macos-blue" alt="Supported Platforms">
<a href="https://github.com/hexminds/optix/releases/latest"><img src="https://img.shields.io/github/v/release/hexminds/optix?label=Latest%20Release&style=flat-square" alt="Latest Release"></a>
<a href="https://hits.sh/github.com/hexminds/optix/"><img src="https://hits.sh/github.com/hexminds/optix.svg?label=Visitors&extraCount=0&color=green" alt="Repo Visitors"></a>

<p><em>A modern, production-quality C argument parsing library (C99 and later).</em></p>

<b><a href="https://hexminds.github.io/optix/">Documentation</a> |
<a href="https://hexminds.github.io/optix/api/overview">API Reference</a> |
<a href="https://hexminds.github.io/optix/guide/getting-started">Quick Start</a> |
<a href="CONTRIBUTING.md">Contributing</a></b>

</div>

`optix` is a modern, production-quality C argument parsing library. Compatible with C99, C11, C17, and C23; C++20 consumers compile against the `extern "C"` headers.

> [!TIP]
> If you build with optix, make sure to give it a star.

> [!NOTE]
> **Cross-platform:** optix supports Linux (GCC, Clang), Windows (MSVC 2015+), and macOS (Clang) with zero external dependencies. C99 or later required; macOS `arm64` (Apple Silicon) is in scope with native CI verification pending (ADR-0016).

---

<details>
<summary><strong>Features</strong> (click to expand)</summary>

| Feature | Description | Documentation |
|---------|-------------|---------------|
| **Positional Arguments** | Required and optional positional arguments with type validation. | https://hexminds.github.io/optix/guide/positional |
| **Optional Arguments** | Short (`-v`) and long (`--verbose`) options with aliases. | https://hexminds.github.io/optix/guide/options |
| **Type System** | STRING, INT, UINT, FLOAT, DOUBLE, BOOL, and ENUM conversion. | https://hexminds.github.io/optix/guide/types |
| **Actions** | STORE, STORE_TRUE, STORE_FALSE, APPEND, COUNT, HELP, VERSION. | https://hexminds.github.io/optix/guide/actions |
| **Argument Groups** | Named option groups and mutually exclusive groups. | https://hexminds.github.io/optix/guide/groups |
| **Subcommands** | Git-style nested command hierarchy with sub-parsers. | https://hexminds.github.io/optix/guide/subcommands |
| **Error Handling** | Structured error codes with did-you-mean suggestions. | https://hexminds.github.io/optix/guide/error-handling |
| **Custom Allocators** | Pluggable allocator interface for embedded systems. | https://hexminds.github.io/optix/guide/custom-allocators |
| **Response Files** | Expand arguments from `@file` tokens. | https://hexminds.github.io/optix/guide/config-files |
| **Unicode** | UTF-8 string support and width handling. | https://hexminds.github.io/optix/guide/unicode |
| **I18n** | Internationalization support for help text (`optix_i18n`). | https://hexminds.github.io/optix/guide/i18n |
| **Project Scaffolding** | `tools/optix init` generates layered C/C++ CMake projects. | https://hexminds.github.io/optix/guide/project-scaffolding |
| **Zero Dependencies** | Uses only the C standard library. | https://hexminds.github.io/optix/guide/installation |

</details>

----

<details>
<summary><strong>Prerequisites and Supported Platforms</strong> (click to expand)</summary>

<br>

## Prerequisites

| Requirement | Version | Notes |
|-------------|---------|-------|
| **C Compiler** | C99 or later (GCC 4.8+, Clang 3.0+, MSVC 2015+) | Supports C99, C11, C17, C23 |
| **CMake** | 3.23+ | Build system |
| **C++ Compiler** | C++20 (for C++ consumers of the C ABI) | Optional |

---

## Supported Platforms

| Platform | x86_64 (64-bit) | aarch64 (ARM64) |
|----------|-----------------|-----------------|
| **Linux** | Yes | Yes |
| **Windows** | Yes | Yes |
| **macOS** | Compatibility target | In scope (Apple Silicon); native CI verification pending (ADR-0016) |

</details>

---

## Installation

### Method 1: CMake (FetchContent)

```cmake
include(FetchContent)
FetchContent_Declare(optix
    GIT_REPOSITORY https://github.com/hexminds/optix.git
    GIT_TAG v0.1.0)
FetchContent_MakeAvailable(optix)
target_link_libraries(your_target PRIVATE optix::static)
```

### Method 2: CMake (Subdirectory)

```bash
git clone https://github.com/hexminds/optix.git
```

```cmake
add_subdirectory(optix)
target_link_libraries(your_target PRIVATE optix::static)
```

### Method 3: Build from Source

```bash
git clone https://github.com/hexminds/optix.git
cd optix
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake --install build
```

---

## Quick Start

### C Usage

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "A modern argument parser for C");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Enable verbose output", "verbose");
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Input file", "input");

    struct optix_result *result = optix_parse(parser, argc, argv);

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    const char *input = optix_get_string(result, "input");
    const char *output = optix_get_string(result, "output");
    int verbose = optix_get_bool(result, "verbose");

    printf("Input: %s\n", input);
    if (output) printf("Output: %s\n", output);
    if (verbose) printf("Verbose mode enabled\n");

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

### C++ Consumers

There is no separate C++ wrapper (ADR-0015). C++20 projects include `<optix/optix.h>` directly; the installed headers use `extern "C"` guards so the same C API is available from C++.

---

## Examples

The `examples/` directory contains **10 runnable C examples** covering the core API:

| Example | Description | Documentation |
|---------|-------------|---------------|
| [`basic`](examples/basic.c) | Simplest parser with one option + positional | https://hexminds.github.io/optix/examples/basic |
| [`flags`](examples/flags.c) | Store_true, store_false, count action | https://hexminds.github.io/optix/examples/flags |
| [`options`](examples/options.c) | All types (STRING, INT, UINT, FLOAT, DOUBLE, BOOL, ENUM) | https://hexminds.github.io/optix/guide/options |
| [`subcommands`](examples/subcommands.c) | Git-like CLI with commit/push/status | https://hexminds.github.io/optix/examples/subcommands |
| [`groups`](examples/groups.c) | Display groups and mutex groups | https://hexminds.github.io/optix/examples/groups |
| [`enums`](examples/enums.c) | Enum choices with defaults | https://hexminds.github.io/optix/guide/types |
| [`arrays`](examples/arrays.c) | nargs=*, APPEND, nargs=? for multi-value | https://hexminds.github.io/optix/examples/arrays |
| [`advanced`](examples/advanced.c) | Callbacks, store_const, required options | https://hexminds.github.io/optix/guide/advanced |
| [`error_handling`](examples/error_handling.c) | Error codes and detailed diagnostics | https://hexminds.github.io/optix/guide/error-handling |
| [`large_cli`](examples/large_cli.c) | Realistic build-tool CLI | https://hexminds.github.io/optix/examples/large-cli |

To run any example:
```bash
cmake -B build -DOPTIX_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/examples/basic
```
On Windows add `.exe`; multi-config generators place binaries under `build/examples/Release/`.

---

## Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `OPTIX_BUILD_SHARED` | ON | Build shared library |
| `OPTIX_BUILD_STATIC` | ON | Build static library |
| `OPTIX_BUILD_TESTS` | OFF | Build unit tests |
| `OPTIX_BUILD_EXAMPLES` | OFF | Build examples |
| `OPTIX_BUILD_BENCHMARKS` | OFF | Build benchmarks |
| `OPTIX_INSTALL` | ON | Generate install target |
| `OPTIX_WERROR` | OFF | Treat warnings as errors |

---

## Testing

Run the full test suite:
```bash
cmake -B build -DOPTIX_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

---

## Benchmarks

Run benchmarks on your own machine:

```bash
cmake -B build -DOPTIX_BUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/benchmarks/bench_optix
```

### Results (MSVC 19.44, Windows x64, Release, 10,000 iterations)

| Operation | Time | Throughput |
|-----------|------|------------|
| Parser creation (5 options + 1 positional) | 2.5 us/parser | ~400K parsers/sec |
| Parsing (5 options + 1 positional) | 1.9 us/parse | ~530K parses/sec |
| Parsing (20 options) | 13.8 us/parse | ~72K parses/sec |
| Subcommand dispatch | 0.5 us/parse | ~1.9M parses/sec |
| Manual parsing (baseline) | 0.2 us/parse | ~5.2M parses/sec |

optix adds ~1.7 us overhead per parse compared to hand-written `strcmp`/`atoi` loops for a typical 6-argument CLI, which is negligible for interactive use.

---

## Documentation

- **User guide and API reference:** https://hexminds.github.io/optix/
- **Complete usage guide:** [docs/guide/usage-guide.md](docs/guide/usage-guide.md)
- **Document map:** [docs/README.md](docs/README.md)
- **Engineering baseline:** [docs/development/README.md](docs/development/README.md)
- **Changelog:** [CHANGELOG.md](CHANGELOG.md)

---

## Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch
3. Add tests for new functionality
4. Ensure all tests pass
5. Submit a pull request

See [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

---

## License

Apache License 2.0 - Copyright (c) 2026 Hexminds Technology Co., Ltd. - see [LICENSE](LICENSE) and [NOTICE](NOTICE) for details.
