---
card_id: TC-037
title: Adopt Apache-2.0 license, SPDX headers, and tri-repo Python governance baseline
level: L2
status: Done
owner: funnyddq
created: 2027-01-01
related_adr: []
related_task: []
---

# TC-037 · Adopt Apache-2.0, SPDX headers, and tri-repo Python baseline

## Goal

Execute the owner-approved 2027-01-01 governance handoff (`.ai/inbox/2027-01-01-hexminds-governance-plan.md`):
adopt Apache License 2.0 with ASF `NOTICE` and two-line SPDX headers across all owned source and
build files, and align `optix` with the Hexminds native tri-repo Python 3 stdlib baseline
(`tools/check_docs.py`, `tools/doc_version.py`, `tools/check_commit_msg.py` + `.githooks/commit-msg`,
`tools/gen_ai_index.py`, `tools/check_copyright.py`, `tools/verify.py`, and `.ai/STATUS.md` /
`.ai/handoff-practices.md` / `.ai/inbox/.gitkeep`).

## Design

1. **Change points and files**:
   - `LICENSE`, `NOTICE`: replace MIT license with verbatim Apache License 2.0 and add ASF-format `NOTICE` attributing `Hexminds Technology Co., Ltd.`.
   - `tools/check_copyright.py`: new Python 3 stdlib gate validating `LICENSE`, `NOTICE`, and two-line English SPDX headers on `.c`, `.h`, `.cpp`, `.hpp`, `.py`, and `CMakeLists.txt` (excluding `tests/vendor/`, build trees, and generated dirs).
   - Owned `.c`/`.h`/`.py`/`CMakeLists.txt` (72 tracked files, excluding `tests/vendor/`): prepend two-line English SPDX header (`SPDX-License-Identifier: Apache-2.0` and `Copyright (c) 2026 Hexminds Technology Co., Ltd.`), preserving shebangs and include guards.
   - `tools/check_docs.py`, `tools/doc_version.py`: moved from `tests/` via `git mv`; update internal usage text.
   - `tools/check_commit_msg.py`, `.githooks/commit-msg`: new commit-message gate mirroring `tatum`/`matum`/`atalanta` (`<type>(<scope>): <ANCHOR> <subject>`).
   - `tools/gen_ai_index.py`: new generator/checker for `.ai/sessions/INDEX.md`, `.ai/task-cards/INDEX.md`, and `.ai/STATUS.md` (English only to satisfy `check_language`).
   - `tools/verify.py`: new tiered verification entry point (`--docs-only` / `--gates-only` / default).
   - `.githooks/pre-commit`, `.github/workflows/ci.yml`: point doc gates at `tools/` and invoke `check_copyright.py`, `check_commit_msg.py --selftest`, and `gen_ai_index.py --check`.
   - `.ai/STATUS.md`, `.ai/handoff-practices.md`, `.ai/inbox/.gitkeep`: add tri-repo collaboration artifacts in English.
   - `docs/process/definition-of-done.md`, `docs/process/document-versioning.md`, `docs/development/operations.md`, `docs/zh-Hans/TRANSLATION.md`, `tools/README.md`: update script paths from `tests/` to `tools/` and document new gates.
   - `docs/development-status.md`, `.ai/sessions/SESSION-20270101-01.md`: sync current state and record handoff.
2. **Approach**:
   - Pure Python 3 standard library only (INV-05).
   - English only across all code, governance docs, and `.ai/` artifacts so `check_language` passes without adding allowlist entries.
   - Preserve existing `check_docs.py` checks (including `check_language` and `check_locale_parity`) and `doc_version.py` behavior unchanged.
   - Leave historical ADRs (`docs/adr/0001`..`0015`) untouched as historical records.
3. **Compatibility and impact**:
   - License changes from MIT to Apache-2.0 per explicit owner decision (2027-01-01 handoff).
   - No runtime C API, ABI, CLI flag, or diagnostic behavior changes.
   - Moving `tests/check_docs.py` and `tests/doc_version.py` to `tools/` updates `.githooks/pre-commit`, `.github/workflows/ci.yml`, and active process docs.
4. **Rejected alternatives and why**:
   - Keeping doc scripts in `tests/` and wrapping them from `tools/`: leaves duplicate paths and diverges from the tri-repo baseline (`tatum`/`matum`/`atalanta`).
   - Copying Chinese `gen_ai_index.py` templates verbatim from `tatum`: fails `optix`'s `check_language` gate.
5. **Verification**:
   - `python tools/verify.py --docs-only` (covers `check_docs --selftest`, `check_docs`, `doc_version --selftest`, `doc_version --check`, `check_copyright --selftest`, `check_copyright`, `check_commit_msg --selftest`, `gen_ai_index --check`, `check_context_budget --selftest`, `check_context_budget`, `check_context_budget --boot`).
   - `python tests/check_optix_init.py` (verifies `tools/optix_cli.py` still passes after SPDX header).
   - Confirm `LICENSE` is verbatim Apache-2.0 and `NOTICE` follows ASF template.

## Allowed files (whitelist)

- `.ai/task-cards/TC-037-apache2-and-tri-repo-baseline.md`
- `.ai/sessions/SESSION-20270101-01.md`
- `.ai/sessions/INDEX.md`
- `.ai/task-cards/INDEX.md`
- `.ai/STATUS.md`
- `.ai/handoff-practices.md`
- `.ai/inbox/.gitkeep`
- `LICENSE`
- `NOTICE`
- `.githooks/pre-commit`
- `.githooks/commit-msg`
- `.github/workflows/ci.yml`
- `tools/check_docs.py` (moved from `tests/check_docs.py`)
- `tools/doc_version.py` (moved from `tests/doc_version.py`)
- `tools/check_copyright.py`
- `tools/check_commit_msg.py`
- `tools/gen_ai_index.py`
- `tools/verify.py`
- `tools/README.md`
- `docs/process/definition-of-done.md`
- `docs/process/document-versioning.md`
- `docs/development/operations.md`
- `docs/development-status.md`
- `docs/zh-Hans/TRANSLATION.md`
- All 72 owned `.c`, `.h`, `.py`, and `CMakeLists.txt` files tracked in Git (excluding `tests/vendor/`) for two-line SPDX header insertion only.
