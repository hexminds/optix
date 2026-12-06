---
card_id: TC-019
title: Repair the docs lockfile so Deploy Docs can install and publish to hexminds.github.io/optix
level: L1
status: Done
owner: maintainers
created: 2026-12-06
related_adr: []
related_task: [CI repair follow-up, docs publishing]
related_inv: [INV-05]
---

# TC-019 Repair the docs lockfile so Deploy Docs can install and publish to hexminds.github.io/optix

## Goal

After this task `https://hexminds.github.io/optix/` serves the built documentation. `Deploy Docs` fails at `Install dependencies` because `docs/bun.lock` requests `optix@2.0.1` from the npm registry and gets a 404. The lockfile's three references are a renamed `argparse@2.0.1`, so the fix is a rename back, not a package-manager change.

## Basis

- `AGENTS.md` §2.2 (build configuration verified on the available toolchain); `docs/process/change-control.md` §1: a lockfile repair with no source or contract change is L1.
- Evidence, 2026-12-06: run `47651671870` fails with `error: GET https://registry.npmjs.org/optix/-/optix-2.0.1.tgz - 404`. Reproduced locally with `bun 1.4.5` — the same version `oven-sh/setup-bun@v2` installs — in `docs/`.
- `npm view optix versions` returns `0.1.0`, `1.0.0`, `1.1.0`; there is no 2.0.1. `npm view argparse@2.0.1 dist.integrity` returns `sha512-8+9WqebbFzpX9OR+Wa6O29asIogeRMzcGtAINdpMHHyAg10f05aSFVBbcEqGf/PXw1EjAZ+q2/bEBg3DvurK3Q==`, the exact hash carried by the `optix` entry, and the string `argparse` appears zero times in `bun.lock`.
- Sort order corroborates it: the bogus entry sits between `algoliasearch` and `bail`, the position `argparse` occupies. `markdown-it` and `js-yaml` both ship command-line front ends that depend on `argparse@^2.0.1`.
- The defect is from the baseline commit `452963f`; `Deploy Docs` had never reached this step because it used to fail at `configure-pages` (BUG-012), and every local build reused an existing `docs/node_modules`.

## Change level and rationale

L1. One generated file changes in three lines; no source, header, dependency requirement, build option or document changes. The dependency set is identical to what `docs/package.json` has always declared.

## Design (mandatory before coding)

1. **Change point**: `docs/bun.lock` — the package key `"optix": ["optix@2.0.1", ...]` becomes `"argparse": ["argparse@2.0.1", ...]`, and the two dependency maps in `js-yaml` and `markdown-it` change `"optix": "^2.0.1"` to `"argparse": "^2.0.1"`. Integrity hashes stay untouched because they already belong to `argparse@2.0.1`.

2. **Approach**: fix the data, keep the toolchain. Regenerating the lock from scratch was rejected — it would silently re-resolve 255 packages and hide whether the rest of the file is sound. A surgical rename plus `--frozen-lockfile` proves both at once: the entry is right and the rest of the file is self-consistent.

3. **Compatibility and impact**: no runtime dependency is added or removed; `docs/package.json` is untouched. The published site's `base` is already `/optix/` and the sitemap hostname is already `https://hexminds.github.io/optix/`, so the deploy target needs no configuration change.

4. **Rejected alternatives**:
   - Delete `bun.lock` and let CI resolve fresh: reproducible only by luck, and it would erase the evidence that the rest of the file is valid.
   - Switch `Deploy Docs` to `npm ci`: correct but larger — it replaces the package manager, the cache key and the lockfile format to fix a three-line defect.
   - Pin `bun install --frozen-lockfile` in the workflow without repairing the lock: turns a wrong dependency into a hard failure, which is better than the status quo but still leaves the site unpublished.

5. **Verification**: `bun install --frozen-lockfile` (expected `1 package installed`), then `bun install` again (expected `no changes`), then `bun run docs:build` (expected 151 HTML pages and a sitemap). The published proof is the `Deploy Docs` run on the pushed commit plus a fetch of `https://hexminds.github.io/optix/`.

## Allowed files

- `docs/bun.lock`
- `.ai/bug-log.md`, `.ai/task-cards/TC-019-docs-lockfile-repair.md`, `.ai/task-cards/INDEX.md`
- `docs/development-status.md`, `docs/development-log.md`
- `.ai/sessions/SESSION-20261206-15.md`, `.ai/sessions/INDEX.md`

## Acceptance

- [x] `bun install --frozen-lockfile` succeeds in `docs/`.
- [x] A second `bun install` reports no changes, so no other entry is fabricated.
- [x] `bun run docs:build` emits 151 pages and the sitemap.
- [x] BUG-014 records symptom, root cause, fix, verification and lesson.
- [x] The `Deploy Docs` job on the pushed commit deploys and `https://hexminds.github.io/optix/` returns the site.
- [x] Commit message carries the type prefix and the card anchor: `2c230f1`.

## Actual changes / Deviations (fill in on completion)

- Implemented as designed; three lines changed, no deviation. `bun 1.4.5` was installed through npm with `--allow-scripts=bun` so the reproduction used the same version the workflow installs.
- Published: run `47652744899` on `2c230f1` completed `build-docs` in 33 s and `Deploy` in 8 s; `https://hexminds.github.io/optix/` returns 200 with the expected title, and `/zh-CN/` and `/api/options` also return 200. The only annotation is the runner's Node 20 deprecation note for `actions/upload-artifact@v4`, which is upstream, not a defect here.
