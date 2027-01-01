---
card_id: TC-041
title: Upgrade setup-node to v7 and audit macOS runner architecture assumptions
level: L1
status: Done
owner: maintainers
created: 2027-01-01
related_adr: [ADR-0016]
related_task: []
related_inv: [INV-07]
---

# TC-041 Upgrade setup-node to v7 and audit macOS runner architecture assumptions

## Goal

`.github/workflows/docs.yml` uses `actions/setup-node@v7`, and the CI/workflow files contain no deprecated Intel macOS runner labels, no `x86_64` binary hardcoding, and no stale `setup-node@v4` reference.

## Basis
- Handoff memo: `.ai/inbox/MATUM-20270101-ci-macos-arch-and-actions-upgrade.md`.
- Reference: GitHub Releases API check recorded in the memo (`actions/setup-node` latest `v7.2.0`).
- `ADR-0016` (macOS arm64 scope).

## Change level and rationale

L1: CI workflow plugin upgrade and audit; no library behavior or public contract change.

## Design (mandatory before coding)
1. **Change points and files**: `.github/workflows/docs.yml` line 49 changes `actions/setup-node@v4` to `@v7`; `.github/workflows/ci.yml` is audited for `macos-15-intel`, Rosetta 2, Homebrew, and `x86_64` assumptions (no edit unless a defect is found).
2. **Approach**: single-line workflow version bump; static audit with `git grep` over `.github/` for `uses:`, runner labels, and architecture-specific flags; document the audit result in the handoff and status.
3. **Compatibility and impact**: `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24: true` is already set in `docs.yml`; `setup-node@v7` retains `node-version`, `cache`, and `cache-dependency-path` inputs. No public API, CTest, or documentation site content change; remote CI execution cannot be observed locally.
4. **Rejected alternatives and why**: (a) pin to `v7.2.0` — rejected because every other workflow action uses a major-version tag; (b) add `macos-15-intel` to the matrix — rejected per ADR-0016 (Homebrew warnings/bottles and no native arm64 evidence).
5. **Verification**: `git grep -n "uses:" -- .github/` (no `setup-node@v4`), `git grep -ni "macos-15-intel\|x86_64\|rosetta" -- .github/` reports no hardcoded Intel assumptions, `python tools/verify.py`. Expected values come from the memo's verification suggestions.

## Allowed files (whitelist)
- `.github/workflows/docs.yml`
- `.github/workflows/ci.yml` (audit only; edit only if a concrete defect is found)

## Explicitly forbidden
- Do not add new runners, matrix jobs, or Homebrew flags without a documented failure.
- Do not push or trigger remote workflows.

## Test plan (written before implementation)
- Added/modified tests: static grep assertions listed in Verification.
- Red-stage command and expected failure: `git grep -n "setup-node@v4" -- .github/` exits 0 before the edit.
- Failure paths: deprecated runner label, obsolete plugin version.

## Acceptance
- [ ] `actions/setup-node@v7` in `docs.yml`; no `setup-node@v4` anywhere in `.github/`.
- [ ] macOS arch audit recorded; no deprecated Intel runner labels or x86_64 hardcoding.
- [ ] Governance gates green; remote CI run remains an open observation item.

## Documents to synchronize
- [ ] `docs/development-status.md`, `tracking/development-log.md`

## Actual changes / Deviations (fill in on completion)
Changed `actions/setup-node@v4` -> `@v7` in `.github/workflows/docs.yml:49`; removed the obsolete `!docs/development-log.md` negation in the same file after the tracking/ migration. Static audit: `git grep -n "uses:" -- .github/` shows no `setup-node@v4`, and `git grep -ni "macos-15-intel|x86_64|rosetta" -- .github/` finds no matches; `.github/workflows/ci.yml` uses `macos-latest`. Remote CI runs not observed locally (recorded as an open item). Deviations: none.
