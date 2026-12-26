---
title: 'AV, pause, held endpoint, Stop, preview and resolution interactions with alternating impulses'
type: feature
ticket: 2
created: '2026-12-26'
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
status: done
baseline_revision: 'e4ef157140b624d09cc62cd3c93eaf39fa4bbb73'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
warnings: [oversized]
deferred: []
---

<intent-contract>

## Intent

**Traces:** REQ-23, REQ-24, REQ-25, REQ-26, REQ-27, REQ-28, REQ-29, REQ-30, REQ-31, REQ-32, REQ-33, REQ-34, REQ-35, REQ-36, REQ-40, REQ-41, REQ-42, REQ-43, REQ-44; INV-2, INV-4, INV-5

**Problem:** Earlier alternating-existence work implemented the impulse schedule, routing and geometry, but ticket 7.2's acceptance surface — AV recalculation, pause/resume, held `t = 10` endpoint, Stop/new runs, source preview and resolution changes while alternating impulses are active — lacks direct automated verification across states and resolutions.

**Approach:** Add focused offscreen automated coverage at the public `SpaceView`, run-control and `EmissionClock` seams for all states and resolution levels; patch production only if a real mismatch is exposed.

## Boundaries & Constraints

**Always:** Preserve INV-2 (jelenpont at origin and moving at AV along +x), INV-4 (run stops and holds at `t = 10` until Stop or new run), INV-5 (viewer camera/zoom and controls remain usable); preserve CAP-9 cadence/geometry and CAP-10 colors; keep the full emitted set `10N` with shared boundaries counted once and routing-eligible counts `5(N+1)` or `10N`; preserve existing preview and popup behavior.

**Never:** Change the alternating schedule/routing or CAP-9/CAP-10 contracts; add runtime alternating/complementary controls or config keys; alter unrelated lifecycle or UI behavior; modify tickets or config from tests; duplicate geometry logic instead of using existing production seams.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-23 | AV recalculation in alternating mode | Alternating enabled; AV changed in any run state/resolution | Jelenpont and full emitted shell set recompute from `t = 0` at unchanged time using new AV and same schedule | Invalid AV ignored as existing |
| REQ-24 | Immediate recalculation display | AV changed with alternating enabled | Recomputed routing-eligible state displays immediately | None |
| REQ-25 | Time and phase unchanged on AV | AV changed in stopped/running/paused/held | Simulation time, run phase and alternating phase unchanged | None |
| REQ-26 | Pause freezes schedule | Paused in either phase | Simulation time and alternating phase frozen | None |
| REQ-27 | Resume continues schedule | Resume from pause | Continues from frozen time and phase | None |
| REQ-28 | Held endpoint | Simulation reaches `t = 10` | Stops at `t = 10`; jelenpont and rendered shells frozen at `t = 10` geometry | None |
| REQ-29 | No emission while held | Held, including after AV/resolution changes | No new emitted spheres; full set remains `10N` at current `N` | None |
| REQ-30 | Held AV recalculation | AV changed while held with alternating enabled | Recomputes jelenpont and full shell set at unchanged `t = 10` and same schedule | None |
| REQ-31 | Held new run | Toggle activated while held with alternating enabled | Starts new run at `t = 0` with retained AV/view and visible-first schedule | None |
| REQ-32 | Stop resets alternating schedule | Stop in any phase | Resets schedule to `t = 0` starting visible | None |
| REQ-33 | Stop clears emitted shells | Stop in any phase | Full emitted set cleared across visible and imperceptible spaces | None |
| REQ-34 | Preview unchanged by alternation | Stopped at `t = 0`, alternating enabled, any resolution/display | Draws continuous configured circles in chosen form, independent of impulses/resolution | None |
| REQ-35 | Preview AV update unchanged | AV changed while stopped at `t = 0`, alternating enabled | Preview updates immediately for new AV | None |
| REQ-36 | Preview excludes complementary spheres | Alternating enabled, complementary display on/off | Preview never shows complementary impulse spheres/colors | None |
| REQ-40 | Full display count | Alternating disabled or complementary display enabled at held `t = 10` | Renders all `10N` positive-radius shells once per shared boundary | None |
| REQ-41 | Visible-impulse display count | Alternating enabled and complementary disabled at held `t = 10` | Renders all `N+1` spheres of each visible impulse: `5(N+1)` total (`10` at `N = 1`, `15/30/55` at `N = 2/5/10`) | None |
| REQ-42 | Full emitted set retained | Across AV, resolution, pause, held | Full emitted set at current `N` retained in both spaces, shared boundaries once | None |
| REQ-43 | Resolution change preserves state | Select resolution in popup while alternating enabled | Run phase, time, impulse boundaries, alternating phase and colors unchanged; same schedule/routing | None |
| REQ-44 | Resolution change recomputes display | Resolution changed while alternating enabled in any state | Full emitted set recomputed with new `N+1` representation from `t = 0`; routing-eligible subset shown immediately; held emits no new shells | None |

</intent-contract>

## Code Map

- `src/emission.h`, `src/emission.cpp` — `simulationGeometry(frame, av, resolution)`, `impulseRendering(...)`, `FrameSchedule`, `EmissionClock` (`toggle`, `stop`, `pause`, `resume`, `hold`, `reset`); pure geometry/routing seams and run-state owner.
- `src/space-view.h`, `src/space-view.cpp` — `SpaceView` state (`alternatingEnabled_`, `complementaryDisplayEnabled_`, `resolution_`, `av_`, `simulationFrame_`, `phase_`, colors), `setAv`, `setResolution`, `setPhase`, `previewCircles`, `paintEvent`; resolution popup select and preview rendering.
- `src/run-controls.cpp`, `src/run-controls.h` — Play/Pause and Stop controls bound to `EmissionClock`; popup outside-click behavior.
- `src/space-view-test.cpp` — existing helpers `checkGeometryAtFrame`, `checkRenderedImpulses`, `referenceScene`, `sceneRegion`, `projectLogical`, `colorAtLogical`, `shellColorMatches`, `previewTopPoint`, `resolutionSegment`, `checkIndicator`; add ticket 7.2 tests here.
- `src/config.toml` — shipped alternating defaults (already covered by ticket 7.1; do not modify).

## Tasks & Acceptance

**Execution:**
- [x] `src/space-view-test.cpp` — add `alternatingAvPauseHeldStopAndResolutionInteractions` and `alternatingHeldLifecycleAndPreview` covering REQ-23–REQ-36 and REQ-40–REQ-44 through the public view/clock/control seams across states and resolution levels; reuse existing helpers and account for DPR 1/2.
- [x] If and only if a new assertion exposes a production mismatch, patch the minimal owning seam in `src/emission.cpp` or `src/space-view.cpp` without changing unrelated behavior and record it in Implementation Notes.

**Acceptance Criteria:**
- REQ-23: WHEN AV changes while alternating existence is enabled, the simulation shall recompute the jelenpont and full emitted shell set from `t = 0` at the current resolution and unchanged simulation time.
- REQ-24: WHEN the alternating state is recomputed for a new AV, the simulation shall display the routing-eligible state immediately.
- REQ-25: WHEN AV changes while alternating existence is enabled, simulation time, run phase and alternating emission phase shall remain unchanged.
- REQ-26: WHILE paused, simulation time and current alternating phase shall remain frozen.
- REQ-27: WHEN resumed from pause, the alternating schedule shall continue from the frozen time and phase.
- REQ-28: WHEN simulation reaches `t = 10`, the run shall hold the jelenpont and rendered spheres frozen at their `t = 10` positions, centers and radii.
- REQ-29: WHILE held at `t = 10`, no new spheres shall be emitted, including after AV or resolution changes.
- REQ-30: WHEN AV changes while held with alternating enabled, the jelenpont and full emitted shell set shall recompute at unchanged `t = 10` using the same schedule.
- REQ-31: WHEN the Play/Pause toggle activates while held with alternating enabled, a new run shall start at `t = 0` with retained AV and view and restart the visible-first schedule.
- REQ-32: WHEN Stop is pressed in any phase, the alternating schedule shall reset to `t = 0` starting visible.
- REQ-33: WHEN Stop is pressed, the full emitted shell set across both impulse spaces shall be cleared.
- REQ-34: WHILE stopped at `t = 0` with alternating enabled, the source preview shall draw the configured continuous circles independent of impulses and resolution.
- REQ-35: WHEN AV is applied while stopped at `t = 0` with alternating enabled, the source preview shall update immediately for the new AV.
- REQ-36: WHILE alternating enabled, the source preview shall exclude complementary impulse spheres regardless of complementary-display setting.
- REQ-40: WHILE alternating disabled or complementary display enabled at held `t = 10`, all `10N` positive-radius shells shall render once per shared boundary.
- REQ-41: WHILE alternating enabled and complementary display disabled at held `t = 10`, `5(N+1)` visible-impulse spheres shall render (`10/15/30/55` at `N = 1/2/5/10`).
- REQ-42: The full emitted set at current resolution shall be retained across AV recalculation, resolution changes, pause and the held endpoint, counting shared boundaries once.
- REQ-43: WHEN resolution is selected while alternating enabled, run phase, simulation time, impulse boundaries, alternating phase and colors shall remain unchanged.
- REQ-44: WHEN resolution changes while alternating enabled, the full emitted set shall recompute with the new `N+1`-sphere representation at unchanged time and display the routing-eligible subset immediately, including while held without new emission.

## Implementation Notes

- Added two ticket 7.2 test functions in `src/space-view-test.cpp` (no production code changed): `alternatingAvPauseHeldStopAndResolutionInteractions` covers the deterministic state matrix across `N = 1/2/5/10`, alternating/complementary modes and stopped/running/paused/held states for AV recalculation, immediate rendered display, unchanged time/phase, full `10N` set retention, held counts `5(N+1)` vs `10N`, popup resolution changes and preview independence; `alternatingHeldLifecycleAndPreview` covers stopped preview invariance/AV update/complementary exclusion and one bounded real-clock `EmissionClock`/`RunControls` lifecycle through pause in both phases, resume, Stop, full held endpoint, held AV/resolution changes, camera/zoom use, held new run and final Stop.
- Existing production seams satisfied every new assertion; no `src/emission.cpp` or `src/space-view.cpp` changes were needed.
- Review patch pass: removed `checkScene` gating so every matrix state compares the rendered scene to `referenceImage`; added direct held-Stop assertions (`jelenpontColor() == chosen`, `simulationGeometry(0, ...).waves.empty()`, chosen-color 4-circle preview excluding complementary color) to the existing Slowdown held lifecycle; and removed runtime-speed upper bounds from the real-clock lifecycle by deriving phase color from actual frames while pausing within the desired phase.
- Follow-up review patch pass: added stopped-scene comparisons after Stop from Held, Stop after a new run and the final Stop with retained camera/zoom; added direct resume-from-complementary-phase verification and a second pause before Stop; replaced polling pause retries with `SpaceView::framePainted`-driven pausing on the first painted frame in the target phase.

## Plan Change Log

## Review Triage Log

### 2026-12-26 — Review pass
- verdicts: 4 findings — high 0, medium 3, low 0, false 1, maybe-false 0
- findings:
  - `[medium]` `[patch]` `checkScene` gating skipped rendered-surface comparison for Held with alternating off/complementary display on and complementary-phase Running/Paused with both on — removed gating; all matrix states now compare the rendered scene to `referenceImage`; re-verified by focused DPR 1/2 tests and full `ctest`.
  - `[medium]` `[patch]` Stop from the Held phase lacked direct assertions for restored visible-start phase, cleared full emitted set and preview color — added direct assertions in the existing Slowdown held-Stop branch of `resolutionFullRunLoadAndHeldLifecycle`; re-verified by DPR 1/2 focused/full tests.
  - `[medium]` `[patch]` Real-clock Drop lifecycle asserted scheduler upper bounds (`< 60`, `< 120`, etc.) instead of product behavior — removed upper bounds, derived expected phase color from actual frames, and retried pause within the desired phase window; re-verified under DPR 1/2 and full `ctest`.
  - `[false]` `[reject]` Plan result artifact had unticked tasks, empty Implementation Notes and no recorded verification outcomes — these are Finalize-step population items and name no code defect or deviation; completed in this pass.

### 2026-12-26 — Review pass
- verdicts: 3 findings — high 0, medium 3, low 0, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` Stop-from-Held and final Stop paths asserted only pure geometry helpers and preview pixels without comparing the rendered `SpaceView` scene, so stale emitted shells at the render seam could evade REQ-33 verification — added `sceneRegion`/`referenceScene` comparisons to the Drop/Slowdown Stop branches and a transformed-camera stopped reference comparison for the final Stop; re-verified by focused DPR 1/2 tests and full `ctest`.
  - `[medium]` `[patch]` The real-clock lifecycle paused in the complementary phase but never resumed from it, leaving REQ-27 continuation from a frozen complementary time and phase unasserted — added resume assertions (time preserved immediately, advances afterwards, phase color matches) followed by a second pause before Stop; re-verified by focused DPR 1/2 tests and full `ctest`.
  - `[medium]` `[patch]` Pause-in-phase retry loops remained coupled to scheduler timing via bounded attempt counts and 50-frame windows, and a missed final attempt left the clock running before `QVERIFY` failed — replaced both loops with `framePainted`-driven pausing on the first painted frame of the target phase, removing retry counts and timing windows; re-verified by focused DPR 1/2 tests and full `ctest`.

## Design Notes

- Prove the state invariants directly against `SpaceView`/`simulationGeometry`/`impulseRendering` using a deterministic state matrix (`Stopped t = 0`, `Running`, `Paused`, `Held t = 10`) across `N ∈ {1, 2, 5, 10}` and alternating/complementary combinations; reuse `checkGeometryAtFrame`, `checkRenderedImpulses` and `referenceScene` for immediate rendered checks.
- Exercise actual controls and one bounded real-clock lifecycle with `EmissionClock`/`RunControls` for pause/resume, Stop, the held endpoint and held new run, including retained AV/view/resolution and preview visibility.
- Verify resolution changes through the CAP-9 resolution popup segment click where feasible, checking unchanged run phase/time/phase color plus recomputed counts and rendered scene.
- Existing coverage in `resolutionPauseAvAndStoppedLifecycle`, `resolutionHeldCompositionAndRecalculation`, `resolutionFullRunLoadAndHeldLifecycle`, `alternatingBoundariesGapsAndMotion` and `alternatingTimingModes` may already pass; extend rather than duplicate their helpers.

## Verification

**Commands:**
- `./src/compile.sh` — expected: configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: all targets build including tests.
- `./build/space-view/space-view-test alternatingAvPauseHeldStopAndResolutionInteractions alternatingHeldLifecycleAndPreview -platform offscreen` — expected: pass at DPR 1.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test alternatingAvPauseHeldStopAndResolutionInteractions alternatingHeldLifecycleAndPreview -platform offscreen` — expected: pass at DPR 2.
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation` — expected: `clean: true`.
- `ctest --test-dir build/space-view --output-on-failure` — expected: default and DPR 2 offscreen suites pass.

## Auto Run Result

Status: built

Summary of implemented change: ticket 7.2 adds focused automated verification for AV recalculation, pause/resume, the held `t = 10` endpoint, Stop/new runs, source preview and resolution changes while alternating impulses are active, across resolutions `N = 1/2/5/10`; no production mismatch was found. The follow-up review pass hardened rendered Stop verification, added resume from the complementary phase, and made real-clock pausing paint-driven rather than scheduler-timed.

Files changed:
- `src/space-view-test.cpp` — added `alternatingAvPauseHeldStopAndResolutionInteractions` and `alternatingHeldLifecycleAndPreview`, plus review-patch assertions for rendered Stop states, complementary-phase resume and paint-driven phase pausing.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-alternating-existence/tickets/story-av-pause-held-endpoint-stop-preview-and-resolution-interactions-with-alternating-impulses-result.md` — ticket 7.2 plan, implementation/review records and result.

Review findings breakdown: 3 findings in the follow-up pass — 3 patched (medium 3), 0 deferred, 0 rejected. Patched items: rendered-scene checks after Stop from Held and final Stop, direct resume from a frozen complementary phase, and replacement of scheduler-timed pause retry loops with `framePainted`-driven pausing.

Follow-up review recommendation: false — follow-up pass patched no high findings; patched counts are medium 3, high 0.

Verification performed:
- `./src/compile.sh` — passed.
- `cmake --build build/space-view --parallel 3` — passed (all targets).
- `./build/space-view/space-view-test alternatingAvPauseHeldStopAndResolutionInteractions alternatingHeldLifecycleAndPreview resolutionFullRunLoadAndHeldLifecycle -platform offscreen` — passed (DPR 1, 91.756 s).
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test alternatingAvPauseHeldStopAndResolutionInteractions alternatingHeldLifecycleAndPreview resolutionFullRunLoadAndHeldLifecycle -platform offscreen` — passed (DPR 2, 113.845 s).
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation` — `clean: true`.
- `ctest --test-dir build/space-view --output-on-failure` — passed 2/2 (`space-view` 213.06 s, `space-view-dpr2` 250.00 s).

Residual risks: test suite runtime increased because the new matrix always captures reference scenes; focused new tests take about 92–114 s per DPR and full `ctest` about 463 s. No production code changed.

