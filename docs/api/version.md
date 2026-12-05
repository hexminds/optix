---
title: "Version API"
description: "Version information for the optix library."
---

# Version API

Version information for the optix library.

## Compile-Time Macros

```c
#define OPTIX_VERSION_MAJOR 0    /* Major version */
#define OPTIX_VERSION_MINOR 1    /* Minor version */
#define OPTIX_VERSION_PATCH 0    /* Patch version */
#define OPTIX_VERSION_STRING "0.1.0"  /* Full version string */

/* Compute version number: major * 10000 + minor * 100 + patch */
#define OPTIX_VERSION_NUM(major, minor, patch) \
    ((major) * 10000 + (minor) * 100 + (patch))
```

## Functions

### `optix_version_string`

```c
const char *optix_version_string(void);
```

Get the library version as a string.

**Returns:** Static string (e.g., "0.1.0"). Must not be freed.

### `optix_version`

```c
void optix_version(int *major, int *minor, int *patch);
```

Get the library version as individual components.

**Parameters:**
- `major` — Pointer to receive major version, or NULL
- `minor` — Pointer to receive minor version, or NULL
- `patch` — Pointer to receive patch version, or NULL

## Example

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

## Version Compatibility

optix follows [Semantic Versioning](https://semver.org/):

- **Major** — Incompatible API changes
- **Minor** — New functionality, backwards-compatible
- **Patch** — Bug fixes, backwards-compatible

Check compatibility at compile time:

```c
#if OPTIX_VERSION_NUM(OPTIX_VERSION_MAJOR, OPTIX_VERSION_MINOR, 0) < 100
#error "Requires optix 0.1.0 or later"
#endif
```
