---
title: Use Node.js and npm for the documentation site
adr_id: ADR-0011
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# ADR-0011 Use Node.js and npm for the documentation site

## Context

The VitePress site was built with Bun from the initial baseline commit
(`452963f`): `oven-sh/setup-bun@v2`, a committed `docs/bun.lock`, and a manual
`docs/node_modules` cache. No ADR or technology-selection entry recorded that
choice; the baseline simply carried it.

VitePress is a Node tool, and Node is its reference runtime. The repository
already requires npm on developer machines for the C++ dependency workflow, so
Bun adds a second JavaScript toolchain that must be installed and kept in step.
GitHub's `ubuntu-latest` runners also provide Node directly.

The maintainer asked to standardize the documentation build on Node and npm.

## Decision

Use Node.js 24 LTS and the npm bundled with it for the documentation site.

- Pin the two direct dependencies to the versions the Bun lock had:
  `vitepress` `1.6.4` and `vitepress-plugin-llms` `1.14.0`. This change does not
  upgrade them.
- Commit `docs/package-lock.json` (lockfile version 3) and delete
  `docs/bun.lock`; npm is the only JavaScript package manager in the repository.
- Declare `"engines": { "node": ">=22" }` so a local Node older than the
  supported LTS reports an engine warning.
- CI uses `actions/setup-node@v4` with `node-version: 24`,
  `cache: npm`, and `cache-dependency-path: docs/package-lock.json`, then
  `npm ci` and `npm run docs:build`. The Bun setup and the manual
  `docs/node_modules` cache step are removed.

## Consequences

- Local documentation commands become `npm ci` and `npm run docs:build` in
  `docs/`; Bun is no longer required.
- The CI cache moves from `docs/node_modules` to npm's package cache. `npm ci`
  removes and reinstalls `node_modules`, so caching that directory would not
  help.
- `npm ci` fails when `package.json` and `package-lock.json` disagree, replacing
  the old `bun install` behavior that could silently update the lockfile.
- The direct dependencies keep their locked versions; transitive dependencies
  are resolved once into `package-lock.json` and pinned from then on.
- Historical Bun mentions in `tracking/development-log.md`, `tracking/bug-log.md`, and
  old task cards remain as historical records and are not rewritten.
- No public header, library ABI, CLI contract, or CTest behavior changes.

## Alternatives considered

- **Keep Bun.** Rejected: it is an undocumented baseline choice, adds a second
  JavaScript toolchain, and offers no measured advantage for this site.
- **Use pnpm or Yarn.** Rejected: both still need Node, and either would add a
  package-manager install step and a third lockfile format without a benefit.
- **Use Node 22 LTS.** Rejected: still supported, but Node 24 is the current
  active LTS and the version the workflow pins.
- **Cache `docs/node_modules` as before.** Rejected: `npm ci` deletes it before
  installing, so setup-node's npm cache is the correct layer.

## Verification

- `npm ci` and `npm run docs:build` in `docs/` succeed locally and emit the
  same 152 published pages (153 HTML files including `404.html`) plus a
  sitemap with 152 URLs.
- `tests/check_docs.py`, `tests/doc_version.py --check`, and
  `tools/check_context_budget.py` pass.
- The workflow diff is reviewed against the GitHub Actions Pages contract
  (`configure-pages` -> `upload-pages-artifact` -> `deploy-pages`); the
  published proof is the `Deploy Docs` run after the change is pushed.

## Status history

- 2026-12-06: Proposed and accepted on the maintainer's explicit request to
  replace Bun with Node and npm.
