---
epic: epic-source-preview
date: 2026-12-25
verdict: accepted-with-open-items
criteria: declared
headless: false
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Source Preview Retrospective

## Epic summary

- The [epic](epic-source-preview.md) contains four stories in [tickets.toml](tickets/tickets.toml), all `built` and in `review`: `4.1` [Set AV and preview the form](tickets/story-set-av-and-preview-the-form.md), `4.2` [The jelenpont moves with AV](tickets/story-the-jelenpont-moves-with-av.md), `4.3` [Pause and recalculate AV](tickets/story-pause-and-recalculate-av.md), and the 2026-12-25 follow-up `4.4` [Hold the t = 10 endpoint](tickets/story-hold-the-t-10-endpoint.md). No `pending_tickets` remain; ticket-state closure is still the Product Owner's step.
- `tickets.py trace` is clean: all 53 requirements covered, four declared invariants mapped, no dangling references, no OKRs. All four result receipts are linked by `plan_coverage` and report no missing IDs or context.
- Sources checked: epic, all four stories and their [results](tickets/story-set-av-and-preview-the-form-result.md), [PRD](../../prd-epic-source-preview/prd-epic-source-preview.md), [UX](../../ux-source-preview.md), [architecture](../../arch-epic-source-preview/arch-epic-source-preview.md), epic [memlog](.memlog.md), [deferred work](../../deferred-work.md), previous [run-control](../epic-run-control/epic-run-control-retrospective.md) and [point-emission](../epic-point-emission/epic-point-emission-retrospective.md) retrospectives, [AGENTS.md](../../../../../../AGENTS.md), [REVIEW.md](../../../../../../REVIEW.md), [CMakeLists.txt](../../../../../../CMakeLists.txt), `src/`, and the working-tree diff.
- Feature commits: `c164566` (story 4.1 plus environment changes), `0ce6944` (story 4.2), `50c5238` (story 4.3 and the held-endpoint replan). HEAD is `50c5238`; story 4.4 and its result receipt are uncommitted in the working tree, alongside unrelated `_bmad/custom/rules.toml`, `bmad-maintenance.md`, and untracked `opencode.jsonc`.

## Environment improvements

1. **Applied in `c164566` and confirmed in use — `AGENTS.md`, CTest DPR 2, `REVIEW.md`, memlog, UX wording and 272 × 264 propagation.** The [AGENTS.md](../../../../../../AGENTS.md) refresh supplies the verified build/test/native commands; [CMakeLists.txt](../../../../../../CMakeLists.txt) runs both default and DPR 2 offscreen tests; [REVIEW.md](../../../../../../REVIEW.md) supplies the fixed-overlay minimum-size review rule; the epic [.memlog.md](.memlog.md) records the author's decisions; the UX companion carries the fixed AV-independent preview scale and the 272 × 264 minimum with the resize exception. Current evidence: reviews for 4.3 and 4.4 list `REVIEW.md` as read; all four result receipts record `ctest` passing 2/2; later stories used the documented commands.
2. **Declined (2026-12-24) — documentation-drift pitfall in `AGENTS.md`.** The retrospective remains the mechanism that surfaces stale restatements after a rule change; no instruction file was changed.
3. **Applied — automated checks for the closed gaps.** The 4.3 receipt marked pause near `t = 10` followed by resume through the natural endpoint as NOT VERIFIED ([result](tickets/story-pause-and-recalculate-av-result.md) lines 24, 46, 53); after the held-endpoint replan the adapted case is pause near `t = 10`, resume, and verify transition into `Held`. Added `pauseNearEndpointResumeHeld` (`src/space-view-test.cpp:1553`) covering both timing modes and updated the 4.4 receipt. For REQ-02, added `restartDoesNotPersistAv` (`src/space-view-test.cpp:450`) and a test-only `chaos-session-probe` executable compiled from `src/main.cpp`: two separate processes print `av=7.25` after setting AV and `av=0` in the fresh process; updated the 4.1 receipt. For REQ-50, extracted `SpaceView::previewCircles()` (`src/space-view.cpp:305`, used by `paintEvent` at `:389`) and added `previewCircleGeometry` (`src/space-view-test.cpp:2081`) asserting exact radii and `AV × radius` centers for counts 3–5 across AV 0, 0.25, 0.5, 1, 1.5 and 7.25, after orbit and zoom, and empty outside stopped frame 0; updated the 4.1 receipt. Verification in this pass: `ctest` 2/2 (73.98 s and 82.49 s), restart test 3/3 in 104 ms, pause-near-endpoint test 3/3 in 21.50 s, preview geometry test 3/3 in 41 ms.
4. **Applied — 4.2 clamp fallback ruling recorded in the decision trail.** The 4.2 [result](tickets/story-the-jelenpont-moves-with-av-result.md) line 20 records a `Ruling`: when the source hit target and run controls cannot both stay clear of the fixed popup at the minimum view size, keep controls unobstructed and let the source pass behind; controls must stay clickable, and flipping priority requires a product preference. Recorded in the [UX companion](../../ux-source-preview.md) (placement/lifetime, resize transition, edge case and the minimum-size clamp fallback UX decision; v1.1.3), the [architecture](../../arch-epic-source-preview/arch-epic-source-preview.md) (source interaction/popup rule, AD-5 rule and confirmation; v1.1.2), the PRD verification sentence, and the epic [.memlog.md](.memlog.md).

## Optional code follow-ups (bmad-agent-dev)

- Carry forward the point-emission exact light/background assertions; current comparisons remain state-relative (`src/space-view-test.cpp:1949-1973`). Keyboard accessibility remains a deferred product scope item, matching the 4.4 review's rejected non-finding on the baseline `NoFocus` control contract.

## Behavior verification

- **4.1:** receipt records build, `ctest` 1/1, targeted DPR 2 run 7/7, native X11 session (7.25 field, slider cap at 5, cone preview, minimum-size resize, Play), and timeout smoke exit 124. Follow-ups in this pass added `restartDoesNotPersistAv` (`src/space-view-test.cpp:450`) and the test-only `chaos-session-probe` process: separate processes print `av=7.25` after setting AV and `av=0` in a fresh process; `previewCircleGeometry` (`src/space-view-test.cpp:2081`) asserts exact radii and centers for counts 3–5 across AV thresholds and after orbit/zoom. Not verified only for exhaustive visual measurements; image checks remain representative.
- **4.2:** receipt records build, `ctest` 2/2 (23.59 s and 25.38 s), native X11 source/popup/AV 0.5 run and Stop comparison (running scene differed, Stop restored exact preview), and both DPR levels exercising geometry, projection, wave images, reset, popup, and minimum-size clamp tests. Confirmed review finding (minimum-size clamp fallback) fixed and re-verified; no coverage gap for medium depth.
- **4.3:** receipt records build, `ctest` 2/2 (29.55 s and 31.71 s), native X11 input run (popup, AV 0.5, pause freeze, AV 1.5 recalculation at frozen time, orbit/zoom while paused, resume without reset, Stop), and 26 test functions per target. NOT VERIFIED: pause near `t = 10` and resume through the natural endpoint reset.
- **4.4:** receipt records build, `./src/compile.sh`, and native X11 script checks (`/tmp/opencode/held_native_check.py`: held freeze, popup position, held AV 0.25 → 0.5 recomputation, held zoom, new run and Stop); review clean with no findings. Added `pauseNearEndpointResumeHeld` (`src/space-view-test.cpp:1553`); single test 3/3 passed in 21.50 s. Fresh follow-up `ctest` after the restart and preview geometry tests: 2/2 passed (`space-view` 73.98 s, `space-view-dpr2` 82.49 s, total 156.47 s).
- **Retrospective check:** `tickets.py status` reports four `built`/`review` rows and no pending tickets; `tickets.py trace` is clean. The updated `ctest` run above passed 2/2 at default and DPR 2 scales.

## Previous-retro follow-through

- **Done:** `AGENTS.md`, DPR 2 CTest, memlog decision, UX wording correction, 272 × 264/resize propagation, and `REVIEW.md` are committed in `c164566`; `REVIEW.md` was read by the 4.3 and 4.4 reviews, and the DPR 2 test was exercised by every story receipt.
- **Done:** run-control retrospective items 1–2 (integrated drop-mode overshoot test and Stop directly after endpoint/completion in both timing modes, including view preservation) landed in the 4.4 `runControls` coverage (`src/space-view-test.cpp:1076-1116` and the 4.4 result verification); sequential native runs also continued without interference.
- **Still open:** point-emission exact fixed-light/background assertions (state-relative comparisons remain); keyboard accessibility scope remains deferred; [deferred work](../../deferred-work.md) still carries the original desktop latency/interaction record.
- **Declined:** documentation-drift pitfall in `AGENTS.md` was intentionally left out (retrospective is the record).

## Decision records

- The 2026-12-25 held-endpoint replan adopts PRD v1.2 (later v1.2.1), UX v1.1.1 (later v1.1.3), and accepted architecture v1.1.1 (later v1.1.2); `INV-4`, `CAP-7`, and the epic `Done when` state the held `t = 10` endpoint, and stories 4.2/4.3 remain built historical records with 4.4 as the follow-up contract. Recorded in the epic Notes and `.memlog.md`.
- The 4.2 clamp fallback `Ruling` is now recorded in UX v1.1.3, architecture v1.1.2 (AD-5 plus the source interaction and confirmation sections), the PRD verification sentence, and the epic `.memlog.md`: controls stay unobstructed and clickable, the source may pass behind the popup, and changing the priority needs a product decision. No separate ADR was needed for this local UI fallback.

## Acceptance verdict

**accepted-with-open-items** against declared criteria. All four stories are `built` in `review`, `tickets.py` reports no `pending_tickets`, and the trace is clean; the receipts cover the epic `Done when` through geometry/UI tests and native X11 checks, including the held `t = 10` endpoint and the pause/recalculation behavior, plus the new pause-near-endpoint, separate-process restart, and exact preview-geometry tests, and the clamp fallback ruling is recorded in the decision trail. Open items are explicit rather than blocking: the deferred exact light/background assertions and the deferred keyboard-accessibility scope. Story 4.4, its receipt, the new test-only changes, and the documentation trail updates are still uncommitted, so reconcile this evidence after commit. **Closed with the user's confirmation on 2026-12-25:** all four stories and the epic were marked `done` by the Product Owner.
