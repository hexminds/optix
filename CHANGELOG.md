# Changelog

All notable changes to this project are recorded here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project uses [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Engineering baseline under `docs/development/`: scope, glossary, requirements, technology selection, architecture, traceability, security posture, and operations, each written against the current headers, sources, tests, and CI configuration.
- `docs/README.md` as the governed document map, replacing the numeric-prefixed index.
- English-only working-language policy, documented in `CONTRIBUTING.md` → "Language" and summarized in `AGENTS.md` §2.4, enforced by a repository-wide CJK scan in `tests/check_docs.py` with an allowlist for Unicode sample data.
- Bilingual user site: English at the root and Simplified Chinese under `/zh-Hans/`, with per-locale navigation, sidebars, theme strings, and `hreflang` alternates. Chinese locale data lives in `docs/.vitepress/locales/zh-Hans.ts`.
- `docs/zh-Hans/TRANSLATION.md`, an explicit parity tracker so a partially translated tree is never mistaken for a complete one.
- This changelog.
- `optix_was_given()` reports whether a command-line token supplied a destination, so "no value" is distinguishable from "never supplied" when defaults, environment, or config files also set a value.
- Opt-in `optix_arena` allocator adapter with create/destroy/reset/bytes-used and a borrowed `optix_allocator` view, documented in both language editions.
- A dedicated English and Chinese "getopt and getopt_long comparison" guide that lists every shared behavior and every difference with runnable examples, a migration checklist, and an error-code mapping.
- A dedicated English and Chinese "argparse and getopt comparison" guide with a three-way matrix against cofyc/argparse and `getopt_long`, facts checked against the cofyc/argparse v1.0.0 and v1.1.0 sources, and a decision guide.
- `optix init`, a Python standard-library developer tool that interactively scaffolds a layered C or C++ CMake project using optix. It accepts flags for every answer, takes defaults with `-y`, vendors the sources under `third_party/optix` by default for an offline build, can fetch a pinned release at configure time with `--optix-fetchcontent`, and can use an installed package with `--optix-package`. The command runs through `tools/optix.cmd` or `tools/optix` without a `python` prefix, and `pyproject.toml` declares the installable `optix-cli` distribution with an `optix` console script for use from any directory.
- Publishing metadata for `optix-cli`: a PyPI-facing README, SPDX MIT license metadata, project URLs, classifiers, and a `setuptools>=77` build requirement. The wheel and sdist build cleanly and pass `twine check`; nothing has been uploaded.

### Changed

- Project renamed to **optix** across the library API, headers, build targets, package metadata, examples, tests, and documentation. No compatibility aliases are kept.
- Public include directory is now `include/optix/`; the umbrella header is `<optix/optix.h>` and the C++ wrapper is `<optix/optix.hpp>`.
- CMake package files are now `optix-config.cmake`, `optix-config-version.cmake`, and `optix-targets.cmake`; the pkg-config file is `optix.pc`.
- Repository and documentation links now point to `github.com/hexminds/optix` and `hexminds.github.io/optix`.
- Internal engineering documents use semantic kebab-case names without numeric prefixes; ADRs retain `0001-…` numbering.
- Options registered with `OPTIX_NARGS_QUESTION` now take their value from the same argv element only: `-t` and `--tag` mean "no value", `-t=` and `--tag=` mean empty, and the next token is never consumed.
- A bare `--` now ends option scanning for the rest of the command line or response file, so every following token is positional, including option-shaped ones.
- One leading `=` is now a separator for every short option, so `-I=path` matches `-Ipath`; an optional-argument option that shares its word with another option letter (`-vt`, `-vta`) is rejected with `OPTIX_ERROR_OPTION_NOT_STANDALONE`.
- Subcommand parse results now transfer value ownership to the parent result when both results use the same allocator; mixed-allocator parses still copy values with the parent allocator.
- A token that is entirely a number and whose first letter names no declared short option is now a positional value, so `-5`, `-0.5`, `-.5`, and `-1e3` fill a positional slot without `--`. Unregistered non-numeric spellings (`-q`, `-5x`, `-inf`) still fail with `OPTIX_ERROR_UNKNOWN`, a declared digit option still wins, and a numeric token with no free positional slot reports `OPTIX_ERROR_UNEXPECTED_ARGUMENT`.
- A configuration-file value now outranks a lazy default and a declared default, while staying below the environment: the order is command line, environment, config file, lazy default, declared default. `optix_load_config()` no longer overwrites the declared default, so help, the man page, and `--json` keep reporting it.
- A zero-argument option now accepts only its bare form: `--verbose=1`, `--verbose=`, `-v=1`, and `-v=` fail with `OPTIX_ERROR_UNEXPECTED_ARGUMENT` and `option '--verbose' does not take an argument` (or the short-name variant). Bare `--verbose` and `-v` are unchanged, as are required and optional values such as `--output=file` and `--tag=`.
- Greedy positionals (`OPTIX_NARGS_STAR` and `OPTIX_NARGS_PLUS`) now continue collecting values when an option, `--`, or a response file appears between values. `prog a -v b` stores `[a, b]`, `prog a -- b` stores `[a, b]`, and `prog a @args.rsp` expands the file. Declare greedy positionals after every fixed positional.
- A declared subcommand is now recognized only at the first non-option token. `prog commit child` and `prog -v commit child` dispatch `commit`; `prog a commit child` treats all three tokens as positional values. Use the command first, or `--` to force positional parsing.
- The documentation site now builds with Node.js 24 LTS and npm. `docs/package-lock.json` replaces `docs/bun.lock`; CI runs `npm ci` and `npm run docs:build`; the direct dependencies stay at VitePress 1.6.4 and `vitepress-plugin-llms` 1.14.0.
- The Simplified Chinese documentation locale prefix is standardized from `zh-CN` to `zh-Hans` (ISO 639), and the reserved Traditional Chinese prefix from `zh-TW` to `zh-Hant`, across the docs tree, locale data, `hreflang` alternates, the parity gate, and CI triggers.

### Fixed

- BUG-018: a greedy positional no longer stops permanently at an interleaved option; the slot resumes with the next non-option token, and response-file tokens are no longer swallowed.
- BUG-007: a `--` terminator no longer rejects option-shaped tokens that follow it, so `-- -t` and `-- -5` store the literal token.
- BUG-006: an option registered with `OPTIX_NARGS_QUESTION` no longer reports `option requires an argument` and no longer consumes the following token.
- Restored the Python standard-library `argparse` imports in the three local gate scripts after the bulk rename.
- Corrected the documented GNU getopt results for `-t=x` and `-t==x`: they are `"=x"` and `"==x"`, not `"x"` and `"=x"`.
- Aligned the CMake package config template with the installed `optix-targets.cmake` export name.
- BUG-020: an unreadable `@file` response file now produces an `unable to open response file '<name>'` diagnostic instead of being silently dropped, so a mistyped filename is no longer reported as "the option was simply absent".
- BUG-021: a defaulted (or environment/config-supplied) member of a mutually exclusive group no longer triggers a false conflict when the user passes a different member on the command line; only `given` command-line tokens count toward the conflict.
- BUG-022: negative-number classification no longer depends on the process locale. A token such as `-1.5` is recognized as a positional value using a locale-independent ASCII grammar, so calling `setlocale()` before parsing cannot change how numeric tokens are read.

### Removed

- The stale generated `build/` tree.
- The temporary `CLAUDE.md` shim. Claude Code v2.1.277 and later loads `AGENTS.md` natively when no `CLAUDE.md`, `.claude/CLAUDE.md`, or `CLAUDE.local.md` exists, so the duplicate entry point is no longer needed; `AGENTS.md` now states that vendor-specific shims must not be added.

## [0.1.0] - 2026-12-04

### Added

- Core parser with options, positionals, groups, mutex groups, subcommands, actions, validators, typed accessors, and structured error codes.
- Optional features: custom allocators, lazy defaults, batch registration, colored output, UTF-8 width, environment/config input, shell completion, JSON export, man page generation, i18n, plugins, and freeze-based thread-safe parsing.
- C++20 RAII wrapper.
- CMake, Meson, xmake, Conan, and vcpkg build/package definitions.
- VitePress user documentation and a GitHub Actions CI matrix with ASan and UBSan jobs.
- AI collaboration governance: `AGENTS.md`, process documents, ADRs, task records, and local document gates.
