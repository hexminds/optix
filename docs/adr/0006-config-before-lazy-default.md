---
title: Rank a configuration value above a lazy default
adr_id: ADR-0006
version: 0.1
status: Accepted
owner: maintainers
last_reviewed: 2026-12-06
source_of_truth: true
---

# ADR-0006 Rank a configuration value above a lazy default

## Context

`apply_defaults()` (`src/optix_parser.c:651`) resolves an unset destination through three sources in a fixed order: the string already recorded on the result by `optix_load_env()` (`src/optix_config.c:39`), then `lazy_default_fn`, then `default_value`. `optix_load_config()` (`src/optix_config.c:158-166`) does not have a slot of its own: it frees `opt->default_value` and writes the file's value there. Config and the author's declared default therefore share one field, and the chain reads config as if it were the *lowest* source — below a value computed by code.

Measured on 2026-12-06 with a probe built from the current tree (`build/probe-q3/probe.exe`), one option `-o/--out`, config file `out = from-config`, declared default `from-declared`, lazy default `from-lazy`:

| Declared | Config | Lazy | Result |
| --- | --- | --- | --- |
| `from-declared` | `from-config` | `from-lazy` | `from-lazy` |
| `from-declared` | `from-config` | absent | `from-config` |

The second row is the tell: config *does* reach the result, so the value is not lost — it only loses to anything the code computes. The failure has no diagnostic, because a lazy default winning is not an error condition today.

The user documentation does not decide the question either. `docs/api/config.md` §Precedence Order lists command line > environment > config file and calls config "lowest", without mentioning defaults at all; `docs/api/lazy.md` §Behavior says lazy defaults take precedence over static defaults, without mentioning config. `docs/development/input-contract.md` §5 records the gap as open question Q-3 and forbids settling it by implementation accident.

The sources answer to different owners: a token is typed for one invocation, an environment variable belongs to the deployment, a config file belongs to the project or the user's persisted settings, a declared default belongs to the library author, and a lazy default is what the code can compute when nothing else is known. A value the operator wrote down and saved ought to outrank one the program derived. Click, the closest Python analogue, resolves a `default_map` (its config slot) before callable defaults for the same reason; git and nginx likewise apply configured values over compiled defaults and let the command line override both.

## Decision

A configuration-file value is stored in a dedicated per-option slot and outranks a lazy default and a declared default, while remaining below the environment.

## Consequences

- The effective order becomes: token > environment > config file > lazy default > declared default. `apply_defaults()` reads four sources instead of three, and `optix_load_config()` no longer touches `default_value`.
- `optix_load_config()` stops destroying the author's declared default. Help, man page, and `--json` continue to report the declared default after a config load instead of reporting whatever the file said; no golden file exercises a config-loaded parser today, so no expected output moves.
- Repeated `optix_load_config()` calls keep last-file-wins per key, as before: the slot is replaced, not appended.
- Cost is one owned string per configured option: it is allocated by the parser's allocator and freed with the option. Options created by `optix_add_options_batch()` start with the slot empty.
- No public header, symbol, error code, or exported struct changes; `struct optix_option` is defined only in `src/optix_internal.h`.
- Documents that must state the new rank: `docs/development/input-contract.md` §2 rows 6 and 9, §3, and §5 Q-3; `docs/api/config.md` and `docs/api/lazy.md` with their `zh-CN` mirrors; `docs/guide/config-files.md` and `docs/guide/lazy.md` with their mirrors; `CHANGELOG.md`.

## Alternatives considered

- **Swap the order of `lazy_default_fn` and `default_value`.** Rejected: it makes a lazy default dead whenever a declared default exists, contradicting `docs/api/lazy.md` and FR-015, and it still cannot tell a config value apart from a declared default, so the two would rank identically.
- **Keep the current order and document it.** Rejected: it makes the only source the operator can write down and persist the weakest of the three, so a value computed by the program silently overrides an explicit configuration file, and the documentation would bless a precedence no comparable CLI uses.
- **Treat config plus lazy as a conflict and diagnose it.** Rejected: the combination is ordinary — an operator sets a path in the file while the library computes a platform fallback — so erroring would break working configurations and force callers to abandon one of the two features to keep the other.
- **Let `optix_load_config()` write both slots.** Rejected: it destroys the declared default that help, the man page, and JSON report, and preserves the silent override that caused the defect.

## Verification

- TC-016 implements the rule: `src/optix_internal.h` gains `config_value`, `src/optix_config.c` writes it, and `src/optix_parser.c` orders the four sources in one helper used by both the option and positional loops.
- `tests/test_config_precedence.c` covers every combination that can occur: token over environment; environment over config; config over lazy; lazy over declared; declared alone; config without a lazy default; two config loads with the last file winning; and a config key that matches no destination staying inert.
- `tests/check_docs.py`, `tests/doc_version.py --check`, the context-budget gate, and full Debug and Release CTest must stay green.

## Status history

- 2026-12-06T20:18:39+08:00: Proposed and accepted on the maintainer's explicit instruction to implement the recommended option of the Q-3 comparison, after the measurement above and the statement of Q-3 as an open question in `docs/development/input-contract.md` §5.
