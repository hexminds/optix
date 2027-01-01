---
card_id: TC-030
title: Name the installable distribution optix-cli
level: L2
status: Done
owner: maintainers
created: 2026-12-07
related_adr: [ADR-0012]
related_task: [P1 — Product work]
related_inv: [INV-05]
---

# TC-030 Name the installable distribution optix-cli

## Goal

Publish the scaffolding tool as `optix-cli` while keeping the module
`optix_cli` and the `optix` console command unchanged.

## Basis

- PyPI `optix` is occupied by an unrelated 2022 optics library (`0.2.3`,
  "Optics simplified"), which has no console entry points.
- `optix-tools` and `optix-cli` were both free on PyPI.
- The package is a single command-line interface, and its module is already
  `optix_cli.py`; `optix-cli` aligns the distribution, module, and command.

## Design

1. **Change points**
   - `pyproject.toml`: `name = "optix-cli"`.
   - EN/ZH guide: state the distribution name next to the install commands.
   - ADR-0012, FR-027, traceability, CHANGELOG, log, handoff.
2. **Approach**
   - Change packaging metadata only. The module, entry point, launcher, and
     generated projects are untouched.
3. **Compatibility and impact**
   - The package has not been published. Locally, `optix-tools` must be
     uninstalled before installing `optix-cli`, otherwise two distributions own
     `optix.exe`.
   - Existing users of the local install run the same `optix` command.
4. **Rejected alternatives**
   - `optix`: already taken, and a PEP 541 takeover is not justified.
   - `optix-tools`: accurate but vague; it does not match the `optix_cli`
     module and suggests a multi-tool suite.
   - `pyoptix`-style names: already associated with NVIDIA bindings.
5. **Verification**
   - PyPI JSON returns 404 for `optix-cli` before publication.
   - `pip show optix-cli` succeeds after installing from the repository;
     `pip show optix-tools` fails.
   - `optix --version` and `optix init --help` work, including
     `--optix-vendor`.
   - `check_optix_init` 13/13; documentation gates and site build pass.

## Allowed files

- `pyproject.toml`
- `docs/guide/project-scaffolding.md`
- `docs/zh-CN/guide/project-scaffolding.md`
- `docs/adr/0012-project-scaffolding-tool.md`
- `docs/development/requirements.md`
- `docs/development/traceability.md`
- `docs/development-log.md`
- `CHANGELOG.md`
- `.ai/task-cards/TC-030-optix-cli-distribution-name.md`
- `.ai/task-cards/INDEX.md`
- `.ai/sessions/SESSION-20261207-04.md`

## Actual changes / Deviations

- Renamed the distribution to `optix-cli`; module and command unchanged.
- Uninstalled `optix-tools` and installed `optix-cli` from the repository.
- No deviation from the design.
