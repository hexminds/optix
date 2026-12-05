---
title: Glossary
doc_id: GLOSSARY
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: true
---

# Glossary

Canonical meanings for the words used in optix's code, headers, tests, and documentation. Do not use a term below for a different concept.

| Term | Definition | Source |
| --- | --- | --- |
| parser | An `struct optix` instance holding options, positionals, groups, subcommands, and parser-level configuration. Created by `optix_new`, released by `optix_free`. | `include/optix/optix_argument.h` |
| option | A named command-line switch with short and/or long form, a type, an action, and nargs. | `include/optix/optix_argument.h` |
| positional | A value identified by its position in `argv` rather than by a switch. | `include/optix/optix_argument.h` |
| dest | The key under which a parsed value is stored in a result, normally derived from the long option name. | `include/optix/optix_namespace.h` |
| nargs | The number of `argv` tokens a value consumes: `0`, `1`, `2`, `3`, `QUESTION`, `STAR`, or `PLUS`. | `include/optix/optix_types.h` |
| action | The operation performed when a token matches: `STORE`, `STORE_CONST`, `STORE_TRUE`, `STORE_FALSE`, `APPEND`, `COUNT`, `HELP`, `VERSION`, `EXTEND`. | `include/optix/optix_types.h` |
| type | The conversion applied to a raw token: `NONE`, `STRING`, `INT`, `UINT`, `FLOAT`, `DOUBLE`, `BOOL`, `ENUM`. | `include/optix/optix_types.h` |
| group | A named collection of options used only to organize help output. | `include/optix/optix_group.h` |
| mutex group | A set of options of which at most one may be supplied. Distinct from a help group. | `include/optix/optix_mutex.h` |
| subcommand | A nested parser dispatched by a reserved leading token, following the git-style CLI model. | `include/optix/optix_command.h` |
| result | An `struct optix_result` snapshot produced by parsing: values, error code, error message, and selected subcommand. Released by `optix_result_free`. | `include/optix/optix_namespace.h` |
| namespace | The value-access layer over a result (`optix_get_*`, `optix_get_*_at`). | `include/optix/optix_namespace.h` |
| diagnostic | A user-visible message produced by help, error, or completion output. A diagnostic is not merely an "error string". | `include/optix/optix_error.h` |
| error code | A stable `optix_error_code` value categorizing a failure; `OPTIX_OK` denotes success. | `include/optix/optix_types.h` |
| validator | A callback that accepts or rejects a converted value; distinct from built-in type conversion. | `include/optix/optix_validator.h` |
| allocator | A caller-supplied pair of allocate/free callbacks installed with `optix_set_default_allocator`. | `include/optix/optix_memory.h` |
| freeze | Making a parser immutable so that `optix_parse_threadsafe` can be used concurrently. | `include/optix/optix_thread.h` |
| public contract | A behavior observable through installed headers, diagnostics, or documented output. Never call this merely a "convention". | `AGENTS.md` §7 |
| generated artifact | A file produced by a tool (for example `docs/.vitepress/dist/` or a CMake build tree). Never hand-edit one. | `AGENTS.md` §3 |
