---
title: Man 手册生成 API
description: 从解析器定义生成 groff/troff 手册页
---

# Man 手册生成 API

从解析器定义生成 groff/troff 格式的手册页。

## 函数

### `optix_generate_manpage`

```c
int optix_generate_manpage(const struct optix *parser, FILE *fp);
```

生成 groff/troff 格式的手册页并写入 FILE 流。成功返回 0，失败返回 -1。

生成的章节：NAME、SYNOPSIS、DESCRIPTION、OPTIONS、EXAMPLES、SEE ALSO、AUTHORS。

### `optix_generate_manpage_file`

```c
int optix_generate_manpage_file(const struct optix *parser,
                                   const char *filename);
```

生成手册页并写入文件。成功返回 0，失败返回 -1。

生成的文件可用 `man ./filename.1` 查看。
