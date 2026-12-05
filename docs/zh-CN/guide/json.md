---
title: JSON 导出
description: 把解析器 schema 与解析结果导出为 JSON。
---

# JSON 导出

optix 可以把解析器 schema 与解析出的值导出为 JSON，且不依赖任何外部 JSON 库。

## 导出解析器 schema

schema 描述解析器的配置，包括全部选项及其类型、默认值与约束。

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

### schema 输出格式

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

## 导出解析结果

解析完成后，可以把结果导出为 JSON：

```c
struct optix_result *result = optix_parse(parser, argc, argv);

// Export values to stdout
optix_export_json_values(result, stdout);

// Or export to a file
optix_export_json_values_file(result, "result.json");

optix_result_free(result);
```

### 值输出格式

```json
{
  "verbose": true,
  "output": "file.txt",
  "count": 42
}
```

## API 参考

| 函数 | 说明 |
|----------|-------------|
| `optix_export_json_schema(parser, fp)` | 把 schema JSON 写入 FILE 流 |
| `optix_export_json_schema_file(parser, filename)` | 把 schema JSON 写入文件 |
| `optix_export_json_values(result, fp)` | 把解析结果 JSON 写入 FILE 流 |
| `optix_export_json_values_file(result, filename)` | 把解析结果 JSON 写入文件 |

所有函数成功返回 `0`，失败返回 `-1`。
