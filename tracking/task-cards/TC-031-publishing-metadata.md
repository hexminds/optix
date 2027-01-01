---
card_id: TC-031
title: Prepare optix-cli publishing metadata and local artifacts
level: L2
status: Done
owner: maintainers
created: 2026-12-07
related_adr: [ADR-0012]
related_task: [P1 — Product work]
related_inv: [INV-05]
---

# TC-031 Prepare optix-cli publishing metadata and local artifacts

## Goal

Make `optix-cli` metadata complete enough for a PyPI upload and verify the
wheel and sdist locally. No upload happens in this task.

## Basis

- The maintainer registered a PyPI account and asked for the project side to
  be configured.
- `optix-cli` is free; `optix` is occupied by an unrelated optics library.
- The repository README describes the C library, not the CLI, so it is not a
  suitable PyPI long description.

## Design

1. **Change points**
   - `pyproject.toml`: readme, license, authors, keywords, classifiers, URLs,
     and a CLI-specific description.
   - `tools/README.md`: the PyPI-facing README for `optix-cli`.
   - CHANGELOG, task index, log, handoff.
2. **Approach**
   - Keep the module (`optix_cli`), command (`optix`), version (`0.1.0`), and
     `requires-python` (`>=3.7`) unchanged.
   - Point `readme` at `tools/README.md`; reference `LICENSE` through PEP 621.
   - Add classifiers for an alpha console build tool under MIT.
3. **Compatibility and impact**
   - Runtime behavior is unchanged.
   - The wheel and sdist are built into `dist/`, which is already gitignored.
   - Building uses `build` and `twine` in a local `.local/` virtual
     environment; neither becomes a runtime dependency.
4. **Rejected alternatives**
   - Root `README.md`: library-focused and would mislead CLI users.
   - No license metadata: PyPI would show an unknown license and the wheel
     could omit the notice.
   - Raising `requires-python` in this card: that is a separate compatibility
     decision, not publishing metadata.
5. **Verification**
   - `python -m build` produces one wheel and one sdist.
   - `python -m twine check dist/*` passes.
   - The wheel contains `optix_cli.py`, the console entry point, and the
     license text.
   - A clean venv installs the wheel and runs `optix --version`,
     `optix init --yes`, and `optix init --optix-vendor --yes`.
   - Documentation gates pass; nothing is uploaded.

## Allowed files

- `pyproject.toml`
- `tools/README.md`
- `CHANGELOG.md`
- `.ai/task-cards/TC-031-publishing-metadata.md`
- `.ai/task-cards/INDEX.md`
- `docs/development-log.md`
- `.ai/sessions/SESSION-20261207-04.md`

## Actual changes / Deviations

- Added `tools/README.md` as the PyPI long description.
- Added readme, SPDX `license = "MIT"`, `license-files`, authors, keywords,
  classifiers, and project URLs. Raised the build requirement to
  `setuptools>=77` for PEP 639 metadata and removed the legacy license
  classifier.
- Built `optix_cli-0.1.0-py3-none-any.whl` (10,936 bytes) and
  `optix_cli-0.1.0.tar.gz` (15,684 bytes); `twine check` passed both.
- The wheel contains `optix_cli.py`, `entry_points.txt`, and
  `dist-info/licenses/LICENSE`; the sdist contains `pyproject.toml`,
  `tools/optix_cli.py`, `tools/README.md`, and `LICENSE`.
- A clean venv installed the wheel; `optix --version`, FetchContent generation,
  and `--optix-vendor` generation all passed.
- No upload was performed. No deviation from the design.
