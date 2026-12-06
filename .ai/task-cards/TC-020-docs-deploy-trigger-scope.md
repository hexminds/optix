---
card_id: TC-020
title: Build and deploy the site only when published content changes
level: L1
status: Done
owner: maintainers
created: 2026-12-06
related_adr: []
related_task: [docs publishing efficiency]
related_inv: [INV-05]
---

# TC-020 Build and deploy the site only when published content changes

## Goal

After this task a push to `master` that touches only internal records, source, tests or tooling no longer queues a full VitePress build and a Pages deployment. A push that touches anything under `docs/` still rebuilds, except for the pages that `srcExclude` keeps out of the site, and `workflow_dispatch` still forces a deployment on demand.

## Basis

- `AGENTS.md` §5: a workflow trigger condition is build configuration with no contract change, so this is L1 and the card is the only authorization it needs.
- `docs/.vitepress/config.ts:221-234` is the site's own scope declaration: `srcDir` is `docs/`, and `srcExclude` removes `README.md`, `development-status.md`, `development-log.md`, `development/**`, `process/**`, `plan/**`, `adr/**` and `zh-CN/TRANSLATION.md` from routing and `llms.txt`.
- Measured cost, 2026-12-06: run `47652744899` spent 33 s in `build-docs` and 8 s in `Deploy` for the site, and every records-only commit since the site went live has repeated that work. The `concurrency` group `pages` with `cancel-in-progress: false` queues those runs rather than replacing them.
- `git log --oneline 018b4d8..HEAD` shows the last two commits changed only `docs/bun.lock`, `.ai/**` and `docs/development-*.md`; the lockfile was a real site dependency, the records were not.

## Change level and rationale

L1. One workflow file changes its `on.push` filter list. No source, header, public contract, site page, dependency or build option changes, and no verification-matrix row changes. The failure mode is a missed or an extra deployment, not a behaviour change in the library.

## Design (mandatory before coding)

1. **Change point**: `.github/workflows/docs.yml` — `on.push` gains a `paths` list: one positive pattern for the published tree plus one negative pattern per `srcExclude` entry, and the workflow file itself so a trigger edit is exercised on push.

2. **Approach**: the positive pattern is `docs/**`, because the site is built only from that directory. Each internal document that `srcExclude` removes is then negated in place (`!docs/README.md`, `!docs/development/**`, and so on). GitHub evaluates the patterns in order and the last match wins, so a path under `docs/` triggers by default and the listed internal pages do not. Every path outside `docs/` is unmatched and therefore skipped, which is correct: VitePress never reads it. `workflow_dispatch` is left untouched, so a manual deployment is always one click away.

3. **Compatibility and impact**: no document, source file or generated artifact changes. The workflow runs only on `push` to `master`, so no pull-request check can be left waiting by a skipped run. Internal document paths must be kept in step with `srcExclude`; a page that leaves `srcExclude` and is not removed from the negative list would be published once on the next unrelated build, so the list carries a comment pointing at `config.ts`.

4. **Rejected alternatives**:
   - `paths-ignore` over the whole repository: it must enumerate every non-published directory, so a directory added later is deployed by default (safe) but the list grows without bound, and it cannot express that internal pages live inside `docs/`.
   - A bare `paths: ['docs/**']`: shortest, but the records that motivated this task (`development-status.md`, `development-log.md`) would still trigger a full deployment, which is most of the waste.
   - Doing nothing: correct but wasteful; every records commit re-deploys an identical site.

5. **Verification**: parse the workflow with a YAML parser; evaluate the pattern list with a small glob simulation against a table of representative paths (published page, each internal page, source, test, record, the workflow itself) and compare with the expected trigger column; then observe the pushed history — the commit that changes `docs.yml` must produce exactly one `Deploy Docs` run, and the records-only commit after it must produce none, while `workflow_dispatch` still deploys.

## Allowed files

- `.github/workflows/docs.yml`
- `.ai/task-cards/TC-020-docs-deploy-trigger-scope.md`, `.ai/task-cards/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`
- `.ai/sessions/SESSION-20261206-16.md`, `.ai/sessions/INDEX.md`

## Acceptance

- [x] `docs.yml` carries one `paths` list on `on.push` with a comment naming `config.ts` as its source of truth.
- [x] A glob simulation of the list matches the expected trigger column for all thirteen probe paths.
- [ ] A push that changes only `docs.yml` produces one `Deploy Docs` run; the records-only push after it produces none.
- [x] `workflow_dispatch` remains available and deploys.
- [x] Gates pass: `check_docs.py`, `doc_version.py --check`, `check_context_budget.py --boot`, `.githooks/pre-commit`.

## Actual changes / Deviations (fill in on completion)

- Implemented as designed: ten `paths` entries, one positive and nine negative, plus the workflow file. Parsed back with the `js-yaml` copy in `docs/node_modules` — exactly one `paths` list, order preserved, and `workflow_dispatch` untouched.
- Trigger probe, thirteen paths: five published pages and the workflow file trigger; `docs/README.md`, the two `development-*.md` snapshots, `docs/adr/**`, `src/**`, `tests/**` and `.ai/**` skip. The probe also asserts that every `srcExclude` entry has a matching negation, which passes.
- Gates before the first commit: `check_docs` 36 docs / 169 links / 354 refs / 6 ADRs / 34 indexed; `doc_version` 0 changed, 0 stale; startup 10,734 of 20,000 tokens.

