---
title: "Plugin System API Reference"
description: "Custom type handler registry for extending the type system."
---

# Plugin System API Reference

Custom type handler registry for extending the type system.

> **Note**: `optix_register_type()` stores a handler for later use, but parsing does not invoke it in 0.1.0. See [Current limitations](../guide/usage-guide.md#_30-current-limitations).

## Functions

### `optix_register_type`

```c
int optix_register_type(const char *type_name,
                            optix_type_parse_fn parse_fn);
```

Register a custom type handler globally. Returns 0 on success, -1 on failure. Maximum 32 registered types. Registering a duplicate name replaces the existing handler.

### `optix_unregister_type`

```c
void optix_unregister_type(const char *type_name);
```

Remove a custom type handler. No-op if the type is not registered.

## Types

### `optix_type_parse_fn`

```c
typedef bool (*optix_type_parse_fn)(const char *value, void *output,
                                       char *error_buf, size_t error_buf_size);
```

Parse callback for custom types. Returns `true` on success, `false` on error with message in `error_buf`.

## Constants

### `OPTIX_TYPE_CUSTOM_BASE`

```c
#define OPTIX_TYPE_CUSTOM_BASE 1000
```

Base value for custom type identifiers. Custom types should use IDs >= 1000 to avoid conflicts with built-in types.
