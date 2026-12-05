---
title: "Thread Safety API Reference"
description: "Thread-safe parsing through freeze/unfreeze mechanism."
---

# Thread Safety API Reference

Thread-safe parsing through freeze/unfreeze mechanism.

## Functions

### `optix_freeze`

```c
void optix_freeze(struct optix *parser);
```

Mark a parser as frozen (read-only). Once frozen, the parser configuration must not be modified. This enables safe concurrent use across multiple threads.

### `optix_is_frozen`

```c
bool optix_is_frozen(const struct optix *parser);
```

Check if a parser is frozen. Safe to call concurrently.

### `optix_parse_threadsafe`

```c
struct optix_result *optix_parse_threadsafe(struct optix *parser,
                                                   int argc,
                                                   const char **argv);
```

Thread-safe parse using a frozen parser. Behaves identically to `optix_parse()` but requires the parser to be frozen. Multiple threads may call this concurrently, each receiving independent results.

**Returns:** A newly allocated parse result, or NULL on allocation failure. Caller must free with `optix_result_free()`.
