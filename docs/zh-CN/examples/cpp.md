---
title: C++ 集成
description: 在 C++20 中使用 optix
---

# C++ 集成

在现代 C++（C++20）中使用 optix。

## 基础 C++ 示例

```cpp
#include <optix/optix.hpp>
#include <iostream>
#include <string>

int main(int argc, const char **argv) {
    optix::Parser parser("greet", "A greeting program");

    parser.add_option("-n", "--name", optix::Nargs::ONE,
                      "Your name", "name");
    parser.add_option("-c", "--count", optix::Nargs::ONE,
                      "Number of greetings", "count");
    parser.add_option("-u", "--uppercase", optix::Nargs::ZERO,
                      "Uppercase output", "uppercase");

    parser.add_positional(optix::Nargs::ONE,
                          "Greeting message", "message");

    auto result = parser.parse(argc, argv);

    if (!result) {
        std::cerr << "Error: " << result.error() << std::endl;
        return 1;
    }

    std::string name = result.get<std::string>("name").value_or("World");
    int count = result.get<int>("count").value_or(1);
    bool uppercase = result.get<bool>("uppercase").value_or(false);
    std::string message = result.get<std::string>("message").value_or("Hello");

    for (int i = 0; i < count; i++) {
        std::string output = message + ", " + name + "!";
        if (uppercase) {
            std::transform(output.begin(), output.end(), output.begin(),
                          ::toupper);
        }
        std::cout << output << std::endl;
    }

    return 0;
}
```

## RAII 包装

C++ 包装层会自动完成清理：

```cpp
#include <optix/optix.hpp>

void process() {
    optix::Parser parser("app", "Application");

    parser.add_option("-v", "--verbose", optix::Nargs::ZERO,
                      "Verbose mode", "verbose");

    auto result = parser.parse(argc, argv);

    // No need to manually free - RAII handles cleanup
    // Parser and result are automatically freed when they go out of scope
}
```

## 可选取值

```cpp
auto result = parser.parse(argc, argv);

// Get optional string
auto name = result.get<std::string>("name");
if (name) {
    std::cout << "Name: " << *name << std::endl;
}

// Get with default
std::string output = result.get<std::string>("output").value_or("stdout");

// Get optional int
auto count = result.get<int>("count");
if (count) {
    std::cout << "Count: " << *count << std::endl;
}
```

## 错误处理

```cpp
auto result = parser.parse(argc, argv);

if (!result) {
    // Check specific error type
    switch (result.error_code()) {
    case OPTIX_ERROR_MISSING_ARGUMENT:
        std::cerr << "Missing required argument" << std::endl;
        break;
    case OPTIX_ERROR_INVALID_VALUE:
        std::cerr << "Invalid value: " << result.error() << std::endl;
        break;
    default:
        std::cerr << "Error: " << result.error() << std::endl;
    }
    return 1;
}
```

## Lambda 回调

```cpp
parser.add_option("-v", "--verbose", optix::Nargs::ZERO,
                  "Verbose mode", "verbose")
    .callback([](optix::Parser &p, void *data) {
        std::cout << "Verbose mode enabled" << std::endl;
    });
```

## 要点

- C++ 包装层具备 RAII 语义
- 可选取值用 `std::optional`
- `value_or()` 为缺失的取值提供默认值
- 错误处理依赖结果对象上的 `operator bool()`
- 包装层要求 C++20
