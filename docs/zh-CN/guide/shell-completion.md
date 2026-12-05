---
title: Shell 补全
description: 为 Bash、Zsh、Fish 与 PowerShell 生成补全脚本。
---

# Shell 补全

optix 可以为 Bash、Zsh、Fish 与 PowerShell 生成补全脚本，让你的命令行工具支持 Tab 补全。

## 概览

补全脚本会读取解析器中定义的选项与子命令，据此给出准确的、带上下文的补全建议。用户把脚本引入自己的 shell 配置后即可生效。

## 生成补全脚本

### Bash

```c
/* Add a --completions option */
optix_add_option(parser, 0, "completions", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Generate shell completions",
                    "completions");

/* In your argument handling: */
const char *shell = optix_get_string(result, "completions");
if (shell && strcmp(shell, "bash") == 0) {
    optix_complete_bash(parser, argc, argv);
    return 0;
}
```

### Zsh

```c
if (shell && strcmp(shell, "zsh") == 0) {
    optix_complete_zsh(parser, argc, argv);
    return 0;
}
```

### Fish

```c
if (shell && strcmp(shell, "fish") == 0) {
    optix_complete_fish(parser, argc, argv);
    return 0;
}
```

### PowerShell

```c
if (shell && strcmp(shell, "powershell") == 0) {
    optix_complete_powershell(parser, argc, argv);
    return 0;
}
```

## 安装

### Bash

加入 `~/.bashrc` 或 `~/.bash_profile`：

```bash
# For myapp
eval "$(myapp --completions bash)"
```

或者写入文件后再 source：

```bash
myapp --completions bash > ~/.bash_completion.d/myapp
source ~/.bash_completion.d/myapp
```

### Zsh

加入 `~/.zshrc`：

```bash
# For myapp
eval "$(myapp --completions zsh)"
```

或者安装到补全目录：

```bash
myapp --completions zsh > ~/.zsh/completions/_myapp
```

### Fish

```fish
# Save to Fish completions directory
myapp --completions fish > ~/.config/fish/completions/myapp.fish
```

### PowerShell

```powershell
# Add to PowerShell profile
myapp --completions powershell | Out-String | Invoke-Expression
```

## 补全范围

补全脚本会自动包含：

- **短选项**（`-v`、`-o`）
- **长选项**（`--verbose`、`--output`）
- **子命令**（`init`、`build`、`deploy`）
- **选项描述**（Zsh 与 PowerShell 中）
- **按类型补全**（例如文件类参数补全为文件路径）

## 完整示例

```c
#include <optix/optix.h>
#include <stdio.h>
#include <string.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("git-like", "A git-like CLI");

    /* Add --completions option first */
    optix_add_option(parser, 0, "completions", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Generate completions",
                        "completions");

    /* Add subcommands */
    struct optix_command *init_cmd =
        optix_add_command(parser, "init", "Initialize repository", NULL);
    struct optix *init_parser = optix_command_get_parser(init_cmd);
    optix_add_option(init_parser, 'f', "force", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Force init", NULL);

    struct optix_command *commit_cmd =
        optix_add_command(parser, "commit", "Commit changes", NULL);
    struct optix *commit_parser = optix_command_get_parser(commit_cmd);
    optix_add_option(commit_parser, 'm', "message", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Commit message", "message");

    /* Check for completion request before full parsing */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--completions") == 0 && i + 1 < argc) {
            const char *shell = argv[i + 1];
            if (strcmp(shell, "bash") == 0) {
                optix_complete_bash(parser, argc, argv);
            } else if (strcmp(shell, "zsh") == 0) {
                optix_complete_zsh(parser, argc, argv);
            } else if (strcmp(shell, "fish") == 0) {
                optix_complete_fish(parser, argc, argv);
            } else if (strcmp(shell, "powershell") == 0) {
                optix_complete_powershell(parser, argc, argv);
            }
            optix_free(parser);
            return 0;
        }
    }

    /* Normal argument parsing */
    struct optix_result *result = optix_parse(parser, argc, argv);
    /* ... handle result ... */

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```
