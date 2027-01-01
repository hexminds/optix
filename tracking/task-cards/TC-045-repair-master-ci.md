---
doc_id: TC-045
version: 0.1
status: Complete
level: L1
created: 2027-01-01T22:47:51+08:00
related_inv: [INV-01]
related_adr: [ADR-0016]
related_docs: docs/development/operations.md
technology_sync: N/A: no tooling choice change (clang-format version already pinned by CI)
---

# TC-045 — Repair master CI failures blocking ADR-0016 native arm64 verification

## Design

1. **Change points and files**:
   - `src/optix_internal.h`: remove the duplicated `optix_validate_fn` typedef + `optix_get_type_validator` declaration block at the end of the header (lines ~193-198); the originals at lines 16-19 stay.
   - `src/*.c`, `src/*.h`, `include/optix/*.h`, `tests/*.c`, `tests/*.h`, `examples/*.c` (owned, non-vendor): apply pinned `clang-format 22.1.3 -i` to fix the formatting-drift violations CI reports.
   - `tracking/bug-log.md`: BUG-024 (typedef redefinition) and BUG-025 (formatting drift) entries.
   - Records: `docs/development-status.md`, `tracking/development-log.md`, session handoff.

2. **Approach**: BUG-024 — the header ends with a verbatim duplicate of the typedef/declaration block; GCC 15 with `-Wpedantic -Werror` rejects the C99 typedef redefinition, breaking `Linux GCC`, `Linux GCC Release`, `Install and Consumer`, and (likely) macOS. Delete the trailing duplicate. BUG-025 — owned sources drifted from pinned `clang-format 22.1.3` (CI red since at least 2026-12-13); regenerate formatting with the exact pinned version locally.

3. **Compatibility and impact**: no public header, CLI, ABI, or diagnostic change (internal header only). All CI jobs currently red on master are expected to return green; the queued run for `8289b2f` is expected to fail for the same pre-existing reasons and will be superseded. macOS failure on run `53151612767` has no retrievable log (15m1s, blob expired); the architecture check landed in TC-044 will run on the next attempt and the result is observed remotely.

4. **Rejected alternatives**:
   - *Keep the trailing duplicate and drop `-Wpedantic`* — rejected: weakens the warning contract to accommodate an obvious accident.
   - *Move the typedef block to the tail and delete the head copy* — rejected: the head placement next to the includes is where the original declaration section lives; the tail block is the duplicate introduced by an earlier edit.
   - *Reformat with a locally available clang-format version other than 22.1.3* — rejected: CI pins 22.1.3; formatting with a different version would reproduce the same drift.

5. **Verification**: failing-first evidence is the remote CI log of run `53151612767` (GCC 15 `-Wpedantic` typedef error; clang-format violations). Local: `clang-format --dry-run --Werror` clean with pinned 22.1.3; MSVC Debug build + full CTest green; `python tools/verify.py` 12/12; then remote CI observation, which also delivers ADR-0016's native `arm64` evidence when the `macOS Clang (arm64 native)` job goes green.

## Deviations

- BUG-025 turned out to cover 61 reformatted files (53 previously violating), larger than the two files named in the CI excerpt; the pinned-version run is authoritative.
- The macOS job's failure on run `53151612767` produced no retrievable log (15m1s, blob expired); its cause is treated as unknown and re-observed on the fix run rather than speculated in the design.

## Completion

- **Completed**: 2027-01-01 (see `tracking/development-log.md` supplement and `.ai/sessions/SESSION-20270101-02.md`).
- **Verification**: local MSVC Debug rebuild + CTest 20/20 after both fixes; `clang-format --dry-run --Werror` 0 violations with pinned 22.1.3; `python tools/check_copyright.py` OK; `python tools/verify.py` 12/12. Remote CI observation (including the `macOS Clang (arm64 native)` job for ADR-0016) is recorded in the development-log supplement after the fix run completes.
