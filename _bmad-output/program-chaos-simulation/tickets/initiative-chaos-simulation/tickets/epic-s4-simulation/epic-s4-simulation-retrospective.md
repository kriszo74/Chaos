---
epic: epic-s4-simulation
date: 2026-12-28
verdict: accepted-with-open-items
criteria: declared
headless: true
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# S4 Simulation Retrospective

## Epic summary

- The [epic](epic-s4-simulation.md) contains one story in [tickets.toml](tickets/tickets.toml), `12.1` [Run deterministic state and retain snapshots](tickets/story-run-deterministic-state-and-retain-snapshots.md), `done`. `tickets.py status` reports 1/1 done for this epic (24/24 across the initiative), no remaining `built` rows, and no `pending_tickets`; `tickets.py trace` is `clean: true` with all declared requirements and invariants covered. Epic closure remains the Product Owner's step.
- Commit `f4e6871` (`story 12.1: implemented and reviewed via bmad-loop`) on baseline `4ab1bbc`. It changes 18 files (2,801 insertions / 26 deletions): adds the Qt-free `chaos::simulation` owned `Snapshot`/`classify`, pure rational `FrameSchedule` and deterministic `Simulation` (`src/simulation/{snapshot.h,schedule.h,schedule.cpp,simulation.h,simulation.cpp}`), the six-case Qt-free suite roster and registration in `CMakeLists.txt`, independent shared fixtures and the `schedule-test`, `state-test` and `snapshot-test` suites, and updates `AGENTS.md`, `TESTING.md` and `bmad-maintenance.md`. `src/config.toml` bytes are unchanged (`git diff --exit-code 4ab1bbc -- src/config.toml` clean).
- Verification evidence in the [result receipt](tickets/story-run-deterministic-state-and-retain-snapshots-result.md): Qt-free configure/build passed and CTest 6/6 passed in 0.66 s; direct `schedule-test`, `state-test` and `snapshot-test` passed; desktop build passed and serial CTest passed 8/8 in 490.16 s (`space-view` 226.15 s, `space-view-dpr2` 263.35 s), 0 failures and 0 skips; focused desktop selectors passed 7/7 in 45.09 s; ownership/static checks and the config diff were clean; all six I/O matrix rows have suite or documented ownership-inspection evidence.
- Loop run `20261227-223721-41f4`: after resuming from the `epic-s3-startup` closure boundary, `12.1-dev-1` completed in 3,113.5 s with 3,549,035 weighted tokens (25,165,393 raw including 24,018,176 cache reads); `12.1-review-1` completed in 4,633.9 s with 1,481,689 weighted tokens (9,124,748 raw including 8,492,288 cache reads). No resultless stops; follow-up review was not recommended; total weighted tokens were 5,030,724.
- Review totals across the two thorough passes: 54 findings (26 + 28) — high 0, medium 0, low 48, false 6. The passes applied 32 new low patches (plus 4 carried patch rows), deferred one unique item (`DW-6`), rejected 9 low findings with recorded reasons, and rejected 6 false findings. The follow-up pass found no high or medium issue.
- Sources checked: [epic](epic-s4-simulation.md), [story](tickets/story-run-deterministic-state-and-retain-snapshots.md) and [result receipt](tickets/story-run-deterministic-state-and-retain-snapshots-result.md), [tickets.toml](tickets/tickets.toml), `tickets.py status` and `tickets.py trace`, [deferred work](../../deferred-work.md), [architecture](../../../../arch-spine-chaos-modules/arch-spine-chaos-modules.md), [migration plan](../../../../migration-plan-chaos-modules/migration-plan-chaos-modules.md), [initiative](../../initiative-chaos-simulation.md), [AGENTS.md](../../../../../../AGENTS.md), [REVIEW.md](../../../../../../REVIEW.md), [TESTING.md](../../../../../../TESTING.md), [bmad-maintenance.md](../../../../../../bmad-maintenance.md), [_bmad/custom/bmad-build-auto.toml](../../../../../../_bmad/custom/bmad-build-auto.toml), local `.bmad-loop/policy.toml`, commit diff `4ab1bbc..f4e6871`, `src/` and test files, and run `20261227-223721-41f4` (`state.json`, `journal.jsonl`, verify logs, dev/review logs).

## Environment improvements

Headless run: all items below are **proposed only**; no repository file other than this retrospective was edited.

1. **Proposed — resolve `DW-6` and stop maintaining a second test-command roster in `AGENTS.md`.** `AGENTS.md:48` lists direct-run commands only for `schedule-test`, `state-test` and `snapshot-test`, while `CMakeLists.txt` registers six Qt-free targets and `TESTING.md:14-24` documents all six. `DW-6` remains open ([deferred work](../../deferred-work.md) lines 54-60), and both review passes reported the mismatch under `REVIEW.md:12` rule 4 (result receipt lines 26-32, 160, 168, 195, 264; `12.1-review-1.log` lines 138, 250). Action: prefer subtraction — remove the inline suite roster/direct-run list from `AGENTS.md` and point to `TESTING.md` as the single roster owner (optionally trim the duplicate roster in `bmad-maintenance.md:39-53` to a pointer too), or minimally add `geometry-test`, `roles-test` and `startup-test` to the direct-run list and close `DW-6`.

2. **Proposed — remove the stale commit-hash verification anchors from `AGENTS.md` and `bmad-maintenance.md`.** `AGENTS.md:1` says `Verified 2026-12-27 against aba43df.` and `bmad-maintenance.md:39-40` repeats `anchor aba43df (2026-12-27)`, even though `f4e6871` just edited both files; the [epic-s3-startup retrospective](../epic-s3-startup/epic-s3-startup-retrospective.md) item 2 proposed this already. Action: delete the commit hash or state that verification is against current `HEAD` at edit time, so each agent-context edit does not immediately leave a stale anchor.

3. **Proposed — filter plan-only bookkeeping and carried findings out of the review lenses.** The two thorough passes produced 54 low/false findings with 0 high or medium issues, including stale-plan-only claims (result receipt lines 170, 181, 189, 194, 251) and re-recorded carried rows (result receipt lines 191-195, 250); the review session cost 4,633.9 s and 1,481,689 weighted tokens (`journal.jsonl`). `_bmad/custom/bmad-build-auto.toml:1-26` still has no instruction to omit build-plan bookkeeping or avoid re-reporting an already-ruled finding unless the code changed; the same proposal was item 4 in the S3 retrospective. Action: add a short exclusion to the custom review lens prompts (plan-only wording with no code deviation and already-ruled findings whose code did not change are out of scope), and sync the result receipt's Code Map/checklist in the same patch when a review patch removes a test or claim.

4. **Proposed — make the Qt-free/ownership boundary a reusable precise check.** The plan's ownership grep `chaos::simulation::Simulation` also matched the existing `SimulationGeometry` alias in `src/emission.h`, so implementation briefly changed the alias to `decltype(...)` before reverting it and tightening the regex (`12.1-dev-1.log` lines 451, 582, 604, 615). Review also noted that REQ-05 ownership relied on manual inspection with no registered guard (result receipt lines 180, 264). Action: add one precise command or small script/CTest check (type-token match such as `chaos::simulation::Simulation([^A-Za-z_]|$)` or a token-aware search) that fails when desktop production files include `simulation/simulation.h` or instantiate `Simulation`, or when `src/simulation`/`tests/simulation` include Qt headers, and document it once in `TESTING.md` instead of repeating ad-hoc commands in each plan.

## Optional code follow-ups (bmad-agent-dev)

- Optionally add the lightweight ownership/Qt-include guard from environment improvement 4 as a registered CTest/script check; no production defect surfaced in this epic.
- Optionally split `src/space-view-test.cpp` (9,837 lines) by topic as recommended by prior retrospectives; no S4 production defect surfaced.

## Verdict

**accepted-with-open-items** against declared criteria and the `Done when` clause. The single story `12.1` is `done`, there are no pending tickets, `tickets.py trace` is clean, and the receipt proves the pure simulation API, owned snapshots, rational schedule, lifecycle/validation rules, desktop single-owner compatibility, published independent fixtures and all Qt-free/desktop gates. All review findings converged with 0 high/medium issues and no unverified high-risk item. The only open item is the low-severity `DW-6` roster mismatch in `AGENTS.md`, which is non-blocking for the epic and is proposed for resolution above. Epic closure remains the Product Owner's step.

## Assumptions

- Headless retrospective: no prompts were shown, no repository file other than this retrospective was edited, and all environment improvements are proposals for the user or Product Owner to accept; `DW-6` remains open in [deferred work](../../deferred-work.md).
- Verification evidence, timings, token counts and review outcomes are taken from the receipt, loop state/journal, verify logs and dev/review logs; this retrospective did not rerun builds, tests or the native GUI.
- `verdict: accepted-with-open-items` treats `DW-6` as a low-severity agent-context maintenance item rather than an unmet epic requirement.
- Repository state, line counts and `git diff --exit-code 4ab1bbc -- src/config.toml` were read at HEAD `f4e6871` before this retrospective file was written.
