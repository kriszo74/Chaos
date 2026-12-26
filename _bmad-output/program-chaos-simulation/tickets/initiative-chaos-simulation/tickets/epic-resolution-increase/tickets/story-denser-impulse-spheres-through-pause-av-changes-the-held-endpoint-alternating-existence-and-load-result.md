---
title: 'Denser impulse spheres through pause, AV changes, the held endpoint, alternating existence and load'
type: feature
ticket: 3
created: '2026-12-26'
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
status: done
baseline_revision: '2e83f5c7624b6e4eab32c66504ecf93217857894'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
warnings: [oversized]
deferred: []
---

<intent-contract>

## Intent

**Traces:** REQ-23, REQ-24, REQ-25, REQ-26, REQ-27, REQ-28, REQ-29, REQ-30, REQ-31, REQ-32, REQ-33, REQ-34, REQ-44, REQ-45, REQ-46, REQ-51

**Problem:** Pure resolution geometry, CAP-8 routing/CAP-10 color composition, hold/reset clock and the resolution popup already exist, but integrated behavior through pause, AV recalculation, the held endpoint, Stop/new runs, both timing modes and rendering load at offered levels 2/5/10 lacks direct coverage. Regressions could silently change the dense shell set, displayed counts, phase/colors or density behavior under load.

**Approach:** Exercise the public `SpaceView` + `EmissionClock` + `RunControls` seam at levels 2, 5 and 10 through every phase and both timing modes, asserting emitted/rendered counts, geometry, preserved time/phase/colors/view/popup lifetimes, 60 fps advance and no automatic density reduction; keep existing production seams unchanged unless a test exposes a defect.

## Boundaries & Constraints

**Always:** INV-3, INV-4, INV-5; preserve simulation time, run phase, alternating emission phase, CAP-10 colors, AV, resolution, camera/zoom and preview visibility across AV, resolution, pause, held, Stop and new-run transitions; the full emitted set is `10N` with shared boundaries once and the displayed set is `5(N+1)` or `10N` by CAP-8/CAP-10; every `src/config.toml` key stays independent and session resolution never writes config.

**Never:** per-source resolution, automatic/adaptive density reduction, dropping shells based on rendering load, changing geometry/routing/color formulas, adding resolution-specific clock or timing modes, changing popup layout/lifetime, editing tickets/config from tests, or refactoring existing production seams for test convenience.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-23 | AV recalculation at N | AV change in stopped/running/paused/held, N ∈ {2,5,10} | Jelenpont and full `N+1`-sphere set recomputed from `t=0` at unchanged time/phase; routing subset immediate | Invalid AV unchanged as existing |
| REQ-24 | Pause freezes dense field | Pause during running at N, wait, orbit/zoom, AV change, resume | Time, alternating phase, jelenpont and full emitted set stay frozen; camera/zoom work; resume continues from frozen time/phase | None |
| REQ-25 | Held endpoint at N | Reach t=10 at N in either timing mode | Stops and holds at t=10 with `10N` positive-radius emitted shells frozen at t=10 centers/radii; no reset to 0 | Final frame never skipped |
| REQ-26 | Held AV change | AV change while held at N | Full `10N` set recomputed at unchanged t=10/radii, held state/time/phase/colors unchanged, routing subset displayed, preview hidden | Invalid AV ignored |
| REQ-27 | Preview visibility | Every phase at each N | Preview circles only while stopped at t=0; hidden while running, paused and held | None |
| REQ-28 | Stop reset | Stop from each phase at N | Returns to t=0, jelenpont at origin, clears full visible/imperceptible shell set; retains AV, N, colors, camera/zoom; preview restored | None |
| REQ-29 | New run | Start from stopped or held at N | Starts at t=0 with same N and `N+1` representation, retaining AV, view and colors | None |
| REQ-30 | Frame-rate target | Run at each of N = 1,2,5,10 | Keeps 60 displayed-frames-per-second schedule; timer deadlines unaffected by N | None |
| REQ-31 | Timing modes | Drop and slowdown at each N | Drop keeps real-time advance skipping late frames; slowdown displays every simulation frame even past 10s elapsed; schedule/cadence unchanged | None |
| REQ-32 | Exact endpoint under timing modes | Reach t=10 at N in Drop/Slowdown including skip/overshoot delay | Exact t=10 state held with `10N` emitted shells retained and displayed counts per CAP-8 rules, including skipped final frame case | No reset or partial final state |
| REQ-33 | No automatic density change | Load via injected slow paint at N, including N=10 | Effective N, shell count and density unchanged; no automatic fallback or shell drop; timer keeps real-time advance | None |
| REQ-34 | Lifecycle and source popup unchanged | Control-bar clicks, auto hold, new run, Stop at each N | Icon/outline/accessible-name transitions and popup lifetimes match existing rules; held transition does not close open popups | None |
| REQ-44 | Cadence/representation under alternating | Alternating enabled at N across fractional/integer emission times | Cadence `k/N`, `N+1` spheres per impulse at `a+j/N`, shared boundaries once; schedule/routing untouched | None |
| REQ-45 | Full emitted set retained/recomputed | AV and resolution changes at N, including held | Full set recomputed with current `N+1` representation, shared boundaries once; no new emission while held | None |
| REQ-46 | Displayed shell set | Alternating/complementary combinations at N | Alternating disabled or complementary enabled: all `10N`; alternating enabled + complementary disabled: all `N+1` of visible impulses (`5(N+1)` at t=10), shared boundaries once; colors by CAP-10 role | None |
| REQ-51 | Held endpoint counts | Held t=10 at N=2,5,10 (and baseline 1) | Displayed `5(N+1)` = 15/30/55 (10 baseline) when alternating on/complementary off; `10N` = 20/50/100 (10 baseline) otherwise; `5N`+`5N` categories when complementary on | None |

</intent-contract>

## Code Map

- `src/emission.h`, `src/emission.cpp` — pure `simulationGeometry(frame, av, resolution)`, `impulseRendering`, `FrameSchedule`, `EmissionClock` (`toggle/pause/resume/hold/reset`), and startup config readers; already provide N cadence, CAP-8 routing, 60 Hz schedule and held/reset semantics. No production change expected.
- `src/space-view.h`, `src/space-view.cpp` — `SpaceView` owns session state (`av_`, `resolution_`, `alternatingEnabled_`, `complementaryDisplayEnabled_`, `chosenColorIndex_`, `phase_`, `simulationFrame_`), `setAv`/`setResolution`/`setPhase`/`setSimulationFrame`, `previewCircles`, `jelenpontColor`, `paintEvent`, and both popups; already recompute purely from state. No production change expected.
- `src/run-controls.cpp` — Play/Pause/Stop icons, outline, accessible names and clock wiring used by lifecycle assertions.
- `src/space-view-test.cpp` — existing `SpaceViewTest` suite and helpers (`resolutionSegment`, `buttonImage`, `checkIndicator`, `colorAtLogical`, `projectLogical`, `sceneRegion`, `referenceScene`, `checkHeldGeometry`, `previewTopPoint`, `maxGreenNear`, `near`); add the integrated resolution tests here, following patterns in `heldEndpointColorComposition`, `resolutionChangeColorComposition`, `resolutionPopupSelectionPreservesState`, `runControls`, `pauseAndResumeControls`, `recalculateAvWhileRunningAndPaused`, `newRunFromHeld` and `delayedRendering`.

## Tasks & Acceptance

**Execution:**
- [x] `src/space-view-test.cpp` — add focused integration tests at the public `SpaceView`/`EmissionClock`/`RunControls` seam covering resolutions 2/5/10 and baseline 1: (a) actual clock running→pause→orbit/zoom→AV change→resume and stopped AV/resolution changes with frozen time/phase, full geometry, preview visibility and Stop/new-run retention; (b) held endpoint and new-run/Stop lifecycle under Drop and Slowdown with existing popup lifetime and control-bar states; (c) alternating/complementary combinations across AV and resolution changes with `10N` vs `5(N+1)` counts and CAP-10/shared-boundary colors; (d) 60 Hz timer/frame advance, drop skipping/slowdown every frame, and injected slow-paint load at N=10 proving no automatic density/resolution reduction. Extend `checkHeldGeometry` with a resolution-aware overload if useful, reuse existing pixel/reference helpers, and bound long waits to one full run per timing mode. If a test exposes a production defect, fix it minimally in the owning `src/emission.cpp` or `src/space-view.cpp` seam and record the change in Implementation Notes.

**Acceptance Criteria:**
- REQ-23: WHEN the viewer applies an AV change in any phase at resolution N, the simulation shall recompute the jelenpont and full emitted shell set with the N+1 representation at unchanged time, phase and alternating emission phase, and display the routing-eligible subset immediately.
- REQ-24: WHILE paused at resolution N, the simulation shall freeze time, current alternating phase, jelenpont and full emitted set, allow camera and zoom control, and resume from the frozen state.
- REQ-25: WHEN the simulation reaches t=10 at resolution N, it shall hold at t=10 with the `10N` positive-radius shells retained and frozen at t=10 centers/radii without resetting to t=0.
- REQ-26: WHILE held at t=10, WHEN a valid AV change is applied at resolution N, the simulation shall recompute the `10N` set at unchanged t=10/radii, keep held state, time, alternating phase and colors unchanged, display the routing subset and keep preview hidden.
- REQ-27: The preview shall be visible only while stopped at t=0 and hidden while running, paused or held at every resolution level.
- REQ-28: WHEN Stop is pressed in any phase at resolution N, the simulation shall return to t=0 with the jelenpont at the origin, clear the full emitted set, retain AV, N, colors and camera/zoom, and restore the preview.
- REQ-29: WHEN a new run starts from stopped or held at resolution N, the simulation shall start at t=0 with the same N and N+1 representation while retaining AV, view settings and colors.
- REQ-30: The simulation shall keep targeting 60 displayed frames per second at baseline and offered levels 1, 2, 5 and 10.
- REQ-31: Drop and slowdown shall apply unchanged at every resolution level without changing cadence: drop skips late frames to maintain real-time advance; slowdown displays every simulation frame even beyond 10 seconds elapsed real time.
- REQ-32: Reaching t=10 at any resolution level shall display and hold the exact t=10 state in both timing modes with the full `10N` set retained and displayed counts following REQ-46/REQ-51, including skipped final frames or extended slowdown time.
- REQ-33: The simulation shall never automatically lower resolution, drop shells or alter density based on rendering load; resolution changes only by startup config or explicit viewer selection.
- REQ-34: The stopped/running/paused/held transitions, control-bar icon/outline/accessible states and source-preview popup lifetime shall remain unchanged at every resolution level.
- REQ-44: WHILE alternating existence is enabled, the simulation shall keep the N cadence and N+1 spheres per impulse at `a+j/N` with shared boundaries once, leaving schedule/routing to CAP-8.
- REQ-45: The simulation shall retain the full emitted set across visible and imperceptible spaces and recompute it with the current N+1 representation on AV and resolution changes, including while held without new emission.
- REQ-46: At every simulation time and resolution N, the simulation shall display all `10N` spheres when alternating is disabled or complementary display is enabled, and all N+1 spheres of each visible impulse (`5(N+1)` at t=10) when alternating is enabled and complementary display is disabled, with shared boundaries once.
- REQ-51: At the held t=10 endpoint at N, the simulation shall display `5(N+1)` positive-radius spheres when alternating is enabled and complementary display is disabled (15/30/55 at N=2/5/10; 10 baseline), and all `10N` (20/50/100; 10 baseline) otherwise, composed of `5N` visible-category and `5N` complementary-category spheres when complementary display is enabled.

## Implementation Notes

- Added resolution-aware test helpers (`checkGeometryAtFrame`, `checkRenderedImpulses`, `RenderedTotals`, `referenceScene` overload, `checkHeldGeometry(av, resolution)`) and five integration tests in `src/space-view-test.cpp`: `resolutionPauseAvAndStoppedLifecycle`, `resolutionHeldCompositionAndRecalculation`, `resolutionAlternatingCadenceAndRecalculation`, `resolutionTimingModesAndLoad`, and `resolutionFullRunLoadAndHeldLifecycle`.
- No production code changes were needed in `src/emission.cpp` or `src/space-view.cpp`; the existing pure geometry/routing/clock seams satisfied every new integration assertion.
- Review patch additions: actual `SpaceView` rendered-frame reference checks under dense load at N=1/2/5/10, 60 Hz timer deadline bounds/invariance across levels, real-clock held endpoint runs at N=2/5 in both Drop and Slowdown, Stop-from-Paused and already-stopped Stop coverage at offered levels.
- Matrix audit: each REQ-23..34,44..46,51 row is covered by at least one new or existing test that ran and passed in the focused DPR 1/DPR 2 runs and the full ctest suites.
- Follow-up review patch: removed the extra real-clock `resolutionRealClockHeldEndpointCounts` test to restore the one-full-run-per-timing-mode runtime bound (held counts at N=2/5 remain covered by held resolution changes in `resolutionFullRunLoadAndHeldLifecycle`), made the Slowdown deadline measurement schedule-aligned and clamped-paint aware, made the Drop skip assertion relative to the injected overshoot frame, covered held Stop/new-run at N=2/5 via held resolution changes, and exercised running-phase popup AV recalculation at levels 1/2/5/10.
- Verification passed after follow-up review patches: `./src/compile.sh`; `cmake --build build/space-view --parallel 3`; five new tests offscreen DPR 1 (7 passed, 63.41 s) and DPR 2 (7 passed, 81.60 s); `ctest` (2/2 passed, 154.79 s + 185.21 s); `tickets.py trace` (`clean: True`); native X11 focused tests (7 passed, 64.66 s) with `LD_LIBRARY_PATH=/home/kriszo/.local/lib`.

## Plan Change Log

## Review Triage Log

### 2026-12-26 — Review pass
- verdicts: 4 findings — high 0, medium 4, low 0, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` REQ-33 load verification checked only `view.resolution()` and pure `simulationGeometry` with a constant level, and the short test slept on frame 0 before shells existed — added actual `SpaceView` rendered-frame/reference checks under dense load at N=1/2/5/10 and moved delay injection to dense frames.
  - `[medium]` `[patch]` REQ-30 timer check only asserted `firstInterval <= 17ms`, allowing an immediate or too-fast timer — added lower/upper 60 Hz deadline bounds and cross-level invariance checks on the `EmissionClock` timer seam.
  - `[medium]` `[patch]` REQ-32 exact t=10 endpoint under timing modes was exercised through the real clock only at N=1 (existing) and N=10, with N=2/5 using manual frame/phase state — added `resolutionRealClockHeldEndpointCounts` running N=2 and N=5 in both Drop (final-frame skipping) and Slowdown (frame-by-frame past 10 s) with exact held geometry/counts/reference pixels.
  - `[medium]` `[patch]` REQ-28 Stop from Paused and Stop while already Stopped at offered levels were uncovered — extended `resolutionPauseAvAndStoppedLifecycle` with Stop-from-Paused at each offered level and already-stopped Stop with open popups while preserving pause/resume checks.

### 2026-12-26 — Review pass (follow-up)
- verdicts: 5 findings — high 0, medium 5, low 0, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` `resolutionRealClockHeldEndpointCounts` added four full real-clock runs on top of the two in `resolutionFullRunLoadAndHeldLifecycle`, violating the one-real-clock-full-run-per-timing-mode runtime bound — removed that test; held counts/geometry at N=2/5 remain covered by held resolution changes (10 → 5 → 10, plus new 2/5 held checks) in `resolutionFullRunLoadAndHeldLifecycle`; focused suite dropped from 109.19 s to 63.41 s at DPR 1 and from 137.20 s to 81.60 s at DPR 2.
  - `[medium]` `[patch]` `resolutionTimingModesAndLoad` derived the Slowdown deadline from a pre-toggle watch plus `remainingTime()`, which becomes the first-paint latency when the schedule clamps a late first paint, and compared a duration against an absolute offset — aligned the watch to `runStarted`, used `sinceStart + remainingTime` when unclamped, the scheduled first deadline when a late first paint clamps the timer, and `sinceStart` (failing the 15 ms bound) when an immediate timer is scheduled before the deadline; passes at DPR 1, DPR 2 and native X11.
  - `[medium]` `[patch]` `resolutionFullRunLoadAndHeldLifecycle` asserted `!paintedFrames.contains(550)`, which a natural Drop skip landing on frame 550 before injection could violate — recorded `overshootTriggerFrame` and now assert every painted frame is at or before the trigger or equals the final frame.
  - `[medium]` `[patch]` Held-phase Stop and new-run lifecycle was uncovered at offered levels N=2 and N=5 — extended the single full run per timing mode to switch resolution while held, verifying held geometry/counts/colors and stable popup positions, then clicking Play from held at N=2 in Drop and Stop from held at N=5 followed by a new run from stopped at N=5 in Slowdown.
  - `[medium]` `[patch]` Running-phase AV recalculation was not exercised with an active clock at offered levels — extended `resolutionPauseAvAndStoppedLifecycle` to edit AV through the open source popup while running at levels 1/2/5/10, asserting immediate geometry, point color, rendered totals, popup stability, restored AV, and a reference render after closing the popup.

## Design Notes

- Existing production seams already derive all dense geometry, routing/colors and loop behavior from `(frame, av, resolution)` and the clock/timing schedules are resolution-agnostic; do not add resolution branches to `EmissionClock`/`FrameSchedule` or refactor geometry for tests.
- Bound runtime: existing tests already cover baseline 1 timing modes with full 10-second runs; new integration tests should use one real clock full run per timing mode at a representative high level (N=10, with injected paint delay for Drop to force skipping/overshoot) and cover the remaining offered levels via immediate resolution/AV changes in each phase plus static held/reference assertions. Keep short-advance checks (timer/30fps progress, pause freeze) in the hundreds-of-milliseconds range.
- Assert at the public surface: `SpaceView` state/`simulationGeometry`/`impulseRendering` and rendered pixels against fresh reference views; check preview visibility via `previewCircles()`/`previewTopPoint`; check popup object names (`resolution-popup`, `source-popup`) and control bar `play`/`stop`; verify exact displayed counts by filtering geometry through `impulseRendering` for the active combination.

## Verification

**Commands:**
- `./src/compile.sh` — expected: configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: all targets build including tests.
- `./build/space-view/space-view-test <new-resolution-lifecycle-tests> -platform offscreen` — expected: pass at DPR 1.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test <new-resolution-lifecycle-tests> -platform offscreen` — expected: pass at DPR 2.
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation` — expected: `clean: true`.
- `ctest --test-dir build/space-view --output-on-failure` — expected: default and DPR 2 offscreen suites both pass.
- `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./build/space-view/space-view-test <new-resolution-lifecycle-tests>` — expected: pass sequentially, not concurrently with the app.

## Auto Run Result

Status: built

Summary of implemented change: the follow-up review pass kept the ticket 6.3 integration tests within the one-real-clock-full-run-per-timing-mode runtime bound, hardened the timer and frame-skip assertions against scheduling jitter, and added running AV and held Stop/new-run coverage at offered levels; no production code changed.

Files changed:
- `src/space-view-test.cpp` — removed the extra four full-run test, aligned the Slowdown deadline check to the emission schedule, made Drop skip assertions relative to the injected overshoot frame, covered held resolution-change Stop/new-run at N=2/5, and covered running-phase AV recalculation at levels 1/2/5/10.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-resolution-increase/tickets/story-denser-impulse-spheres-through-pause-av-changes-the-held-endpoint-alternating-existence-and-load-result.md` — recorded the follow-up review triage entry, updated implementation notes and this result.

Review findings breakdown: 5 findings — 5 patched (medium 5), 0 deferred, 0 rejected.

Follow-up review recommendation: false (follow-up pass; no high finding was patched; patched counts: high 0, medium 5, low 0).

Verification performed:
- `./src/compile.sh` — passed.
- `cmake --build build/space-view --parallel 3` — passed (all targets).
- `./build/space-view/space-view-test resolutionPauseAvAndStoppedLifecycle resolutionHeldCompositionAndRecalculation resolutionAlternatingCadenceAndRecalculation resolutionTimingModesAndLoad resolutionFullRunLoadAndHeldLifecycle -platform offscreen` — passed (7 passed, 63.41 s).
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test resolutionPauseAvAndStoppedLifecycle resolutionHeldCompositionAndRecalculation resolutionAlternatingCadenceAndRecalculation resolutionTimingModesAndLoad resolutionFullRunLoadAndHeldLifecycle -platform offscreen` — passed (7 passed, 81.60 s).
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation` — `clean: True`.
- `ctest --test-dir build/space-view --output-on-failure` — passed 2/2 (default 154.79 s, DPR 2 185.21 s).
- `LD_LIBRARY_PATH=/home/kriszo/.local/lib DISPLAY=:0 QT_QPA_PLATFORM=xcb ./build/space-view/space-view-test resolutionPauseAvAndStoppedLifecycle resolutionHeldCompositionAndRecalculation resolutionAlternatingCadenceAndRecalculation resolutionTimingModesAndLoad resolutionFullRunLoadAndHeldLifecycle` — passed (7 passed, 64.66 s).

Residual risks: the native X11 command requires `LD_LIBRARY_PATH=/home/kriszo/.local/lib` so the xcb plugin resolves `libxcb-cursor0`; the single full run per timing mode now exercises only one held exit transition per mode (new-run from held at N=2 in Drop, Stop from held at N=5 then new-run from stopped in Slowdown), with N=10 held exits covered by baseline tests only; changes remain uncommitted in the working tree for review and commit by the orchestrator/user per repository policy.

