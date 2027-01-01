---
title: Technology Selection
doc_id: TECH-SELECTION
version: 0.4
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Technology Selection

Decisions about the languages, build systems, package metadata, documentation stack, and verification tools used by optix. Each decision records why it was chosen and what was rejected.

## Writing principles: four elements plus complete examples

Every technology or architecture selection must be recorded with four elements — **Background and problem**, **Alternatives compared**, **Decision and trade-offs**, and **Complete positive and negative examples** — plus a verification/backfill note. A table row or a one-line pseudo-code fragment does not replace runnable examples: discussions must keep their full positive and negative code samples so a later contributor can see not only what was chosen but exactly what was rejected and why. Pure license or governance ADRs may record `tech_selection: N/A: <reason>` in frontmatter instead of a selection section; `tools/check_docs.py` enforces the four elements and at least two complete fenced code blocks for every ADR declaring `tech_selection:` in frontmatter (historical ADRs without the field are grandfathered).

Two fixed write points keep this document in sync with ADRs:
1. When an ADR moves from `Proposed` to `Accepted`, the same batch writes its discussion context, alternatives, trade-offs, and full examples into this document.
2. When implementation closes, the batch backfills final diagnostic text, boundary differences, and the actual regression case paths.

## Python 3 standard-library governance gates

**Background and problem.** Local gates (`tools/check_docs.py`, `tools/check_copyright.py`, `tools/doc_version.py`, `tools/gen_ai_index.py`, `tools/verify.py`) must run on every contributor machine and in CI without installing anything extra. INV-05 restricts helper scripts to the Python 3 standard library.

**Alternatives compared.**

| Option | Advantage | Disadvantage | Verdict |
| --- | --- | --- | --- |
| Python 3 stdlib (`argparse`, `pathlib`, `re`, `subprocess`) | Zero install, works offline, portable across Windows/Linux/macOS | More explicit file and error handling than a CLI framework | **Accepted** |
| `click` + `requests` | Concise CLI decorators, easy HTTP fetches | Violates INV-05; network dependency makes gates non-hermetic | Rejected |
| Shell-only scripts (`sh`/`bash`) | No Python runtime needed | Fragile path quoting and UTF-8 handling on Windows | Rejected |

**Decision and trade-offs.** Use Python 3 standard library only, with explicit `argparse` interfaces and `--selftest` fixtures running in temporary directories. The extra verbosity is deliberate: every gate is auditable and reproducible with no supply chain.

**Complete positive and negative examples.**

Accepted pattern — a self-contained stdlib gate:

```python
#!/usr/bin/env python3

# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""Check that every Markdown document declares a doc_id."""

import argparse
import re
import sys
from pathlib import Path

DOC_ID_RE = re.compile(r"^doc_id:\s*([A-Z][A-Z0-9-]*)\s*$", re.MULTILINE)


def check_file(path: Path) -> list[str]:
    text = path.read_text(encoding="utf-8")
    if not DOC_ID_RE.search(text):
        return [f"{path.as_posix()}: missing doc_id"]
    return []


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate governed document ids.")
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    errors: list[str] = []
    for path in sorted(args.root.rglob("*.md")):
        errors.extend(check_file(path))
    for err in errors:
        print(f"ERROR {err}", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
```

Rejected pattern — third-party CLI and network dependencies in a governance gate:

```python
#!/usr/bin/env python3

# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""Rejected: third-party CLI and network dependency in a governance gate."""

from pathlib import Path

import click       # Rejected: violates INV-05 (stdlib only for helper scripts).
import requests    # Rejected: a network dependency makes the gate non-hermetic.


@click.command()
@click.argument("root", type=click.Path(exists=True))
def main(root: str) -> None:
    rules = requests.get("https://example.invalid/rules.json", timeout=5).json()
    for path in Path(root).rglob("*.md"):
        if "doc_id:" not in path.read_text(encoding="utf-8"):
            click.echo(f"ERROR {path}: missing doc_id")
            raise SystemExit(1)
    click.echo("ok: " + str(len(rules)) + " rules")


if __name__ == "__main__":
    main()
```

**Verification and backfill.** Gate: `python tools/check_docs.py --selftest` and `python tools/verify.py`. Regression cases: `tools/check_docs.py` `_selftest` (frontmatter, links, references, language, locale parity, technology-selection sync) and `tools/check_copyright.py --selftest` (blank-line and header-order rules). Diagnostics use the `ERROR <path>: <reason>` form on stderr and exit code 1.

## Language

**C99 or later, plus a C++20 wrapper.** The library core is C so it can be embedded in C projects and in systems without a C++ runtime. `src/CMakeLists.txt` requests `c_std_99` publicly and `cxx_std_20` privately for `optix_cpp.cpp`. Public headers use `extern "C"` guards so C++ consumers see the C ABI.

Rejected: a C++-only implementation (violates the C99 target and INV-07); a C89 implementation (no `stdint.h`/`stdbool.h` guarantees needed by `optix_types.h`).

## Runtime dependencies

**None.** Only the C standard library is used. Allocators, validators, type converters, and callbacks are supplied by the caller through function pointers defined in installed headers. This is INV-05 and INV-08.

Rejected: a third-party argument parser (defeats the project), a third-party string/vector library (introduces a runtime dependency and breaks embedded use).

## Build and packaging

| Tool | Role | Evidence |
| --- | --- | --- |
| CMake 3.20+ | Primary build, install, package config, CTest registration | `CMakeLists.txt`, `src/CMakeLists.txt`, `tests/CMakeLists.txt` |
| pkg-config | Consumer discovery through `optix.pc` | `optix.pc.in` |
| Conan | Package recipe and CMake property bridge | `conanfile.py` |
| vcpkg | Port metadata | `vcpkg.json` |
| xmake | Direct build and package recipe | `xmake.lua`, `xmake-package.lua` |
| Meson | Alternative build definition | `meson.build`, `meson_options.txt` |

CMake owns the canonical source list (`OPTIX_SOURCES`) and public header list. The other definitions mirror it; when they drift, CMake is the reference and the other files must be corrected.

Rejected: Bazel and Premake (not used by the existing consumer base, and would add a second canonical source list without benefit).

## Documentation

**VitePress 1.6.4** publishes the user site from `docs/index.md`, `docs/guide/`, `docs/api/`, and `docs/examples/`. The internal engineering baseline in `docs/development/` is excluded through `srcExclude`. `vitepress-plugin-llms` 1.14.0 generates LLM-friendly output. The site is built with **Node.js 24 LTS and npm** (`docs/package-lock.json`, `npm ci`, `npm run docs:build`); Bun is no longer used. Node is VitePress's reference runtime and is already required on developer machines.

Rejected: Doxygen as the primary site (the existing hand-written guides carry more usage context than generated API pages); keeping internal engineering pages in the published tree (mixes two audiences); Bun or pnpm/Yarn for the site (an extra JavaScript toolchain without a measured benefit; see ADR-0011).

## Verification tooling

- **CTest** drives 25 standalone test executables registered in `tests/CMakeLists.txt`.
- **cmocka 2.0.2** (Apache-2.0) is vendored under `tests/vendor/cmocka/` as a static library for all default tests. It was chosen for C99/MSVC support, fixtures, typed assertions, and honest failure exit codes; it is a test-only dependency and is not installed or linked into the library. `FetchContent` was rejected to keep CI offline-capable after the unused googletest fetch was removed.
- **Python 3 standard library** drives `tests/check_docs.py`, `tests/doc_version.py`, and `tools/check_context_budget.py`. They use `argparse`, not a third-party CLI library.
- **CI** uses GitHub Actions with a 7-job matrix including ASan and UBSan runs (`.github/workflows/ci.yml`).

Rejected: Unity (weaker typed-assert/mock story), Criterion (fork isolation is awkward on the MSVC job), GoogleTest (C++ framework for a C99 library), and pytest/third-party CLI frameworks for the gates (would violate INV-05 for helper scripts).

## Versioning

The library is at `0.1.0` in `CMakeLists.txt`, `conanfile.py`, `vcpkg.json`, `xmake-package.lua`, and `meson.build`.
