---
title: "API Overview"
description: "Complete reference for the public optix API."
---

# API Overview

Complete reference for the optix public API.

## Headers

```c
#include <optix/optix.h>  /* Convenience header */
```

Or include individual headers for what you need.

## Quick Reference

### Creating a Parser

```c
struct optix *parser = optix_new("prog", "Description");
```

### Adding Options

```c
/* Short option only */
optix_add_option(parser, 'v', NULL, OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Verbose", "verbose");

/* Long option only */
optix_add_option(parser, 0, "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "output");

/* Both short and long */
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "output");
```

### Adding Positional Arguments

```c
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "input");
```

### Parsing

```c
struct optix_result *result = optix_parse(parser, argc, argv);
```

### Accessing Values

```c
const char *str = optix_get_string(result, "name");
int num = optix_get_int(result, "count");
bool flag = optix_get_bool(result, "verbose");
```

### Cleanup

```c
optix_result_free(result);
optix_free(parser);
```

## API Modules

| Module | Header | Description |
|--------|--------|-------------|
| [Parser](parser.md) | `optix_argument.h` | Parser lifecycle and configuration |
| [Options](options.md) | `optix_argument.h` | Option creation and configuration |
| [Namespace](namespace.md) | `optix_namespace.h` | Parsing and value access |
| [Groups](groups.md) | `optix_group.h` | Argument grouping |
| [Mutex](mutex.md) | `optix_mutex.h` | Mutually exclusive option groups |
| [Commands](commands.md) | `optix_command.h` | Subcommands |
| [Validators](validators.md) | `optix_validator.h` | Custom validation |
| [Validators Extra](validator-extra.md) | `optix_validator_extra.h` | Built-in range/pattern validators |
| [Actions](actions.md) | `optix_types.h` | Option actions |
| [Formatting](format.md) | `optix_format.h` | Help output |
| [Memory](memory.md) | `optix_memory.h` | Custom allocators |
| [Errors](errors.md) | `optix_error.h` | Error handling |
| [Config](config.md) | `optix_config.h` | Config files and env vars |
| [Completion](completion.md) | `optix_complete.h` | Shell completion |
| [Version](version.md) | `optix_version.h` | Version information |
| [Color](color.md) | `optix_color.h` | Colored terminal output |
| [Thread](thread.md) | `optix_thread.h` | Thread-safe parsing |
| [Batch](batch.md) | `optix_batch.h` | Batch option registration |
| [Unicode](unicode.md) | `optix_unicode.h` | UTF-8 string support |
| [Lazy Defaults](lazy.md) | `optix_lazy.h` | On-demand default values |
| [I18n](i18n.md) | `optix_i18n.h` | Internationalization |
| [Manpage](manpage.md) | `optix_manpage.h` | Man page generation |
| [JSON](json.md) | `optix_json.h` | JSON export |
| [Plugin](plugin.md) | `optix_plugin.h` | Custom type plugins |
