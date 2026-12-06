---
title: Add a project scaffolding tool
adr_id: ADR-0012
version: 0.3
status: Accepted
owner: maintainers
last_reviewed: 2026-12-07
source_of_truth: false
---

# ADR-0012 Add a project scaffolding tool

> **Amended 2026-12-07 (TC-028):** the maintainer asked to run the command
> without a `python` prefix. The decision now also ships `tools/optix.cmd` for
> Windows and an installable `optix` console script declared in
> `pyproject.toml`. The scaffolding behavior, flags, and templates are
> unchanged; `python tools/optix ...` remains supported.

## Context

Adopting optix still requires hand-writing a build file, a source layout, and the
first parser. The installation guide offers five integration methods, but none
of them produces a project that builds and tests on the first command. `npm
init` shows the expected onboarding shape: an interactive command that answers
a few questions and writes a ready-to-build tree.

The library itself must not gain interactive prompting or a parser generator
(`docs/development/scope.md` -> Out of scope). A separate developer tool can
provide those conveniences without changing the library contract, the installed
headers, or the runtime dependency set. INV-05 already restricts helper scripts
to the Python 3 standard library, so the tool adds no new dependency.

The maintainer asked for an `optix init` command that supports several build
systems, with CMake implemented first.

## Decision

Ship a Python 3 standard-library implementation at `tools/optix_cli.py`. The
repository exposes it through `tools/optix` (Unix shebang) and `tools/optix.cmd`
(Windows), and `pyproject.toml` declares an installable `optix` console script
that maps to the same `main()`. The `init` subcommand scaffolds a layered C or
C++ project that uses optix. The command is interactive by default, accepts
flags for every answer, and takes defaults with `-y` when no terminal is
attached. CMake is the first build system behind a
registry, so additional build systems can be added without changing the command
surface. The generated CMake project vendors optix under `third_party/optix` by
default for a self-contained, offline build; `--optix-fetchcontent` opts into
fetching a pinned release at configure time, and `--optix-package` uses an
installed package.

The tool lives outside the library: it is not installed with the headers, it
does not change the public C or C++ API, and interactive prompting remains
confined to the tool. `docs/development/scope.md` is amended to record that
boundary.

The command is runnable without a `python` prefix through two additive paths:
`tools/optix.cmd` (Windows) or `./tools/optix` (Unix) inside the clone, and an
installed `optix` console script from the `optix-cli` distribution declared in
`pyproject.toml`. The distribution name is `optix-cli` because `optix` is taken
on PyPI by an unrelated optics library, while the package only provides the
command-line interface. The installed entry point is optional; the repository
launcher needs no install. The logic lives in `tools/optix_cli.py`, so both
paths call the same `main()`.

## Consequences

- A new project starts from a compiling, testable tree with `src/`, `include/`,
  a CTest smoke test, and a working optix parser.
- The tool must remain standard-library only, stay English-only in code and
  output, and keep its user documentation bilingual like every published page.
- There are two entry paths: a zero-install repository launcher and an optional
  installed `optix` command. Both call the same module, so behavior cannot
  diverge; only the launcher and the packaging metadata need to stay in sync.
- A new build system means one new renderer in the registry plus tests and
  documentation; it does not change the `optix init` flags that already exist.
- The generated project chooses `optix::static` when available and falls back
  to `optix::optix`, so FetchContent, installed-package, and vendored layouts
  all work.
- `tests/check_optix_init.py` becomes a required gate for changes to the tool.
- The library scope document and the requirement list gain an explicit tooling
  item; no runtime dependency is added (INV-05 and INV-08 are unaffected).
- Two entry paths must stay in sync: the repository launcher and the console
  script both call `optix_cli.main()`, and `tools/optix.cmd` never depends on
  the caller's PATH for the script itself.

## Alternatives considered

- **A shell script** — rejected because Windows is a supported platform and the
  project already standardises helper automation on Python 3 (INV-05).
- **A CMake project template copied by hand** — rejected because it cannot
  prompt, validate names, refuse non-empty directories, or switch dependency
  mode without a second template.
- **A packaged console entry point (`pyproject.toml`)** — initially deferred;
  now included because the maintainer asked for direct invocation. It is
  additive: the repository launchers remain, and the console script is optional.
- **A library-level generator or parser-code generator** — rejected; it would
  change the library contract and contradict the documented non-goals.

## Verification

- `python tests/check_optix_init.py` generates C, C++, and package-mode
  projects, asserts the expected files and contents, and covers refusal,
  `--force`, unsupported build systems, and invalid names.
- A generated C project and a generated C++ project each configure, build, and
  pass `ctest` with `FETCHCONTENT_SOURCE_DIR_OPTIX` pointing at this checkout.
- A package-mode project configures and builds against a staged
  `cmake --install` prefix with `CMAKE_PREFIX_PATH`.
- `python tests/check_docs.py`, `python tests/doc_version.py --check`, and the
  VitePress build cover the documentation changes.

## Status history

- 2026-12-07: Accepted, requested by the maintainer in the same turn as the
  implementation authorization (TC-027).
- 2026-12-07: Amended by TC-028 to add `tools/optix.cmd` and an installable
  `optix` console script; scaffolding behavior is unchanged.
