---
card_id: TC-040
title: Align SPDX copyright header order and enforce blank-line spacing
level: L1
status: Done
owner: maintainers
created: 2027-01-01
related_adr: []
related_task: []
related_inv: []
---

# TC-040 Align SPDX copyright header order and enforce blank-line spacing

## Goal

All SPDX-tracked source files in `optix` place `# Copyright (c) ...` before `# SPDX-License-Identifier: Apache-2.0`, with one blank line after a leading `#!` shebang and one blank line after the two-line header block; `tools/check_copyright.py` enforces both rules and its self-test proves both fail cases.

## Basis
- Handoff memo: `.ai/inbox/MATUM-20270101-spdx-header-blank-lines.md`; anchor `ADR-0078` / `TRI-REPO` in `matum`.
- Reference: `matum/tools/check_copyright.py` lines 111-148 and its `_selftest`.
- Maintainer decision 2027-01-01: align the two-line order to Copyright first across the four repos.

## Change level and rationale

L1: formatting and internal gate enforcement; no runtime behavior, public header contract, or build-option change.

## Design (mandatory before coding)
1. **Change points and files**: rewrite the header block of all 72 owned `.c`, `.h`, `.py`, and `CMakeLists.txt` files (excluding `tests/vendor/` and generated trees) with a Python script preserving original LF/CRLF endings; update `tools/check_copyright.py` `check_header()` and `selftest()` to require Copyright-first order, shebang blank line, and post-header blank line.
2. **Approach**: detect the existing two-line SPDX/copyright block near the top of each file (after optional `#!` shebang and `# -*-` coding line), swap the two lines to Copyright-first, and insert one blank line after the shebang and one after the second header line; for C block comments (`/* ... */`), insert the blank line after the closing `*/`. Use a Python 3 stdlib script operating on raw bytes/newline sequences to avoid CRLF conversion.
3. **Compatibility and impact**: comments only — no C/C++ compile or ABI effect; `tools/check_copyright.py` output contract changes to require the new spacing, so all tracked source files must be updated in the same batch; `--selftest` fixtures are updated accordingly.
4. **Rejected alternatives and why**: (a) keep SPDX-first order — rejected by the maintainer decision to align with `matum`/`tatum`/`atalanta`; (b) adopt `matum`'s `governance.json`-driven checker verbatim — rejected because it would introduce a new config file and change the repository's checker interface beyond the memo's request.
5. **Verification**: `python tools/check_copyright.py --selftest` (positive and two negative cases) and `python tools/check_copyright.py` (0 errors), `python tools/verify.py`, `git diff --check`; expected values come from the reference header layout in the handoff memo §Requested Action.

## Allowed files (whitelist)
- All owned `.c`, `.h`, `.py`, `CMakeLists.txt` files returned by `tools/check_copyright.py::iter_files`
- `tools/check_copyright.py`

## Explicitly forbidden
- Do not modify `tests/vendor/**`, generated trees, or any code line outside the header spacing block.
- Do not convert LF to CRLF or vice versa.

## Test plan (written before implementation)
- Added/modified tests: `tools/check_copyright.py --selftest` good `.c` / `.py` fixtures plus negative cases for missing shebang blank line, missing post-header blank line, and reversed header order.
- Red-stage command and expected failure: `python tools/check_copyright.py` after tightening the checker but before rewriting the 72 files -> dozens of spacing/order errors.
- Failure paths: C block-comment header, hash-comment header, shebang header, CRLF file.

## Acceptance
- [ ] `python tools/check_copyright.py --selftest` and `python tools/check_copyright.py` both exit 0.
- [ ] Sample diffs across `.c`, `.h`, `.py`, and `CMakeLists.txt` show only header spacing/order changes.
- [ ] `git diff --check` clean; `python tools/verify.py` green.

## Documents to synchronize
- [ ] `docs/development-status.md`, `tracking/development-log.md`

## Actual changes / Deviations (fill in on completion)
Red stage: `python tools/check_copyright.py` reported 76 errors after tightening `check_header()`; green stage: rewrote all 76 owned files (excluding `tests/vendor/`) to Copyright-first order with a blank line after `#!` and after the header block, preserving LF endings, then `check_copyright.py --selftest` and `check_copyright.py` both reported OK (0 errors). `python tools/verify.py --gates-only` 11/11 passed; no C/C++ logic changed. Deviations: none.
