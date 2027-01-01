---
title: Include macOS arm64 (Apple Silicon) in the supported target scope
adr_id: ADR-0016
version: 0.3
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: false
tech_selection: N/A: platform scope only, no new technology choice
---

# ADR-0016 Include macOS arm64 (Apple Silicon) in the supported target scope

## Context

Apple Silicon (`arm64` / `aarch64`) is the mainstream macOS architecture and the default architecture of GitHub Actions' `macos-latest` runner. Older Intel `x86_64` macOS runners such as `macos-15-intel` emit Homebrew deprecation warnings and suffer missing bottles; in the Hexminds ecosystem `matum` run `53111714483` spent 31 minutes 44 seconds on a single `brew install`.

`optix` already declares macOS in `docs/development/scope.md` (INV-07) and `docs/development/requirements.md` (NFR-002: "including x86_64 and aarch64"), and `.github/workflows/ci.yml` runs a single macOS Clang job on `macos-latest`. However, no dedicated ADR stated the architecture status, and the NFR-002 acceptance evidence ("7-job CI matrix") did not distinguish between an architecture being in scope and a native build having been verified on it. The cross-repo handoff from `matum` (`MATUM-20270101-adr-macos-arm64-support`) asks every repository to align its platform scope with `matum`'s macOS arm64 scope decision (v0.3, 2027-01-01): `macOS arm64` is a first-class target, with delivered and pending work clearly separated.

## Decision

Adopt a two-architecture macOS scope for `optix`:

- **macOS `arm64` (Apple Silicon)**: primary mainstream hosted target, **approved, in scope, and natively verified**: the `macOS Clang (arm64 native)` job asserts `uname -m == arm64` before building and was observed green on `origin/master` (CI run `53154512307`, job `164600982376`, commit `3240082`, 2027-01-01).
- **macOS `x86_64` (Intel)**: retained compatibility target; the single existing `macos-latest` Clang job provides the current CI coverage, and transition coverage on Apple Silicon runners may execute `x86_64` binaries under Rosetta 2.
- Keep `.github/workflows/ci.yml` on `macos-latest` with no Intel-specific runner label, no `x86_64` binary hardcoding, and no architecture-specific flags; the macOS job asserts `uname -m == arm64` before building.

## Consequences

- `docs/development/scope.md`, `docs/development/requirements.md` (NFR-002), `docs/development/operations.md`, and `README.md` must state the delivered/pending distinction consistently with this ADR (INV-01).
- NFR-002 acceptance evidence must name the actual CI jobs rather than imply that both macOS architectures are verified natively.
- Native `arm64` verification is closed: the explicit `arm64` check (TC-044) ran and the `macOS Clang (arm64 native)` job was observed green on `origin/master` (CI run `53154512307`, commit `3240082`), so the status is "verified".
- No public API, ABI, diagnostic text, or runtime dependency changes.

## Alternatives considered

- **Keep NFR-002's unqualified "x86_64 and aarch64" claim** — rejected: it asserts native verification the CI matrix does not perform, violating INV-01 and the cross-repo rule against writing unimplemented capability as existing support.
- **Restrict the macOS scope to `x86_64`** — rejected: Apple Silicon is the mainstream macOS architecture and the default hosted runner; excluding it would put `optix` out of step with `matum`'s macOS arm64 scope decision (v0.3) and with its own NFR-002.
- **Add `macos-15-intel` to the CI matrix immediately** — rejected: Homebrew warnings and missing bottles make this runner unreliable (31m 44s observed in `matum`), and it does not provide native `arm64` evidence.

## Verification

- `python tools/verify.py` (governance gates, including `check_docs.py` ADR index and reference checks).
- `git grep -n "uses:" -- .github/` shows no deprecated Intel macOS runner labels.
- Remote CI run `53154512307` (commit `3240082`): all 11 jobs green, including `macOS Clang (arm64 native)` with the `uname -m == arm64` assertion passing on `macos-latest` — native `arm64` verification observed.
- `docs/development/requirements.md` NFR-002 and `README.md` §Supported Platforms state the verified status; `docs/development-status.md` records the observation.

## Status history

- 2027-01-01: Accepted (explicit maintainer approval recorded in the session decision card for the 2027-01-01 handoff batch).
- 2027-01-01: v0.2 (TC-044) — the explicit `uname -m == arm64` check was added to the `macOS Clang (arm64 native)` job; native verification stays pending until that job is observed green after a push.
- 2027-01-01: v0.3 (TC-045) — native `arm64` verification observed green: CI run `53154512307` (commit `3240082`), all 11 jobs including `macOS Clang (arm64 native)` succeeded after BUG-024/BUG-025 repairs; status promoted to "verified".
