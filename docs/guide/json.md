---
title: "JSON Export"
description: "Export parser schemas and parsed values as JSON."
---

# JSON Export

optix can export parser schemas and parsed values as JSON without any external JSON library dependency.

## Exporting Parser Schema

The schema describes the parser's configuration including all options, their types, defaults, and constraints.

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("myapp", "My application");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_option(parser, 'n', "count", OPTIX_NARGS_1,
                        OPTIX_TYPE_INT, "Count", "count");

    // Export schema to stdout
    optix_export_json_schema(parser, stdout);

    // Or export to a file
    optix_export_json_schema_file(parser, "schema.json");

    optix_free(parser);
    return 0;
}
```

### Schema Output Format

```json
{
  "name": "myapp",
  "description": "My application",
  "options": [
    {
      "name": "verbose",
      "short": "v",
      "type": "none",
      "nargs": 0,
      "help": "Verbose output",
      "required": false,
      "dest": "verbose"
    },
    {
      "name": "output",
      "short": "o",
      "type": "string",
      "nargs": 1,
      "help": "Output file",
      "required": false,
      "default": null,
      "dest": "output"
    }
  ]
}
```

## Exporting Parsed Values

After parsing, you can export the results as JSON:

```c
struct optix_result *result = optix_parse(parser, argc, argv);

// Export values to stdout
optix_export_json_values(result, stdout);

// Or export to a file
optix_export_json_values_file(result, "result.json");

optix_result_free(result);
```

### Values Output Format

```json
{
  "verbose": true,
  "output": "file.txt",
  "count": 42
}
```

## API Reference

| Function | Description |
|----------|-------------|
| `optix_export_json_schema(parser, fp)` | Write schema JSON to a FILE stream |
| `optix_export_json_schema_file(parser, filename)` | Write schema JSON to a file |
| `optix_export_json_values(result, fp)` | Write parsed values JSON to a FILE stream |
| `optix_export_json_values_file(result, filename)` | Write parsed values JSON to a file |

All functions return `0` on success, `-1` on failure.
