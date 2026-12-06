---
title: 子命令
description: 构建嵌套命令结构
---

# 子命令

子命令用于构建类似 `git commit` 或 `npm install` 的嵌套命令结构。

## 基本子命令

```c
struct optix_command *commit_cmd = optix_add_command(
    parser, "commit", "Record changes to the repository"
);

struct optix_command *push_cmd = optix_add_command(
    parser, "push", "Update remote references"
);
```

## 命令位置

子命令只在其父解析器的**第一个非选项 token** 处被识别。全局选项及其值可以出现在它之前：

```bash
prog commit -m "message"   # commit 是子命令
prog -v commit -m "msg"    # -v 是全局选项，commit 是子命令
prog -o out commit         # -o 消费 out，commit 仍是子命令
prog a commit              # commit 是位置参数值，不是子命令
prog a -- commit           # -- 强制按位置参数解析
```

一旦消费过位置参数值，后续的命令名都按普通值处理。帮助输出和示例中应把命令放在最前面。

### 业界常用命令如何放置子命令

“第一个非选项 token”规则来自对常用工具的实际测量。它们都把第一个非选项 token 当作命令，并且多数工具在命令不匹配时直接报错，而不是继续向后寻找。

| 工具 | 放置规则 | 实测证据 |
| --- | --- | --- |
| git 2.56.1 | 第一个非选项 | `git -C . status` 正常；`git foo status` 报 `'foo' is not a git command` |
| npm 12.2.3 | 第一个非选项 | `npm notacommand install` 报 `Unknown command` |
| cargo 1.99.1 | 第一个非选项 | `cargo -q build` 正常；`cargo foo build` 报 `no such command` |
| go 1.23.4 | 第一个非选项 | `go -C . version` 正常；`go foo build` 报 `unknown command` |
| Docker | 第一个非选项（文档） | 用法为 `docker [OPTIONS] COMMAND` |
| kubectl | 第一个非选项（文档） | 用法为 `kubectl [command] [TYPE] [NAME] [flags]` |
| Python argparse | 注册位置 | 先注册位置参数时，`prog a commit x` 可用，而 `prog commit x` 会被错误解析 |

这些 CLI 把第一个操作数当作命令，不匹配就停止查找。argparse 是例外，但它仍然是“按位置绑定”，而不是“`--` 之前任意位置都识别命令”。

### optix 为什么采用第一个非选项 token

- 与文档中的 `prog [OPTIONS] COMMAND [ARGS...]` 形式以及上述工具一致。
- 全局选项可以自然地出现在命令之前；需要值的选项会先消费自己的值，再检查命令。
- token 的位置仍然有意义：一旦消费过值，后面的词就是数据而不是命令。只有 `commit` 作为第一个非选项 token 时才有歧义，此时用 `--`。
- optix 从不重排 `argv`，子解析器收到的 `argv[0]` 就是命令名，其余 token 保持原顺序。

### 与其他 token 的交互

- `--` 会禁用命令识别：`prog a -- commit` 把 `commit` 当作值。
- 响应文件在 `--` 之前的任意位置都会展开，包括位置参数值之后。响应文件内部的 token 不会分发子命令。
- 命令会结束父解析器的解析：其余 token（包括看起来像选项的词）都交给子解析器。父选项必须放在命令之前。
- 第一个非选项 token 不匹配任何命令时，没有专门的“未知命令”诊断；它会落入位置参数槽位，没有槽位可用时报 `OPTIX_ERROR_UNEXPECTED_ARGUMENT`。

## 为子命令添加选项

```c
struct optix_command *commit_cmd = optix_add_command(
    parser, "commit", "Record changes to the repository"
);

optix_add_option(optix_command_get_parser(commit_cmd), 'm', "message", OPTIX_NARGS_1,
                    OPTIX_TYPE_STRING, "Commit message", "MSG");
optix_add_option(optix_command_get_parser(commit_cmd), 'a', "all", OPTIX_NARGS_0,
                    OPTIX_TYPE_NONE, "Stage all changes", NULL);
```

## 嵌套子命令

```c
struct optix_command *remote_cmd = optix_add_command(
    parser, "remote", "Manage remote repositories"
);

struct optix_command *remote_add = optix_add_command(
    remote_cmd, "add", "Add a new remote"
);

struct optix_command *remote_remove = optix_add_command(
    remote_cmd, "remove", "Remove a remote"
);
```

## 示例：类 Git 的命令行

```c
#include <optix/optix.h>
#include <stdio.h>

int main(int argc, const char **argv) {
    struct optix *parser = optix_new("git", "Version control system");

    /* commit command */
    struct optix_command *commit = optix_add_command(
        parser, "commit", "Record changes to the repository"
    );
    optix_add_option(optix_command_get_parser(commit), 'm', "message", OPTIX_NARGS_1,
                        OPTIX_TYPE_STRING, "Commit message", "MSG");
    optix_add_option(optix_command_get_parser(commit), 'a', "all", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Stage all changes", NULL);

    /* push command */
    struct optix_command *push = optix_add_command(
        parser, "push", "Update remote references"
    );
    optix_add_option(optix_command_get_parser(push), 'u', "set-upstream", OPTIX_NARGS_0,
                        OPTIX_TYPE_NONE, "Set upstream for branch", NULL);

    /* pull command */
    struct optix_command *pull = optix_add_command(
        parser, "pull", "Fetch and integrate changes"
    );

    /* status command */
    struct optix_command *status = optix_add_command(
        parser, "status", "Show working tree status"
    );

    struct optix_result *result = optix_parse(
        parser, argc, argv
    );

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "Error: %s\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return 1;
    }

    if (result == NULL || optix_result_error_code(result) != OPTIX_ERROR_UNKNOWN) {
        optix_result_free(result);
        optix_free(parser);
        return 0;
    }

    const char *cmd = optix_get_string(result, "__command__");

    if (strcmp(cmd, "commit") == 0) {
        const char *msg = optix_get_string(result, "message");
        int all = optix_get_bool(result, "all");
        printf("Committing%s: %s\n", all ? " all" : "", msg);
    } else if (strcmp(cmd, "push") == 0) {
        printf("Pushing to remote\n");
    } else if (strcmp(cmd, "pull") == 0) {
        printf("Pulling from remote\n");
    } else if (strcmp(cmd, "status") == 0) {
        printf("Showing status\n");
    }

    optix_result_free(result);
    optix_free(parser);
    return 0;
}
```

## 帮助输出

```
Usage: git [OPTIONS] COMMAND [ARGS...]

Version control system

Commands:
  commit    Record changes to the repository
  push      Update remote references
  pull      Fetch and integrate changes
  status    Show working tree status

Options:
  -h, --help      Show this help message
  -V, --version   Show version
```

## 下一步

- [帮助排版](./help-formatting) —— 自定义帮助输出
- [错误处理](./error-handling) —— 处理错误
- [API：命令](../api/commands) —— 完整 API 参考
