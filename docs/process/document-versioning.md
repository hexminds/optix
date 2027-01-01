---
title: Document Versioning and Commit Lock
doc_id: PROC-DOCVER
version: 0.3
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Document Versioning and Commit Lock

> The frontmatter convention is in [`docs/README.md`](../README.md). This file explains the **semantics** of versions, the bump rules, and the commit lock enforced by `tools/doc_version.py`.

## 1. Version semantics

The frontmatter `version` is the **document's own content version**, not the software version and not a substitute for a commit hash.

- Format `x.y`, two integers, starting at `0.1`.
- Each substantive change increments `y` (`0.1` -> `0.2`); `x` stays unchanged.
- There is no `1.0` threshold; documents evolve with the implementation. To mark a document as frozen, use `status: Deprecated` pointing to its replacement.

## 2. What counts as a substantive change

| Change | Bump | Update `last_reviewed` |
| --- | --- | --- |
| Conclusion, rule, boundary, or invariant changes | Mandatory | Mandatory |
| Numbers (test counts, check counts) change | Mandatory | Mandatory |
| Section or entry added/removed | Mandatory | Mandatory |
| Table row or checklist item added | Mandatory | Mandatory |
| Typo, punctuation, line-break change | Mandatory (see §3) | Mandatory |
| Only `version` and `last_reviewed` themselves | Not applicable | Not applicable |

## 3. Why no size distinction is made

This project does not distinguish "substantive" from "minor", because **making that judgement is itself a source of disagreement** while a gate must be machine-decidable. If a "minor change needs no bump" exception were allowed, any body edit could claim to be minor and the version would lose its meaning.

The cost is that versions grow faster than content. That is acceptable: a reader only needs to know "this document differs from the one I saw", and exact differences belong to `git log -p`.

## 4. Exempt files

| File | Reason |
| --- | --- |
| `docs/adr/0000-template.md` | Template; `adr_id` is a placeholder |
| VitePress user docs under `docs/guide/`, `docs/api/`, `docs/examples/`, `docs/index.md` | Not part of the governed document set; they use VitePress frontmatter |
| Generated artifacts (`docs/.vitepress/dist/`, build output) | Not committed |

## 5. Commit lock (`tools/doc_version.py`)

```sh
python tools/doc_version.py --check                      # commit lock
python tools/doc_version.py --bump docs/process/tdd-policy.md  # bump +0.1 and refresh date
python tools/doc_version.py --selftest                   # verify the lock works
```

Implementation compares the working tree with `HEAD`:

- File absent from `HEAD` (new document): no bump required.
- Body (excluding frontmatter) changed while `version` is unchanged: error.
- Only frontmatter changed with a bumped `version`: pass.
- Not inside a Git repository: print `skipped` and exit 0.

## 6. Relationship to the hook

`.githooks/pre-commit` runs in order:

1. `tools/check_docs.py` (structure and ID reference integrity)
2. `tools/doc_version.py --check` (commit lock)
3. `tools/check_copyright.py` (Apache-2.0 `LICENSE`, `NOTICE`, and two-line SPDX headers)
4. `tools/check_commit_msg.py --selftest` (commit-message gate)
5. `tools/gen_ai_index.py --check` (`.ai/` and `tracking/` index and status board sync)
6. `tools/check_context_budget.py` and `--boot` (context size)

Any failure rejects the commit. The hook is local (`git config core.hooksPath .githooks`); clones must configure it once. Commits made without the hook must still run the commands in [`definition-of-done.md`](definition-of-done.md) §3 manually.

Documents are not bumped in bulk just because "many files changed"; each document is judged on its own.

## 7. Review

`last_reviewed` means "the last time someone read this and confirmed it still holds", not "the last time it was edited". Update just the date when the implementation changed but the document is still correct, or when a referenced section number moved.
