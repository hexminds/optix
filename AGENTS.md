---
title: AI Collaboration Contract
doc_id: AGENTS
version: 0.3
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: false
---

# AGENTS.md — AI Collaboration Contract

**This is the first mandatory document for any AI contributor entering this repository.** It holds only summaries and quick-reference tables; authoritative definitions live in the linked documents. When documents conflict, resolve by the order in §1.

**Single entry point, no vendor copies.** Every agent is expected to read this file: Codex, Cursor, Gemini CLI, and Claude Code v2.1.277 or later, which loads `AGENTS.md` natively when no `CLAUDE.md`, `.claude/CLAUDE.md`, or `CLAUDE.local.md` exists in the working directory or above it. Do not add `CLAUDE.md`, `.cursorrules`, or similar shims — a `CLAUDE.md` would take precedence and silently split the contract, and Claude-specific notes belong in this file or in user-level settings.

## 1. Priority order (highest to lowest on conflict)

```
docs/development/scope.md     (scope / principles / invariants)
  > docs/adr/ Accepted ADRs   (decisions and rationale)
  > docs/development/requirements.md (requirements and acceptance)
  > docs/development/architecture.md and companion design docs
  > docs/development/traceability.md (requirement-to-artifact links)
  > docs/plan/                (scope and acceptance per work package)
  > docs/process/             (process rules)
  > code and comments
  > this file (summary)
```

Engineering baseline documents use semantic kebab-case names without numeric prefixes; only ADRs keep `0001-…` numbering. The document map is [`docs/README.md`](docs/README.md). A change to any controlled document must go through [`docs/process/change-control.md`](docs/process/change-control.md). When layers disagree, follow §10 — **do not silently reconcile them**.

## 2. Before every task

1. Read this file, [`docs/development-status.md`](docs/development-status.md), and the newest handoff in `.ai/sessions/`.
2. Load only the documents required by the context matrix in [`docs/process/ai-workflow.md`](docs/process/ai-workflow.md) §3 (at most 6 files).
3. Restate the goal and the affected INV / ADR; ask about anything ambiguous instead of guessing.
4. Classify the change as L0–L3 (§5); mark L2/L3 as "ADR required".
5. **Write the design before creating the task card** (§2.1, [`docs/process/task-card.md`](docs/process/task-card.md)); for yellow-zone and above, do not write implementation code until the card is `status: Confirmed`.
6. Only change files on the card's whitelist; for correctness work, write a failing test first ([`docs/process/tdd-policy.md`](docs/process/tdd-policy.md)).
7. Run the verification appropriate to the change type (§2.2); handle failures per [`tdd-policy.md`](docs/process/tdd-policy.md) §8.
8. Check DoD ([`docs/process/definition-of-done.md`](docs/process/definition-of-done.md)), sync documents, write a handoff, and follow §9 for commits. When an ADR is accepted, write its four-element discussion and complete positive/negative code examples into `docs/development/tech-selection.md` in the same batch; at implementation close, backfill final diagnostics, boundary differences, and actual regression case paths (or record `N/A` with a reason for pure license/governance ADRs). Interaction follows the three tiers in [`docs/process/notification-protocol.md`](docs/process/notification-protocol.md).
9. Record a confirmed defect immediately in [`tracking/bug-log.md`](tracking/bug-log.md) (symptom / root cause / fix / verification / lesson); the handoff records only the bug ID.

### 2.1 Design must be fixed before coding (hard constraint)

**No implementation code for a change whose "Design" section is not written into the task card.** This is the concrete form of the six DoR conditions in [`docs/process/definition-of-ready.md`](docs/process/definition-of-ready.md) and the most commonly skipped rule in this project: skipping the design usually does not produce wrong code, it produces the wrong change (patching a symptom instead of a contract, changing an implementation instead of a specification).

A design must state all five items; missing any one means there is no design:

1. **Change points and files**: one sentence per file describing what changes.
2. **Approach**: data structures / API / parsing path / ownership and allocator choice; which module is reused and which layer is extended.
3. **Compatibility and impact**: does it touch a public header, CLI contract, help or diagnostic text, ABI, or generated documentation? Which existing tests and docs are affected?
4. **Rejected alternatives and why**: at least one. A design with no alternative is not a design.
5. **Verification**: test names plus the source of the expected value (public spec, documented behavior, platform reference, or explicit manual derivation).

L2/L3 work requires an `Accepted` ADR first; the card records only the implementation approach. If implementation diverges from the design, **fix the design first** and note it under "Deviations" at the end of the card — never backfill the design to match the code.

### 2.2 Verification matrix quick reference (build/test commands in `docs/development/operations.md` §Test; this table is authoritative for change types)

| Change type | Required verification besides building |
| --- | --- |
| Docs/comments only (no generated files or tests) | Relevant doc checks; no rebuild or full CTest |
| Core parser / validator / formatter / allocator code | Failing test first + module test + full Debug and Release CTest |
| Public header / exported API | Header-vs-implementation consistency test + API docs sync + C/C++ consumer compile |
| CLI-visible behavior (help, error text, exit status) | Success and failure Golden output + stdout/stderr/exit-code contract test + docs sync |
| CTest registration changes | Update `tests/CMakeLists.txt` and re-run the full CTest set |
| Build files / cross-platform settings | Configure and build on each supported generator/compiler available locally; no new warnings |

Changing tests, generated files, configuration, or code means the change is no longer "docs only".

### 2.3 Local environment notes (optional, never version-controlled)

Compiler, CMake and shell-initialisation paths differ per machine, so they are **not** stored in this repository. If a note exists locally it is at `.local/environment.md` (gitignored, tool-agnostic path — any agent can read it). It describes **one machine only** and never overrides `README.md`, `CONTRIBUTING.md`, or [`docs/development/operations.md`](docs/development/operations.md).

- Before running a build: if `.local/environment.md` exists, read it for the toolchain path and the shell initialisation command; if it does not exist, use the portable commands in `docs/development/operations.md`.
- Do not copy its contents into tracked documents. Never infer that the note's compiler or IDE version is a project requirement.

### 2.4 Working language: English code, bilingual user docs

**Code, governance documents, and repository metadata are English only.** Across the Hexminds native stack (`matum`, `tatum`, `atalanta`, `optix`), all new documents default to English as the single source of truth; historical archives remain untouched, and Simplified Chinese mirrors live at the same relative path under `docs/zh-Hans/` (plus a concise `README.zh-Hans.md` entry mirror at the root). [`CONTRIBUTING.md`](CONTRIBUTING.md) → "Language" holds the full rule and takes precedence over this summary.

- Code, comments, diagnostic strings, commit messages, and everything under `docs/process/`, `docs/plan/`, `docs/adr/`, `docs/development/`, `.ai/` stay English. Never add prose in another language there, even when the user writes to you in Chinese: reply in their language, write the artifact in English.
- Every English user page needs its Chinese counterpart updated in the same change; keep code blocks, identifiers, flags, and paths byte-identical.
- The locale prefix is `zh-Hans`, never bare `zh`, so a `zh-Hant` locale can be added later without renaming URLs.
- Non-ASCII in English files is acceptable only as *data* — a UTF-8 fixture or a Unicode example. Gitignored local notes (`.local/`, `.workbuddy/`) may use any language.

## 3. Hard constraints summary (full text in `docs/development/scope.md`)

| ID | One-line statement |
| --- | --- |
| INV-01 | Specification, implementation, and tests describe the same behavior consistently. |
| INV-02 | Generated artifacts are never hand-edited; only re-generated and checked. |
| INV-03 | The public API is defined by the installed headers and user documentation, not by incidental implementation details. |
| INV-04 | Option names, help text, diagnostic text, and exit codes are a public contract. |
| INV-05 | The library depends only on the C standard library; build scripts depend only on CMake, and helper scripts only on the Python 3 standard library. |
| INV-06 | Every diagnostic has a stable error code and a documented category. |
| INV-07 | The library compiles as C99 or later and as C++20, and behaves identically on Windows, Linux, and macOS. |
| INV-08 | No new runtime dependency is introduced without an L2 decision. |

The following have the same force as INVs even though their sources are distributed:

- **Generated artifacts**: VitePress output (`docs/.vitepress/dist/`, `docs/.vitepress/cache/`), build trees (`build*/`, `out/`), and any future generated document must not be committed or hand-edited.
- **Configuration**: changing a default, an environment-variable name, or a config-file key means updating the built-in default, resolution logic (CLI > environment > config file > default), user documentation under `docs/guide/`, and tests together.
- **Diagnostics**: user-visible messages and formats are an interface; changing them requires updating Golden output and documentation in the same change.

## 4. Permission levels

| Level | May do autonomously | Requires prior confirmation |
| --- | --- | --- |
| 🟢 Green | Run checks, add tests, reword docs, formatting, read code and docs | — |
| 🟡 Yellow | Implement inside an approved task group, internal refactors, doc drafts | Task card approved first; changes to task-group scope or acceptance criteria |
| 🔴 Red | Draft a proposal only | Changing this file's red lines, changing language-visible behavior, changing public API/CLI contract, changing the verification matrix, deleting documents, changing generated-artifact contracts, Git history operations |

If unsure, treat the change as one level higher. Red-zone actions always require confirmation, even if they appear in an approved plan.

## 5. Change-level quick reference (full trigger list in `docs/process/change-control.md` §1)

| Level | Trigger | ADR |
| --- | --- | --- |
| L0 | Bug fix matching an existing definition, comment, formatting, added test, doc wording | No |
| L1 | Internal implementation detail, local refactor with no contract change, reordering planned tasks | No (task card is enough) |
| L2 | Language-visible behavior, public API/CLI contract, new exported symbol, new build option, verification-matrix change | **Required** |
| L3 | This file's red lines, architecture invariants, project scope and non-goals, documentation framework itself | **Required + maintainer approval** |

If unsure, treat the change as one level higher. Level decides "ADR and task card or not"; §2.2 decides "which verification to run".

## 6. Single source of truth

| Fact | Authoritative location |
| --- | --- |
| Scope / principles / invariants | [`docs/development/scope.md`](docs/development/scope.md) (full INV-01–08) |
| Terminology | [`docs/development/glossary.md`](docs/development/glossary.md) |
| Requirements and acceptance | [`docs/development/requirements.md`](docs/development/requirements.md) |
| Decision rationale | `docs/adr/*` (only `Accepted` is binding) |
| Layering, module ownership, public API | [`docs/development/architecture.md`](docs/development/architecture.md) and the installed headers |
| Build commands, environment constraints, cross-platform rules | [`docs/development/operations.md`](docs/development/operations.md) |
| Verification matrix | §2.2 of this file; build/test commands in `docs/development/operations.md` §Test |
| Technology choices | [`docs/development/tech-selection.md`](docs/development/tech-selection.md) |
| Coverage of requirements | [`docs/development/traceability.md`](docs/development/traceability.md) |
| Security posture | [`docs/development/security.md`](docs/development/security.md) |
| Document map and reading order | [`docs/README.md`](docs/README.md) |
| Current state | [`docs/development-status.md`](docs/development-status.md) |
| Historical facts | [`tracking/development-log.md`](tracking/development-log.md) (append-only) |
| Task authorization and design | `tracking/task-cards/*` |
| Defects | [`tracking/bug-log.md`](tracking/bug-log.md) |

Runtime numbers (test counts, check counts) are maintained only in `docs/development-status.md` and must come from actual commands, never from memory.

## 7. Terminology red lines

Use the terms in [`docs/development/glossary.md`](docs/development/glossary.md). Common mistakes: calling a *public contract* a "convention", calling a *diagnostic* an "error string", calling a *Golden file* a "reference", calling a *generated artifact* an "auto file". A new term requires a glossary entry first (L2, ADR required).

## 8. Absolute prohibitions

- Implementing code in yellow/red zone without a task card or without a design; changing files outside the card whitelist.
- Asserting a feature exists or is complete without reading code, docs, and tests.
- Updating Golden files, weakening assertions, deleting tests, or skipping tests to make a run pass; fabricating test records or results.
- Hand-editing generated artifacts instead of re-generating them and running the corresponding check.
- Introducing dependencies on the "not planned" list; treating an external tool's behavior as this project's specification.
- Disabling warnings or lowering warning levels to hide problems; bypassing functionality to pass a test.
- Overwriting uncommitted user changes; making unrelated changes or refactors.
- Committing, pushing, or performing destructive Git operations without §9 authorization.
- Leaving open issues only in conversation instead of recording them in status / log.
- Bumping a document version twice before committing, or using `--no-verify` to bypass the hook.
- Marking an ADR `Accepted` without authorization, or deleting any controlled document.
- Skipping a handoff record, or writing one without a card reference.

## 9. Commit convention

```
<type>(<scope>): <anchor> <description>
```

`type`: `feat | fix | perf | refactor | test | docs | build | ci | chore | style | revert`.
`scope`: `parser | options | validators | format | alloc | cli | docs | build | tests`.
`anchor` (a `TC-x`, `ADR-x`, `INV-xx`, or version change) is mandatory for traceability.
Body: blank line, then bullets describing what changed and how it was verified.

**Commit authorization** comes only from an explicit user request in that turn, or from a plan the user approved that explicitly states "one commit per batch". Without authorization, do not commit. No hook bypass (`--no-verify`).

Before committing, the local `.githooks/pre-commit` must pass. It is a local setting: run `git config core.hooksPath .githooks` once after cloning. Controlled documents are version-bumped before commit, at most one `+0.1` bump per document per commit ([`docs/process/document-versioning.md`](docs/process/document-versioning.md)).

## 10. When you find an inconsistency

1. Stop implementation.
2. Record a "Deviation" entry in the current handoff (`.ai/sessions/`); if a task card exists, record it in the card's "Actual changes / Deviations" section too.
3. Name the two conflicting sources, the priority you applied, and a suggested action (new ADR / fix document / revert code).
4. Wait for a human decision. **Do not pick one side and edit the other to make things look consistent.**
