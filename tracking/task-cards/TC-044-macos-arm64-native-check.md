---
doc_id: TC-044
version: 0.1
status: Confirmed
level: L1
created: 2027-01-01T22:29:54+08:00
related_inv: [INV-07]
related_adr: [ADR-0016]
related_docs: docs/development/operations.md, docs/development/requirements.md
technology_sync: docs/development/tech-selection.md §CI (GitHub Actions) | N/A: no tooling change
---

# TC-044 — Explicit native arm64 architecture check for the macOS CI job

## Design

1. **Change points and files**:
   - `.github/workflows/ci.yml`: rename the macOS matrix entry to `macOS Clang (arm64 native)` and add a "Verify native architecture" step (before dependency install) that fails unless `uname -m` reports `arm64` on the `macos-latest` runner.
   - `docs/adr/0016-macos-arm64-supported-target.md`: record in Status history that the explicit architecture check slice is implemented (TC-044); the "verified" promotion still requires an observed green run, which needs a push.
   - `docs/development/operations.md`: job-name mention updated to match the renamed matrix entry (no job-count change).
   - `docs/development-status.md`, `tracking/development-log.md`, `.ai/sessions/SESSION-20270101-02.md`: record the slice and the remaining push-gated verification.

2. **Approach**: `macos-latest` currently resolves to an Apple Silicon (`arm64`) runner. The check runs `uname -m` and aborts with a `::error::` annotation unless the value is exactly `arm64`, so a future silent runner-image change (e.g. `macos-latest` flipping to Intel or a renamed image) can no longer produce an unpinned-architecture green run. No new matrix entry, no compiler or flag change.

3. **Compatibility and impact**: workflow file only plus documentation records; the matrix stays 7 jobs, so NFR-002 acceptance text ("7-job CI matrix") is unchanged. The renamed job appears in `docs/development/operations.md` prose and the ADR decision bullets, both updated in the same batch. `check_docs.py` scans the workflow for CJK; additions are ASCII English. No build or test impact locally (Actions cannot execute in this environment).

4. **Rejected alternatives**:
   - *Add a `macos-13` Intel job for explicit `x86_64` coverage* — rejected: ADR-0016 already rejected Intel-specific runners (Homebrew bottle gaps, 31m44s `brew install` observed in `matum`), and `x86_64` remains a compatibility target covered conceptually via Rosetta transition coverage; adding a job also changes the NFR-002 job count.
   - *Assert `CMAKE_SYSTEM_PROCESSOR` from the CMake configure step instead* — rejected: `uname -m` is the direct, toolchain-independent source of truth for the runner architecture; a CMake-level check would be redundant and harder to read in failure annotations.

5. **Verification**: local YAML sanity check (`yaml.safe_load` on the workflow). The functional verification — the macOS job asserting `arm64` and going green — requires a push to `origin/master` and remote CI observation, which is push-gated on user authorization and recorded as the remaining open item; no "verified" claim is written into ADR-0016 until that observation exists.

## Deviations

None.

## Completion

- **Completed**: 2027-01-01. The check landed in commit `8289b2f`; the assertion passed on `macos-latest`, and the job was observed green in CI run `53154512307` (commit `3240082`) after the TC-045 master-CI repairs. ADR-0016 v0.3 promotes native `arm64` verification to "verified".
