---
title: "Parser API"
description: "Parser lifecycle and configuration functions."
---

# Parser API

Parser lifecycle and configuration functions.

## Functions

### `optix_new`

```c
struct optix *optix_new(const char *prog, const char *description);
```

Create a new argument parser.

**Parameters:**
- `prog` — Program name for help output. NULL defaults to "program".
- `description` — Description shown in help. NULL for none.

**Returns:** Parser pointer, or NULL on allocation failure.

**Example:**
```c
struct optix *parser = optix_new("myapp", "My application");
```

### `optix_free`

```c
void optix_free(struct optix *parser);
```

Free a parser and all associated resources. Safe to call with NULL.

### `optix_set_prog`

```c
void optix_set_prog(struct optix *parser, const char *prog);
```

Set the program name displayed in help output.

### `optix_set_description`

```c
void optix_set_description(struct optix *parser, const char *description);
```

Set the description shown in help output.

### `optix_set_epilog`

```c
void optix_set_epilog(struct optix *parser, const char *epilog);
```

Set the epilog shown after the argument list.

### `optix_set_usage`

```c
void optix_set_usage(struct optix *parser, const char *usage);
```

Override the auto-generated usage line.

### `optix_set_prefix_chars`

```c
void optix_set_prefix_chars(struct optix *parser, const char *chars);
```

Set the characters that prefix optional arguments (default: "-").

### `optix_set_fromfile_prefix_chars`

```c
void optix_set_fromfile_prefix_chars(struct optix *parser, const char *chars);
```

Set the from-file prefix characters (e.g., "@").

## Lifecycle

```
optix_new()
    ↓
[configure: add options, set properties]
    ↓
optix_parse()  ← can be called multiple times
    ↓
optix_free()
```

## Thread Safety

- Parser creation and configuration is **not** thread-safe
- A parser can be parsed from multiple threads if not being modified
- Each thread should use its own `optix_result`
