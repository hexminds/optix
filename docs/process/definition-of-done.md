---
title: Definition of Done (DoD)
doc_id: PROC-DOD
version: 0.3
status: Accepted
owner: maintainers
last_reviewed: 2027-01-01
source_of_truth: true
---

# Definition of Done (DoD)

> This file is the **single source of completion criteria**; `AGENTS.md` §2 keeps only the quick reference. It splits "all satisfied" into a checklist that can be ticked and pointed at concrete commands, and lists the most common fake-completion patterns.

## 1. Three levels of DoD

| Level | Applies to | Decided by |
| --- | --- | --- |
| Task | One task card / one test batch | Executor self-check |
| Batch | One commit's worth of changes | Executor self-check + gates |
| Stage | One work package in `docs/plan/roadmap.md` | User acceptance + status rewrite |

## 2. Task-level checklist

- [ ] Change is complete; `git diff` contains nothing unrelated to the task.
- [ ] Verification required by the corresponding row of `AGENTS.md` §2.2 was run (not just "ctest was run").
- [ ] New or changed behavior has a test; a bug fix has a case that reproduces the original problem.
- [ ] No new compiler warnings (compare the warning count with the baseline).
- [ ] Generated artifacts were re-generated and the corresponding `--check` was run where applicable.
- [ ] Docs are synced: user docs, `docs/development-status.md`, `tracking/development-log.md`.
- [ ] Open issues are written into the status "Open items" table, not left only in conversation.
- [ ] `tech_selection_sync` is satisfied: ADR acceptance writes the four elements and complete positive/negative examples into `docs/development/tech-selection.md` in the same batch; implementation close backfills final diagnostics and regression case paths (or `N/A` with a reason for pure license/governance ADRs).

## 3. Batch-level checklist (before commit)

```sh
# 1. Docs and gate self-tests (or run: python tools/verify.py --docs-only)
python tools/check_docs.py --selftest
python tools/check_docs.py
python tools/doc_version.py --selftest
python tools/doc_version.py --check
python tools/check_copyright.py --selftest
python tools/check_copyright.py
python tools/check_commit_msg.py --selftest
python tools/gen_ai_index.py --check
python tools/check_context_budget.py --selftest
python tools/check_context_budget.py
python tools/check_context_budget.py --boot

# 2. Whitespace and line endings
git diff --check
```

Build and tests (when code or build files changed):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DOPTIX_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

- [ ] Debug and Release CTest suites are both green when the change affects code, and case counts match the baseline in `docs/development-status.md`.
- [ ] Build logs have zero new warnings.
- [ ] Commit message has a `type(scope):` prefix and an anchor.

## 4. Stage-level checklist

- [ ] Acceptance criteria of the work package in `docs/plan/roadmap.md` each have measured evidence.
- [ ] `docs/development-status.md` is rewritten as a whole, not appended to; key numbers come from actual commands.
- [ ] User acceptance is recorded; failed items return to "Open items" rather than being marked done.

## 5. Six fake completions

1. **Only related tests were run.** The matrix requires full Debug/Release CTest unless the change is genuinely docs-only.
2. **Only one configuration was run.** Release has its own `NDEBUG` path; Debug green does not imply Release green.
3. **Generated artifacts edited but not re-generated.** The next generation will overwrite the edit and `--check` will fail.
4. **Expected values changed to make tests pass.** Forbidden by [`tdd-policy.md`](tdd-policy.md) §8; fix the implementation or record a known deviation.
5. **Docs say "implemented" but there is no test or Golden.** This is the easiest to miss because tests may still be green.
6. **Open issues left in conversation.** The next session cannot read them; they effectively disappear (`AGENTS.md` §8).

## 6. Closing the loop with DoR

DoR item 4 fixes the verification method before start; this file §2 uses the same method at close. Both point to the same commands so "planned verification" and "executed verification" cannot diverge.

## 7. Test result report format

After every code change (a docs-only change uses the same format, with "Test results" reporting the relevant doc checks), report:

- Changes: the problem solved or feature implemented.
- Scope: modules and files involved.
- Added tests: cases added or modified.
- Commands: commands actually executed.
- Results: pass count, fail count, and relevant details.
- Open issues: unresolved problems or verification not performed.

Never fabricate test execution records or results. The numbers in the report, the card's "Actual changes / Deviations", and the handoff must agree.
