---
title: "Completion API"
description: "Shell completion script generation for Bash, Zsh, Fish, and PowerShell."
---

# Completion API

Shell completion script generation.

## Functions

### `optix_complete_bash`

```c
void optix_complete_bash(struct optix *parser,
                            int argc,
                            const char **argv);
```

Generate a Bash completion script to stdout.

### `optix_complete_zsh`

```c
void optix_complete_zsh(struct optix *parser,
                           int argc,
                           const char **argv);
```

Generate a Zsh completion script to stdout.

### `optix_complete_fish`

```c
void optix_complete_fish(struct optix *parser,
                            int argc,
                            const char **argv);
```

Generate a Fish completion script to stdout.

### `optix_complete_powershell`

```c
void optix_complete_powershell(struct optix *parser,
                                  int argc,
                                  const char **argv);
```

Generate a PowerShell 7+ completion script to stdout.

## Example

```c
#include <optix/optix.h>
#include <string.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("myapp", "Application");

    optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Verbose output", NULL);
    optix_add_option(parser, 'o', "output", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Output file", "output");

    /* Check for completion request */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--completions") == 0 && i + 1 < argc) {
            const char *shell = argv[i + 1];
            if (strcmp(shell, "bash") == 0)
                optix_complete_bash(parser, argc, argv);
            else if (strcmp(shell, "zsh") == 0)
                optix_complete_zsh(parser, argc, argv);
            else if (strcmp(shell, "fish") == 0)
                optix_complete_fish(parser, argc, argv);
            else if (strcmp(shell, "powershell") == 0)
                optix_complete_powershell(parser, argc, argv);
            optix_free(parser);
            return 0;
        }
    }

    /* Normal parsing... */
    struct optix_result *result = optix_parse(parser, argc, argv);
    /* ... */

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## Installation

### Bash

```bash
# Add to ~/.bashrc
eval "$(myapp --completions bash)"
```

### Zsh

```bash
# Add to ~/.zshrc
eval "$(myapp --completions zsh)"
```

### Fish

```fish
# Save to ~/.config/fish/completions/myapp.fish
myapp --completions fish > ~/.config/fish/completions/myapp.fish
```

### PowerShell

```powershell
# Add to PowerShell profile
myapp --completions powershell | Out-String | Invoke-Expression
```

## Notes

- Completion scripts introspect the parser's top-level options and subcommand names
- Short and long options are both completed
- Option descriptions are included in Zsh and Fish
- PowerShell completion requires PowerShell 7 or later
