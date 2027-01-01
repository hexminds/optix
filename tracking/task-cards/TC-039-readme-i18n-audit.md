---
card_id: TC-039
title: Clean public README sponsor badges and add a Simplified Chinese entry mirror
level: L1
status: Done
owner: maintainers
created: 2027-01-01
related_adr: []
related_task: []
related_inv: [INV-04]
---

# TC-039 Clean public README sponsor badges and add a Simplified Chinese entry mirror

## Goal

After this task, `README.md` contains no third-party sponsor URLs, `README.zh-Hans.md` exists as a Simplified Chinese entry mirror pointing to `README.md` and `docs/zh-Hans/`, and `AGENTS.md` §2.4 states the four-repo English-source-of-truth rule.

## Basis
- Handoff memo: `.ai/inbox/20270101-matum-public-i18n-audit.md`.
- Reference: `matum/README.zh-Hans.md`, `matum/AGENTS.md` language rule.
- Contract: `AGENTS.md` §2.4; `CONTRIBUTING.md` -> Language.

## Change level and rationale

L1: repository entry documentation and wording alignment; no public API, CLI, diagnostic, or build contract change.

## Design (mandatory before coding)
1. **Change points and files**: `README.md` removes the two third-party sponsor badge lines (15-16) and corrects the license line to Apache-2.0; `README.zh-Hans.md` is added as a concise Chinese entry mirror; `AGENTS.md` §2.4 adds the four-repo English-source-of-truth and untouched-historical-archive clarification while retaining the existing bilingual user-page parity rule.
2. **Approach**: mirror `matum/README.zh-Hans.md` structure (title, English-source-of-truth note, concise feature summary, quick links to docs/guide and `AGENTS.md`); keep `README.md` as the source of truth; fix the stale MIT license line because it contradicts the Apache-2.0 `LICENSE` and `NOTICE` adopted under TC-037.
3. **Compatibility and impact**: root `README.md` and `README.zh-Hans.md` are not governed by `check_docs.py` frontmatter or site locale-parity checks; however `check_language` scans all text files and would flag CJK in `README.zh-Hans.md`, so `ALLOWED_NON_ASCII` in `tools/check_docs.py` must include the new file explicitly. No build or test impact.
4. **Rejected alternatives and why**: (a) rewrite the entire stale `README.md` to match ADR-0015 — rejected as out of scope for this audit memo; the stale feature/platform tables are recorded as an open issue instead; (b) translate the full `README.md` verbatim — rejected because `matum` uses a concise entry mirror, not a full duplicate.
5. **Verification**: `python tools/check_docs.py` (English-only allowlist covers `README.zh-Hans.md`), `python tools/verify.py`, `git grep -n "muhammadfiaz" -- README.md` returns no match, `README.zh-Hans.md` links to `README.md`, `docs/zh-Hans/`, and `AGENTS.md`. Expected values come from the memo's verification suggestions.

## Allowed files (whitelist)
- `README.md`, `README.zh-Hans.md`, `AGENTS.md`, `tools/check_docs.py`

## Explicitly forbidden
- Do not rewrite unrelated stale feature tables in `README.md` in this batch.
- Do not add third-party sponsorship or tracking URLs.

## Test plan (written before implementation)
- Added/modified tests: `tools/check_docs.py` `ALLOWED_NON_ASCII` includes `README.zh-Hans.md`.
- Red-stage command and expected failure: `python tools/check_docs.py` with the new Chinese mirror before allowlisting -> `non-English text` error on `README.zh-Hans.md`.
- Failure paths: badge URL still present, broken link in the Chinese mirror.

## Acceptance
- [ ] Zero third-party sponsor URLs in `README.md`.
- [ ] `README.zh-Hans.md` exists and links to `README.md`, `docs/zh-Hans/`, `AGENTS.md`.
- [ ] `AGENTS.md` §2.4 aligns with the four-repo rule; governance gates green.

## Documents to synchronize
- [ ] `AGENTS.md`, `docs/development-status.md`, `tracking/development-log.md`

## Actual changes / Deviations (fill in on completion)
Removed the two third-party sponsor badge lines and corrected the stale MIT license line to Apache-2.0 in `README.md`; added `README.zh-Hans.md` linking `README.md`, `docs/zh-Hans/`, and `AGENTS.md`; added `README.zh-Hans.md` to `ALLOWED_NON_ASCII` in `tools/check_docs.py`; aligned `AGENTS.md` §2.4 with the four-repo English-source-of-truth rule. Deviations: the remaining stale ADR-0015 feature tables in `README.md` were left for a separate INV-01 sync batch and recorded in `docs/development-status.md` Open items. `python tools/verify.py --gates-only` 11/11 passed.
