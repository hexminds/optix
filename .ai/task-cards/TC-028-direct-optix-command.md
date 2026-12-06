---
card_id: TC-028
title: Make the optix developer command directly runnable
level: L2
status: Done
owner: maintainers
created: 2026-12-07
related_adr: [ADR-0012]
related_task: [P1 — Product work]
related_inv: [INV-05]
---

# TC-028 Make the optix developer command directly runnable

## Goal

`optix init` runs without a `python` prefix in two ways: from the repository
through `tools/optix.cmd` (Windows) or `./tools/optix` (Unix), and from any
directory through an installed `optix` console script. The existing
`python tools/optix ...` invocation keeps working.

## Basis

- ADR-0012 (Accepted, amended by this card) and FR-027.
- Maintainer request: run the command without a `python` prefix.
- Maintainer choice: provide both a repository launcher and an installable
  command.

## Change level and rationale

L2. The scaffolding behavior and flags do not change, but the tool gains a new
distribution surface (`pyproject.toml` and a console entry point) and two
launchers. ADR-0012 is amended in place with a dated note, following the
precedent of ADR-0009.

## Design (mandatory before coding)

1. **Change points and files**
   - `tools/optix_cli.py`: all current logic moves here, importable as
     `optix_cli` and exposing `main()`.
   - `tools/optix`: becomes a thin launcher that puts its own directory on
     `sys.path` and calls `optix_cli.main()`.
   - `tools/optix.cmd`: Windows launcher using `py -3` when available and
     `python` otherwise.
   - `pyproject.toml`: setuptools project mapping the `optix` console script to
     `optix_cli:main` with `package-dir = {"" = "tools"}`.
   - `tests/check_optix_init.py`: one new case for the launchers and packaging
     metadata; existing cases still exercise `tools/optix`.
   - ADR-0012 amendment, EN/ZH guide, status, log, handoff, CHANGELOG.
2. **Approach**
   - The logic moves without behavior changes, so the 11 existing cases remain
     the regression net.
   - The repository launcher keeps working with no install; the console script
     is additive and installs into the caller's environment.
   - `tools/optix.cmd` uses `%~dp0` so it works from any current directory and
     never depends on the caller's PATH for the script itself.
3. **Compatibility and impact**
   - `python tools/optix ...` and `python tests/check_optix_init.py` are
     unchanged.
   - No library source, header, build target, or runtime dependency changes.
   - Installing `optix` into an environment is optional; the repository
     launcher needs no install.
4. **Rejected alternatives**
   - Only a Windows `.cmd`: still unusable from arbitrary directories without a
     PATH change.
   - Only packaging: forces an install just to use the tool inside the clone.
   - Renaming to `optix.py` and relying on file associations: not portable and
     does not yield an `optix` command.
5. **Verification**
   - `python tests/check_optix_init.py` (12 cases) after the move.
   - `tools\optix.cmd --version` and `tools\optix.cmd init ... --yes` from the
     repository root.
   - `pip install --no-build-isolation --prefix <temp> .`, then run the
     generated `optix` launcher from a different working directory for
     `--version` and `init`.
   - `check_docs`, `doc_version --check`, `check_context_budget`, VitePress.

## Allowed files (whitelist)

- `tools/optix`
- `tools/optix_cli.py`
- `tools/optix.cmd`
- `pyproject.toml`
- `.gitignore`
- `tests/check_optix_init.py`
- `docs/adr/0012-project-scaffolding-tool.md`
- `docs/guide/project-scaffolding.md`
- `docs/zh-CN/guide/project-scaffolding.md`
- `docs/development-status.md`
- `docs/development-log.md`
- `.ai/task-cards/TC-028-direct-optix-command.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261207-02.md`
- `.ai/sessions/INDEX.md`
- `CHANGELOG.md`

## Test plan (written before implementation)

- Added case: `tools/optix.cmd` exists and references `%~dp0optix`;
  `pyproject.toml` declares `optix = "optix_cli:main"` and maps the module
  directory to `tools`; `tools/optix_cli.py` exposes `main`.
- Red stage: run the new case before the files exist.
- Green stage: 12/12 cases.
- Manual: `.cmd` launcher and installed `optix` launcher both run `--version`
  and `init` from different working directories.

## Acceptance

- [x] Red stage observed: the new case failed with 3 missing files.
- [x] Green stage 12/12.
- [x] Repository launcher runs without `python`: `tools\optix.cmd --version` and `tools\optix.cmd init ... --yes` succeeded.
- [x] Installed `optix` runs from another directory: temporary venv install, `--version` and `init installed-app` succeeded.
- [x] Existing `python tools/optix` still works: the 11 behavior cases invoke it.
- [x] Documentation gates and site build pass.
- [x] No library or dependency change.

## Documents to synchronize

- [ ] `docs/development-status.md`
- [ ] `docs/development-log.md`
- [ ] ADR-0012 amendment and status history
- [ ] EN/ZH guide "run directly" section
- [ ] `CHANGELOG.md`
- [ ] Session handoff and both indexes

## Actual changes / Deviations (fill in on completion)

- Moved the implementation to `tools/optix_cli.py`; `tools/optix` is now a thin
  launcher that inserts its own directory on `sys.path`.
- Added `tools/optix.cmd` (prefers `py -3`, falls back to `python`) and
  `pyproject.toml` with the `optix = "optix_cli:main"` entry point.
- Added the launcher/packaging test case; 12/12 cases pass.
- Added the EN/ZH "run without python" section and updated FR-027 evidence,
  traceability, status, log, CHANGELOG, and this card.
- **Deviation**: `pyproject.toml` duplicates the version string that also lives
  in `optix_cli.py`; both are `0.1.0` and must be updated together. No
  single-source mechanism was introduced because the tool must stay
  standard-library only and work without installation.
- No commit was made for TC-028; TC-027 was committed first as `7427b24`.
