---
card_id: TC-022
title: Run the Pages artifact upload on Node 24
level: L1
status: Done
owner: maintainers
created: 2026-12-06
related_adr: []
related_task: [CI maintenance]
related_inv: []
---

# TC-022 Run the Pages artifact upload on Node 24

## Goal

A Deploy Docs run no longer emits the runner annotation "Node.js 20 is deprecated" for
`actions/upload-artifact@v4`. The Pages artifact is uploaded by the Node 24 build of the
action, with the published site unchanged.

## Basis

- GitHub's changelog of 2025-09-19 deprecates Node 20 on Actions runners; actions pinned
  to it are forced onto Node 24 and annotated.
- `actions/upload-pages-artifact@v3` is a composite action whose only upload step pins
  `actions/upload-artifact@v4` (Node 20). The repository never calls `upload-artifact`
  directly, so the annotation comes from this nesting.
- `actions/upload-pages-artifact@v5` pins `actions/upload-artifact@v7.0.0` (Node 24) and
  keeps the same inputs: `name`, `path`, `retention-days`; it adds
  `include-hidden-files`, default `false`.
- The built site (`docs/.vitepress/dist`) contains no dotfiles, so the new hidden-file
  default removes nothing.

## Change level and rationale

L1. One workflow dependency changes; no source, header, public contract, site page or
verification-matrix row changes. The failure mode is a failed upload, not a library
behaviour change.

## Design (mandatory before coding)

1. **Change point**: `.github/workflows/docs.yml` — the Upload artifact step moves from
   `actions/upload-pages-artifact@v3` to `@v5`.
2. **Approach**: use the maintained major tag, as the other Actions in this repository do,
   rather than a commit SHA. v5 keeps the composite tar step and swaps the nested upload
   to `upload-artifact@v7.0.0`; `path: docs/.vitepress/dist` is unchanged.
3. **Compatibility and impact**: the deploy job only consumes the `github-pages` artifact
   name, which has not changed. No public document, generated artifact or API changes.
   The workflow file is in its own `on.push.paths`, so this commit queues exactly one
   Deploy Docs run.
4. **Rejected alternatives**:
   - Ignore the annotation: it would persist on every deploy and hide future Node
     deprecations in the same log.
   - Pin a newer `upload-artifact` directly: the repository would have to replace the
     composite action's tar preparation and `if-no-files-found` handling.
   - SHA-pin v3's nested action: the nesting is internal to v3 and cannot be overridden.
5. **Verification**: parse `docs.yml` with a YAML parser; inspect the v5 `action.yml` to
   confirm the nested `upload-artifact@v7.0.0`; after the push, confirm the Deploy Docs
   log has no Node 20 annotation and the site URL still returns 200.

## Allowed files

- `.github/workflows/docs.yml`
- `.ai/task-cards/TC-022-pages-artifact-node24.md`, `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261206-19.md`, `.ai/sessions/INDEX.md`

## Acceptance

- [x] `upload-pages-artifact` is at v5.
- [x] `docs.yml` parses as YAML.
- [x] v5's `action.yml` pins `actions/upload-artifact@v7.0.0`.
- [x] The built site has no hidden files, so the default `include-hidden-files: false` is compatible.
- [x] The pushed Deploy Docs run has no Node 20 annotation and the site still serves.

## Actual changes / Deviations (fill in on completion)

- Implemented as designed: one line changed in `docs.yml`; Ruby/Psych parsed the file.
  `repos/actions/upload-pages-artifact/contents/action.yml?ref=v5.0.0` shows the nested
  `upload-artifact@v7.0.0`; `Get-ChildItem -Force docs/.vitepress/dist` lists no dotfiles.
- The pushed-run acceptance item is checked after the Deploy Docs run completes.
- Pushed run `47658418367` on `9fd8ad4`: `build-docs` 31 s and `Deploy` 13 s, both
  success; the check-run annotation lists for both jobs are empty, the log has no
  `Node.js 20` match, the nested upload action is SHA `bbbca2d` (v7.0.0), and
  `https://hexminds.github.io/optix/` returns 200.
