---
title: "Man Page Generation"
description: "Generate Unix manual pages in groff/troff format from a parser definition"
---

# Man Page Generation

optix can generate Unix manual pages in groff/troff format directly from a parser definition. The output follows standard man page conventions with proper sections.

## Quick Start

```c
#include <optix/optix.h>
#include <stdio.h>

int main(void) {
    struct optix *parser = optix_new("myapp", "My application");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Enable verbose output", NULL);
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");
    optix_add_positional(parser, OPTIX_NARGS_1, OPTIX_TYPE_STRING,
                            "Input file", "input");

    // Generate to stdout (pipe to man)
    optix_generate_manpage(parser, stdout);

    // Or save to a file
    optix_generate_manpage_file(parser, "myapp.1");

    optix_free(parser);
    return 0;
}
```

## Viewing Generated Man Pages

```bash
# Generate and view directly
./myapp --help | groff -man -Tutf8 | less

# Save and view
./myapp > myapp.1
man ./myapp.1
```

## Generated Sections

The man page includes these standard sections:

| Section | Content |
|---------|---------|
| **NAME** | Program name and short description |
| **SYNOPSIS** | Usage summary with all options and positionals |
| **DESCRIPTION** | Full program description |
| **OPTIONS** | Detailed list of all options with flags, types, and help text |
| **EXAMPLES** | Placeholder for usage examples |
| **SEE ALSO** | Cross-references |
| **AUTHORS** | Program author |

## API Reference

| Function | Description |
|----------|-------------|
| `optix_generate_manpage(parser, fp)` | Write man page to a FILE stream |
| `optix_generate_manpage_file(parser, filename)` | Write man page to a file |

Both functions return `0` on success, `-1` on failure.
