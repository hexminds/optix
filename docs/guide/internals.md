---
title: "Internals"
description: "Internal architecture and implementation details"
---

# Internals

Technical details about how optix works internally.

## Architecture

optix is organized into modular components:

```
src/
├── optix_parser.c      # Core parser lifecycle
├── optix_argument.c    # Option and positional creation
├── optix_namespace.c   # Parse result and value access
├── optix_action.c      # Action implementations
├── optix_validator.c   # Validation framework
├── optix_group.c       # Argument groups
├── optix_mutex.c       # Mutually exclusive groups
├── optix_command.c     # Subcommand support
├── optix_format.c      # Help output formatting
├── optix_error.c       # Error handling
├── optix_memory.c      # Custom allocator support
├── optix_config.c      # Config file loading
├── optix_complete.c    # Shell completion generation
├── optix_unicode.c     # UTF-8 support
├── optix_version.c     # Version information
├── optix_internal.c    # Internal utilities
└── optix_internal.h    # Internal data structures
```

## Data Structures

### Parser (`struct optix`)

The parser is the central object. It holds:

- Program name and description
- List of options and positional arguments
- List of groups
- List of subcommands
- Configuration (prefix chars, env prefix, etc.)

### Option (`struct optix_option`)

Each option stores:

- Short and long names
- Nargs, type, action
- Default and const values
- Choices (for enum type)
- Callback function and data
- Validator function
- Help text and metavar
- Required flag

### Result (`struct optix_result`)

The parse result is an immutable snapshot of parsed values:

- Map of destination names to values
- Error code and message
- Subcommand information

## Parsing Algorithm

1. **Initialization**: Set all options to their default values
2. **Iteration**: Walk through argv one token at a time
3. **Option matching**: Match tokens against short/long option names
4. **Value consumption**: Based on nargs, consume the appropriate number of following tokens
5. **Type conversion**: Convert string values to the option's type
6. **Validation**: Run built-in validation (type, choices) and custom validators
7. **Storage**: Store the converted value in the result namespace
8. **Constraint checking**: Verify mutually exclusive groups and required options
9. **Result creation**: Build the immutable result object

## Memory Management

optix uses a two-phase memory model:

1. **Parser lifetime**: All parser configuration (options, groups, etc.) lives for the parser's lifetime
2. **Result lifetime**: Parse results are independent objects with their own memory

Strings are always copied, so the parser and result don't hold pointers into argv.

## Thread Safety

- Parser creation/modification is **not** thread-safe
- Parse results are **safe to read** concurrently
- The default allocator is **global state** — set before creating parsers

## Error Handling

Errors are stored in the parse result rather than using longjmp or global errno. This allows:

- Clean error propagation
- Multiple error details
- Thread-safe error handling

## Future Considerations

- Compile-time option registration (C11 `_Generic`)
- Arena-based allocation for zero heap usage
- Streaming parse mode for very large argument lists
