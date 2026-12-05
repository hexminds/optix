---
title: "JSON Export API Reference"
description: "JSON schema and value export without external dependencies."
---

# JSON Export API Reference

JSON schema and value export without external dependencies.

## Functions

### `optix_export_json_schema`

```c
int optix_export_json_schema(const struct optix *parser, FILE *fp);
```

Export the parser schema as JSON to a FILE stream. Returns 0 on success, -1 on failure.

### `optix_export_json_schema_file`

```c
int optix_export_json_schema_file(const struct optix *parser,
                                     const char *filename);
```

Export the parser schema as JSON to a file. Returns 0 on success, -1 on failure.

### `optix_export_json_values`

```c
int optix_export_json_values(const struct optix_result *result,
                                FILE *fp);
```

Export parsed values as JSON to a FILE stream. Returns 0 on success, -1 on failure.

### `optix_export_json_values_file`

```c
int optix_export_json_values_file(const struct optix_result *result,
                                     const char *filename);
```

Export parsed values as JSON to a file. Returns 0 on success, -1 on failure.
