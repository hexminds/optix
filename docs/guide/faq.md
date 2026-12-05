---
title: "FAQ"
description: "Frequently asked questions about optix"
---

# FAQ

Frequently asked questions about optix.

## General

### What is optix?

optix is a production-quality C/C++ argument parsing library. It provides a clean API for defining command-line options, positional arguments, subcommands, and more.

### What C standard does it require?

optix requires C99 or later. The C++ wrapper requires C++20.

### Does it have any dependencies?

No. optix is a zero-dependency library. It uses only the C standard library.

### Is it thread-safe?

Parser instances are **not** thread-safe. Each thread should create its own parser. Parse results (`optix_result`) are safe to read concurrently once created.

## Usage

### How do I make an option required?

```c
struct optix_option *opt = optix_add_option(parser, 'o', "output",
    OPTIX_NARGS_1, OPTIX_TYPE_STRING, "Output file", "output");
optix_option_set_required(opt, true);
```

### How do I add a boolean flag?

```c
/* --verbose sets verbose to true */
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose output", "verbose");
```

### How do I handle unknown options?

Check the error code after parsing:

```c
struct optix_result *result = optix_parse(parser, argc, argv);
if (optix_result_error_code(result) == OPTIX_ERROR_AMBIGUOUS_OPTION) {
    fprintf(stderr, "Unknown option: %s\n", optix_result_error(result));
}
```

### Can I parse from a string instead of argv?

optix parses from `argc`/`argv` arrays. To parse from a string, split it into an array first.

### How do I get all values for a multi-value option?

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

### How do I add subcommands?

```c
struct optix_command *cmd = optix_add_command(parser, "init",
    "Initialize project", init_callback);
struct optix *sub_parser = optix_command_get_parser(cmd);
optix_add_option(sub_parser, 'f', "force", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Force init", NULL);
```

## Errors

### What does `OPTIX_ERROR_OUT_OF_MEMORY` mean?

A memory allocation failed. This can happen if:
- You're using a custom allocator that returned NULL
- The system is out of memory
- The parser has too many options/arguments

### How do I get detailed error information?

```c
const char *error = optix_result_error(result);
optix_error_code code = optix_result_error_code(result);
fprintf(stderr, "Error (%d): %s\n", code, error);
```

### Can I customize error messages?

Not directly. The library generates standardized error messages. You can check the error code and provide your own messages in your application.

## Build

### How do I use it with CMake?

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

### How do I build only the static library?

```bash
cmake -B build -DOPTIX_BUILD_SHARED=OFF -DOPTIX_BUILD_STATIC=ON
```

### How do I run tests with sanitizers?

```bash
cmake -B build \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined" \
  -DOPTIX_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build
```

## Contributing

### Where do I report bugs?

Use the [bug report template](https://github.com/hexminds/optix/issues/new?template=bug_report.yml) on GitHub.

### How do I run the formatter?

```bash
./scripts/format.sh
```

### How do I run static analysis?

```bash
./scripts/lint.sh
```
