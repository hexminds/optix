---
doc_id: TC-046
version: 0.2
status: Done
level: L2
created: 2027-01-01T23:05:00+08:00
related_inv: [INV-01]
related_adr: [ADR-0015, ADR-0016]
related_docs: docs/.vitepress/config.ts
technology_sync: N/A: documentation content only, no tooling change
adr_status: ADR required — Covered by ADR-0015 (module removal); this card only propagates the documentation
---

# TC-046 — Sync VitePress user docs with ADR-0015

## Design

1. **Change points and files**:
   - Delete pages (EN `docs/<area>/` + zh mirror `docs/zh-Hans/<area>/`, locale parity preserved) for removed modules:
     - `guide/`: batch, color, config-files, json, lazy, manpage, plugin, shell-completion, thread, validators (10 pages).
     - `api/`: batch, color, completion, config, json, lazy, manpage, plugin, thread, validator-extra, validators (11 pages).
     - `examples/`: cpp (1 page; the C++ wrapper was removed and no `cpp_basic` example exists).
   - `docs/.vitepress/config.ts`: drop the deleted pages from sidebar/section lists.
   - Fix stale mentions in kept pages: `guide/{argparse-comparison,installation,internals,performance,usage-guide,custom-allocators}`, `api/{memory,overview}` — remove xmake/Conan/vcpkg/Meson references and pointers to removed modules; keep the "each thread uses its own parser" pattern in `guide/advanced.md` (it documents a valid usage pattern, not the removed module).
   - `docs/development-status.md`, `tracking/development-log.md`, session handoff, task card.

2. **Approach**: the VitePress user docs still describe the pre-ADR-0015 feature set (removed modules and build mirrors). Delete the pages whose entire subject is a removed module/header, verified against the current public surface (14 headers in `include/optix/`; no validator/batch/color/complete/config/json/lazy/manpage/plugin/thread/cpp headers; `optix_memory.h` retained so `guide/memory` and `guide/custom-allocators` stay). Then repair residual references so `check_docs.py` link/reference gates and the site build stay green.

3. **Compatibility and impact**: user-facing documentation only; no code, CLI, ABI, or diagnostic change. Locale parity (both locales deleted together), ADR index coverage, and link integrity are enforced by `check_docs.py`. `docs/.vitepress/config.ts` and the site build are exercised by the remote `Deploy Docs` workflow. Root README links use `https://hexminds.github.io/optix/...` URLs; rows pointing at deleted pages are corrected.

4. **Rejected alternatives**:
   - *Rewrite the removed-module pages as "planned features" placeholders* — rejected: INV-01 forbids publishing unimplemented capability as existing content; empty stubs would be noise.
   - *Keep `api/validators.md` describing built-in type validation* — rejected: its content documents the removed custom-validator public API (`optix_validator.h`); built-in type validation belongs to `guide/types.md` and the parser reference, which remain.
   - *Delete only English pages and leave zh mirrors* — rejected: violates the locale-parity gate.

5. **Verification**: `python tools/verify.py` 12/12; `python tools/check_docs.py` link/reference coverage clean after deletions; VitePress build exercised remotely by `Deploy Docs` on push (observed green). Manual grep sweep: no `xmake|conan|vcpkg|meson|optix.hpp|optix_validator.h` or removed-module header references remain under `docs/guide/`, `docs/api/`, `docs/examples/` (excluding `zh-Hans` mirrors handled symmetrically).

## Deviations

- The deletion list grew beyond the card's initial 44 pages: env-var and config-file support turned out to be removed entirely from the parser (`optix_set_env_prefix`, `optix_option_set_env`, `optix_load_config` absent from `src/` and headers), so `guide/env-vars`, `examples/env-config`, usage-guide §14, and their zh mirrors were deleted as well (52 pages total).
- VitePress dead-link checking found 6 `./validators` links in `guide/{actions,positional,types}` (EN+zh) that `check_docs.py` did not flag; removed during the batch.
- Section-cut boundaries left a stray 23-line C++ chunk (EN) and 22 stray lines (zh) inside usage-guide; removed manually together with the zh TOC sub-entry for "full-name-only completion".

## Completion

- **Completed**: 2027-01-01. Local `npx vitepress build` green; `check_docs.py` ok; `verify.py` 12/12. After the push of `bda6b80`, remote CI run `53157139528` (CI) and run `53157139501` (Deploy Docs) both completed green.
