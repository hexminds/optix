---
title: Overview
description: High-level overview of optix architecture and concepts
---

# Overview

This page provides a high-level overview of how optix works and its core concepts.

## Architecture

optix follows a simple architecture:

```
┌─────────────┐     ┌──────────────┐     ┌─────────────────┐
│   Program   │────▶│    Parser    │────▶│     Result      │
│  (argc/argv)│     │  (defines)   │     │  (parsed args)  │
└─────────────┘     └──────────────┘     └─────────────────┘
                           │
                    ┌──────┴──────┐
                    ▼             ▼
              ┌──────────┐ ┌──────────┐
              │ Options  │ │Positional│
              └──────────┘ └──────────┘
```

## Core Concepts

### Parser

The parser is the central object. It defines:
- Program name and description
- Available options and positional arguments
- Parsing behavior and formatting

```c
struct optix *parser = optix_new("myapp", "My application");
```

### Options

Options are named flags that modify behavior:

```c
// Boolean flag: -v, --verbose
optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Enable verbose mode", NULL);

// String option: -o, --output FILE
optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Output file", "FILE");
```

### Positional Arguments

Positional arguments are identified by their position:

```c
// Required input file
optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                        "Input file", "INPUT");

// Optional output file
optix_add_positional(parser, OPTIX_NARGS_0, OPTIX_TYPE_STRING,
                        "Output file (default: stdout)", "OUTPUT");
```

### Result

The result contains all parsed values:

```c
struct optix_result *result = optix_parse(parser, argc, argv);

// Check for errors
if (optix_result_error_code(result) != OPTIX_OK) {
    fprintf(stderr, "%s\n", optix_result_error(result));
}

// Get values
const char *input = optix_get_string(result, "INPUT");
int verbose = optix_get_bool(result, "verbose");
```

## Data Flow

1. **Define** - Create parser and add options/positionals
2. **Parse** - Pass command-line arguments to the parser
3. **Extract** - Get typed values from the result
4. **Cleanup** - Free the result and parser

## Lifecycle

```c
// 1. Create parser
struct optix *parser = optix_new("prog", "Description");

// 2. Add arguments
optix_add_option(parser, ...);
optix_add_positional(parser, ...);

// 3. Parse
struct optix_result *result = optix_parse(parser, argc, argv);

// 4. Use results
const char *val = optix_get_string(result, "name");

// 5. Cleanup
optix_result_free(result);
optix_free(parser);
```

## Key Design Decisions

| Decision | Rationale |
|----------|-----------|
| C99 only | Maximum portability |
| Heap allocation | Supports complex argument structures |
| Result object | Clean separation of parsing and values |
| Named arguments | Intuitive access by name, not index |
| Help/version formatting | Printers provided; add the options yourself |

## Comparison with Other Libraries

| Feature | optix | getopt | docopt.c |
|---------|------------|--------|----------|
| Help text formatting (opt-in) | ✅ | ❌ | ✅ |
| Type validation | ✅ | ❌ | ❌ |
| Subcommands | ✅ | ❌ | ✅ |
| Shell completion | ✅ | ❌ | ❌ |
| Zero dependencies | ✅ | ✅ | ❌ |
| C++ support | ✅ | ❌ | ❌ |

For syntax-level differences, including abbreviations, negative numbers, and `=`, see [Differences from getopt and getopt_long](./usage-guide#_31-differences-from-getopt-and-getopt-long).

## Next Steps

- [Parser](./parser) - Configure parser behavior
- [Arguments](./arguments) - Define argument types
- [API Reference](../api/overview) - Complete API documentation
