---
title: 'Remove legacy GUI root-source staging from the isolation matrix'
type: chore
ticket: ''
created: '2026-12-31'
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
status: built
baseline_revision: 'bae7a576806d96c6077db2f66bdd6bd9e4c25d3b'
route: oneshot
route_source: auto
risk: low
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context: []
warnings: []
deferred: []
---

<intent-contract>

## Intent

**Problem:** `stage_project()` in `tests/architecture/isolation_matrix.py` still carries a pre-M1 GUI loop that copies every root-level `src/*.cpp`, `src/*.h` and `src/*.toml` under a stale comment. After the M1 relocation only `src/config.toml` matches, so the loop hides its actual purpose, and the GUI staging fixture in `tests/architecture/test_guards.py` does not prove that legacy root sources are excluded.

**Approach:** Replace the GUI root-source copy loop with an explicit existence-guarded copy of `src/config.toml` and remove the stale comment. Update the GUI staging fixture to place legacy root `src/*.cpp` and `src/*.h` files in the fixture repository and assert that only `src/config.toml` (plus the relocated `src/gui/` module) is staged for GUI rows; keep the `gui-without-tools` row behavior unchanged.

</intent-contract>

## Implementation Notes

One-shot route: two localized test-infrastructure edits in `tests/architecture/isolation_matrix.py` and `tests/architecture/test_guards.py` (under ~30 changed lines); no production code changes.

- Replaced the GUI root-source copy loop in `stage_project()` with an existence-guarded explicit copy of `src/config.toml` and removed the stale pre-M1 comment.
- Extended `test_isolation_matrix_gui_staging_fixture` with fixture legacy root files `src/space-view.cpp` and `src/space-view.h`; it now asserts the only root-level file staged under `stage/src` is `config.toml` and that neither legacy root source is staged. `tests/architecture/isolation-matrix.json` (`gui-without-tools` row) was left unchanged.
- Verification: `python3 tests/architecture/test_guards.py --root .` passed 131/131; `tests/architecture/run-isolation-matrix.sh --row gui-without-tools` passed (product-only build clean; 2 suites passed at `bae7a576806d96c6077db2f66bdd6bd9e4c25d3b`); `git diff --check` clean.
- The full desktop gate is orchestration-owned (`[verify]`) and was not run in this dev session.

## Plan Change Log

## Review Triage Log

### 2026-12-31 — Review pass
- verdicts: 0 findings — high 0, medium 0, low 0, false 0, maybe-false 0
- findings: none

### 2026-12-31 — Review pass (follow-up)
- verdicts: 0 findings — high 0, medium 0, low 0, false 0, maybe-false 0
- findings: none

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` -- expected: all architecture guard fixtures pass, including the updated GUI staging fixture.
- `tests/architecture/run-isolation-matrix.sh --row gui-without-tools` -- expected: the GUI row stages and builds successfully with unchanged behavior and passes its registered suites.
- `git diff --check` -- expected: no whitespace errors.

## Auto Run Result

Status: built
Summary: Replaced the legacy GUI root-source copy loop in `stage_project()` with an explicit existence-guarded copy of `src/config.toml` only, and extended the GUI staging fixture to place legacy root `src/*.cpp` and `src/*.h` files in the fixture repository and assert they are not staged.
Files changed:
- `tests/architecture/isolation_matrix.py` — GUI staging copies only `src/config.toml`; stale pre-M1 comment removed.
- `tests/architecture/test_guards.py` — GUI staging fixture asserts only root `config.toml` is staged and legacy root `.cpp`/`.h` files are excluded.
Review findings breakdown: follow-up Quick review pass reported 0 findings; 0 patched, 0 deferred, 0 rejected. `lenses_ran`: `[quick]`.
Follow-up review recommendation: false (no patched findings).
Verification performed: `python3 tests/architecture/test_guards.py --root .` passed 131/131; `tests/architecture/run-isolation-matrix.sh --row gui-without-tools` passed (2 suites at baseline); `git diff --check` clean. The full desktop gate is orchestration-owned (`[verify]`) and was not run in this dev session.
Residual risks: none identified; the full desktop suite gate remains for orchestrator verification.

