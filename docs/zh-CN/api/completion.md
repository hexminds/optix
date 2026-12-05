---
title: 补全 API
description: 为 Bash、Zsh、Fish 与 PowerShell 生成补全脚本
---

# 补全 API

生成 Shell 补全脚本。

## 函数

### `optix_complete_bash`

```c
void optix_complete_bash(struct optix *parser,
                            int argc,
                            const char **argv);
```

把 Bash 补全脚本输出到 stdout。

### `optix_complete_zsh`

```c
void optix_complete_zsh(struct optix *parser,
                           int argc,
                           const char **argv);
```

把 Zsh 补全脚本输出到 stdout。

### `optix_complete_fish`

```c
void optix_complete_fish(struct optix *parser,
                            int argc,
                            const char **argv);
```

把 Fish 补全脚本输出到 stdout。

### `optix_complete_powershell`

```c
void optix_complete_powershell(struct optix *parser,
                                  int argc,
                                  const char **argv);
```

把 PowerShell 7+ 补全脚本输出到 stdout。

## 示例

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

## 安装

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

## 注意事项

- 补全脚本会读取解析器的顶层选项与子命令名称
- 短选项与长选项都会被补全
- Zsh 与 Fish 中会带上选项描述
- PowerShell 补全需要 PowerShell 7 或更高版本
