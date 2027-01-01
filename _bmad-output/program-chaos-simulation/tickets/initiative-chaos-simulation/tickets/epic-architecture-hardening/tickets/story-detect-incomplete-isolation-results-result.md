---
title: 'Detect incomplete isolation results'
type: feature
ticket: '1'
created: '2026-12-31'
status: done
baseline_revision: '0f0e8683a2d921ecee38460103a8126a4bb798b6'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - _bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - TESTING.md
  - tests/architecture/inventory.md
warnings: []
deferred: []
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-12, INV-1, INV-2, INV-3, INV-4, INV-5

**Problem:** The isolation matrix passes a row from registered suite names and the CTest exit code alone, so skipped, disabled, missing, duplicate or failed cases can be reported as passed (audit finding 2).

**Approach:** Capture CTest JUnit XML per row and verify each expected suite has exactly one passing outcome, failing rows with row-and-case diagnostics; add positive and negative guard fixtures including the audited `SKIP_RETURN_CODE 0` false pass, preserving all five active rows and existing staging checks.

## Boundaries & Constraints

**Always:** INV-1–INV-5 existing simulation and viewer behavior unchanged. Preserve each row's dependency closure, exact registered rosters, test-off builds, environment isolation, Qt-free checks and failure propagation. A clean row reports its verified passing count; missing, skipped, disabled, duplicate, failed, unexpected, malformed or unreadable outcomes fail the row even when CTest exits 0, with a diagnostic naming the row and case.

**Never:** Do not weaken or remove existing matrix checks, rows or guard fixtures; do not edit `isolation-matrix.json` rows or policy unless a real defect requires it; do not touch `src/**`, module tests, `AGENTS.md`, `TESTING.md`, `REVIEW.md`, ticket files or other tickets; do not mark the ticket done; do not run the full desktop suite (orchestrator-owned).

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01 | MISSING_RESULT | Expected suite absent from JUnit outcomes | Row fails naming row and case | Missing outcome diagnostic |
| REQ-02 | SKIPPED | JUnit `<skipped>` / notrun outcome | Row fails naming row and case | Skipped outcome diagnostic |
| REQ-02 | DISABLED | JUnit `status="disabled"` outcome | Row fails naming row and case | Disabled outcome diagnostic |
| REQ-03 | DUPLICATE | Same case has multiple outcomes | Row fails naming row and case | Duplicate outcome diagnostic |
| REQ-04 | ALL_PASS_ONCE | Every expected suite passes exactly once | `PASS` line reports verified passing count | No error expected |
| REQ-12 | AUDIT_FALSE_PASS | Passing case with `SKIP_RETURN_CODE 0`; CTest exits 0 | Negative fixture proves the row fails | Names row and skipped case |
| REQ-01–04 | FAILED_OR_MALFORMED | Failed case; missing, invalid or unreadable JUnit XML | Row fails; exit 0 and roster alone cannot pass | Diagnostic names row and case/result |

</intent-contract>

## Code Map

- `tests/architecture/isolation_matrix.py` -- `run_row` (lines 157–215) checks rosters and the CTest exit code only; add a JUnit outcome validation helper and `ctest --output-junit` capture. Keep staging, dependency closure, Qt-free, test-off and environment logic intact.
- `tests/architecture/test_guards.py` -- `test_isolation_matrix_fixture` (line 1838), `test_isolation_matrix_cli_fixtures` (line 2014) and the case registration near line 2978 show temp-project CMake/allowlist fixture patterns; add new positive/negative cases there.
- `tests/architecture/isolation-matrix.json` -- read-only reference for the five active rows, their expected `suites`, closures and environment rules.
- `tests/architecture/scopes/` -- trusted scope record pattern; record code, test, scope, result, deferred-work and operator bookkeeping paths before implementation.

## Tasks & Acceptance

**Execution:**
- [x] `tests/architecture/isolation_matrix.py` -- run per-row CTest with `--output-junit` to a temp file, parse with `xml.etree.ElementTree` failing closed on missing/unreadable/invalid XML, require every expected suite to appear exactly once with `status="run"` and no `<failure>`, `<error>` or `<skipped>`, reject missing, duplicate, skipped, disabled, failed, unexpected and malformed outcomes with row-and-case diagnostics, keep exit-code/roster checks, and report the verified passing count -- closes audit finding 2.
- [x] `tests/architecture/test_guards.py` -- add a positive fixture asserting the verified passing count and negative fixtures for the audited `SKIP_RETURN_CODE 0` false pass, disabled, failed, missing, duplicate and malformed/unreadable JUnit results, asserting row failure and row-and-case diagnostics; register the fixtures in the runner -- REQ-12 regression evidence.
- [x] `tests/architecture/scopes/16-1-detect-incomplete-isolation-results.json` -- create the trusted scope record enumerating all code, test, scope, result, deferred-work and operator bookkeeping paths with owner, base, notes and the 2026-12-31 refined-story approval (no pending approval state) -- required before implementation.
- [x] `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-architecture-hardening/tickets/story-detect-incomplete-isolation-results-result.md` -- record implementation notes, final five-row per-case outcome evidence, verification results and Auto Run Result -- evidence retention.

**Acceptance Criteria:**
- REQ-04: WHEN all expected isolation cases pass exactly once, the matrix shall report the verified passing case count in the row `PASS` output.
- REQ-01, REQ-02, REQ-03, REQ-12: WHEN an expected outcome is missing, skipped, disabled, duplicated, failed, malformed or unreadable, the matrix shall fail the row with a diagnostic naming the row and case.
- REQ-12: WHEN the audited `SKIP_RETURN_CODE 0` fixture runs, the guard fixture suite shall confirm the row fails instead of reporting a false pass.
- INV-1–INV-5: The five active isolation rows shall continue to pass on the final candidate without changing simulation or viewer behavior.

## Implementation Notes

- `tests/architecture/isolation_matrix.py`: each row now runs CTest with `--output-junit` into a temp file; `validate_junit_outcomes` parses all `<testcase>` elements fail-closed and rejects missing, duplicate, skipped/notrun, disabled, failed/error, unexpected, unknown-status and malformed/unreadable outcomes with row-and-case diagnostics. Existing roster, exit-code, staging, closure, Qt-free, test-off and environment checks remain.
- `registered_tests` strips CTest's `(Disabled)` suffix from `-N` listings so a disabled registered suite reaches JUnit validation and reports the disabled-case diagnostic instead of an earlier roster mismatch.
- `tests/architecture/test_guards.py`: added positive multi-suite JUnit outcome fixture, direct negative fixtures for missing/skipped/disabled/failed/error/duplicate/unexpected/unknown-status/malformed/unreadable results, and end-to-end row fixtures for the audited `SKIP_RETURN_CODE 0` false pass plus disabled and failed cases; active CLI fixture now asserts the verified passing count.
- Trusted scope record created as `tests/architecture/scopes/16-1-detect-incomplete-isolation-results.json` with Integration owner, baseline `0f0e8683a2d921ecee38460103a8126a4bb798b6`, result/deferred-work/operator bookkeeping paths and the 2026-12-31 refined-story approval.
- Config schema and the five active isolation rows are unchanged.
- Verification at clean committed candidate `12d2379196893f2bbb53351e5b7c2c8036151f62`: `python3 tests/architecture/test_guards.py --root .` 135 passed, 0 failed; `tests/architecture/run-isolation-matrix.sh` all five rows passed product-only build clean with verified per-case counts (7+3+4+1+9 = 24 cases: `simulation-qt-free`, `interaction-qt-free`, `tools-qt-free`, `source-interaction-qt-free`, `gui-without-tools`); `tests/architecture/run-local-verification.sh tests/architecture/scopes/16-1-detect-incomplete-isolation-results.json` printed `LOCAL VERIFICATION PASSED`; Qt-free selector 16/16 passed; implementation subagent reported `run-integration-check.sh ... 12d2379196893f2bbb53351e5b7c2c8036151f62` passed in a detached worktree (`INTEGRATION CHECK PASSED`).
- Review finding patched in `e7f9d61336ce21959b9a2d0fa9a5319f62c577d9`: `validate_junit_outcomes` now rejects duplicate names in the expected `suites` list with a `<row>: <case>: duplicate expected suite` diagnostic, and the JUnit outcome fixture covers a duplicate expected-suite list. Post-patch verification at `e7f9d61336ce21959b9a2d0fa9a5319f62c577d9`: `python3 tests/architecture/test_guards.py --root .` 135 passed, 0 failed; `tests/architecture/run-isolation-matrix.sh` passed all five rows (7+3+4+1+9 = 24 verified cases); `tests/architecture/run-local-verification.sh tests/architecture/scopes/16-1-detect-incomplete-isolation-results.json` printed `LOCAL VERIFICATION PASSED`; Qt-free selector 16/16 passed. Matrix test audit: every I/O matrix row is covered by the new JUnit outcome and end-to-end row fixtures, which ran and passed.
- Full desktop suite is orchestration-owned and not run by this dev session; the orchestrator verify log/journal owns that single run.

## Plan Change Log

## Review Triage Log

### 2027-01-01 — Review pass
- verdicts: 1 findings — high 0, medium 1, low 0, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` `validate_junit_outcomes` accepts duplicate names in `expected_suites` and returns `len(expected_suites)`, so `["fixture-suite", "fixture-suite"]` reports 2 verified cases from one passing outcome — reproduced with a synthetic JUnit file; patched in `e7f9d61` by rejecting duplicate expected suite names with a row-and-case diagnostic and adding a regression fixture.

### 2027-01-01 — Review pass
- verdicts: 0 findings — high 0, medium 0, low 0, false 0, maybe-false 0
- findings: none (follow-up Quick lens on the `built` plan; no findings reported).

## Design Notes

- CTest 3.28 JUnit models a pass as `status="run"` with no child verdict, a skip as `status="notrun"` plus `<skipped>`, a disabled case as `status="disabled"`, and a failure as `status="fail"` plus `<failure>`. Fail closed on unknown status values and collect every `<testcase>` across testsuites so duplicate names are detected before pass/fail decisions.
- An expected suite absent from the JUnit outcomes is missing even when the pre-run roster matched; an outcome not in the expected suites is unexpected and also fails the row. Report conditions such as `<row>: <case>: missing outcome`, `skipped outcome`, `disabled outcome`, `duplicate outcome`, `failed outcome`, or a row-level malformed/unreadable result diagnostic.
- Keep the configuration schema unchanged: expected cases remain `row["suites"]`. Parse failures or missing JUnit output must fail the row even if CTest returned 0.
- CTest `-N` lists a disabled registered suite with a trailing ` (Disabled)` suffix; normalize that suffix when reading the roster so the disabled case reaches JUnit outcome validation and gets the case-level diagnostic rather than an earlier unexpected-registration error.

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` -- expected: all live checks and guard fixtures pass, including the new positive and negative isolation-outcome fixtures.
- `tests/architecture/run-isolation-matrix.sh` -- expected: all five active rows pass product-only build clean with verified per-case passing counts.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: Qt-free iteration selector passes with the updated guard suite.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/16-1-detect-incomplete-isolation-results.json` and `tests/architecture/run-integration-check.sh tests/architecture/scopes/16-1-detect-incomplete-isolation-results.json` -- expected: `LOCAL VERIFICATION PASSED` and `INTEGRATION CHECK PASSED` on the clean committed candidate.
- Full desktop suite (`ctest --test-dir build/space-view --output-on-failure`) is orchestration-owned and not run by this dev session; cite the orchestrator verify log in the result receipt.

## Auto Run Result

Status: built

- Summary: Follow-up review pass on the built story 16.1 plan. The Quick lens inspected the unified diff since baseline `0f0e8683a2d921ecee38460103a8126a4bb798b6` against the plan intent and acceptance criteria and reported no findings. No code changes were made in this pass; the reviewed implementation remains the verified candidate at `e7f9d61336ce21959b9a2d0fa9a5319f62c577d9`.
- Files changed:
  - `tests/architecture/isolation_matrix.py` — row-level CTest JUnit outcome validation with fail-closed row-and-case diagnostics and verified passing count.
  - `tests/architecture/test_guards.py` — positive and negative isolation-outcome fixtures, including the audited `SKIP_RETURN_CODE 0` false pass.
  - `tests/architecture/scopes/16-1-detect-incomplete-isolation-results.json` — trusted scope record with approved story paths.
  - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-architecture-hardening/tickets/story-detect-incomplete-isolation-results-result.md` — story result, verification evidence and follow-up review record.
- Review findings breakdown: 0 findings in this pass — 0 patches applied, 0 deferred, 0 rejected.
- Follow-up review recommendation: false (follow-up pass with no patches; no unverified risk to name).
- Verification performed: inspection-only follow-up Quick review on the diff since `0f0e8683a2d921ecee38460103a8126a4bb798b6`, including untracked files; 0 findings. Code state unchanged since the prior verified candidate `e7f9d61`, where `python3 tests/architecture/test_guards.py --root .` reported 135 passed, 0 failed; `tests/architecture/run-isolation-matrix.sh` passed all five rows with 24 verified cases (7+3+4+1+9); `tests/architecture/run-local-verification.sh tests/architecture/scopes/16-1-detect-incomplete-isolation-results.json` printed `LOCAL VERIFICATION PASSED`; Qt-free selector 16/16 passed. Full desktop suite is orchestration-owned and not run by this dev session; the orchestrator verify log/journal owns that single run.
- Residual risks: full desktop gate remains orchestration-owned; no other known residual risks from this review pass.

