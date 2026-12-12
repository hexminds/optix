---
title: 版本 API
description: optix 库的版本信息
---

# 版本 API

optix 库的版本信息。

## 编译期宏

```c
#define OPTIX_VERSION_MAJOR 0    /* Major version */
#define OPTIX_VERSION_MINOR 1    /* Minor version */
#define OPTIX_VERSION_PATCH 0    /* Patch version */
#define OPTIX_VERSION_STRING "0.1.0"  /* Full version string */

/* Compute version number: major * 10000 + minor * 100 + patch */
#define OPTIX_VERSION_NUM(major, minor, patch) \
    ((major) * 10000 + (minor) * 100 + (patch))
```

## 函数

### `optix_version_string`

```c
const char *optix_version_string(void);
```

以字符串形式取库版本。

**返回：** 静态字符串（例如 "0.1.0"），不得释放。

### `optix_version`

```c
void optix_version(int *major, int *minor, int *patch);
```

以各分量形式取库版本。

**参数：**
- `major` —— 接收主版本号的指针，或 NULL
- `minor` —— 接收次版本号的指针，或 NULL
- `patch` —— 接收修订号的指针，或 NULL

## 示例

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    /* Runtime version */
    printf("Version: %s\n", optix_version_string());

    int major, minor, patch;
    optix_version(&major, &minor, &patch);
    printf("Version: %d.%d.%d\n", major, minor, patch);

    /* Compile-time version */
    printf("Compile-time: %s\n", OPTIX_VERSION_STRING);

    /* Version comparison */
    int current = OPTIX_VERSION_NUM(
        OPTIX_VERSION_MAJOR,
        OPTIX_VERSION_MINOR,
        OPTIX_VERSION_PATCH);

    int required = OPTIX_VERSION_NUM(0, 1, 0);
    if (current >= required) {
        printf("Version is compatible\n");
    }

    return 0;
}
```

## 版本兼容性

optix 遵循[语义化版本](https://semver.org/)：

- **主版本号** —— 不兼容的 API 变更
- **次版本号** —— 新增功能，向后兼容
- **修订号** —— 缺陷修复，向后兼容

在编译期检查兼容性：

```c
#if OPTIX_VERSION_NUM(OPTIX_VERSION_MAJOR, OPTIX_VERSION_MINOR, 0) < 100
#error "Requires optix 0.1.0 or later"
#endif
```
