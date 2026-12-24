---
title: 'The viewer runs the simulation'
model: 'GPT-6.1 Terra (openai/gpt-6.1-terra)'
type: feature
ticket: 1
created: '2026-12-24'
status: done
baseline_revision: 'a8ae09eb177352475edb99659515d62cdbee477a'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
context:
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/toolbar-example.jpg
---

<frozen-after-approval reason="human-owned intent — do not modify unless human renegotiates">

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, REQ-10, REQ-11, REQ-12, REQ-13, REQ-14, REQ-15, REQ-16, REQ-17, INV-4, INV-5

**Problem:** Emission starts automatically and continues indefinitely. The viewer needs to control a repeatable run and inspect its endpoint.

**Approach:** Bind a Play/Stop bar to a bounded simulation clock. Keep the final state available for exploration until the viewer resets or replays.

## Boundaries & Constraints

**Always:** INV-4: stop at exactly ten simulation seconds. INV-5: keep real-time camera and zoom input available during runs. Preserve both frame modes, shell appearance, propagation and fixed world light.

**Never:** Add pause, adjustable duration, light controls, view reset, settings, logging UI or a full application shell.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-01 | Launch | WHEN opened | The view shall show only the point in the scene. | No action required |
| REQ-02 | Idle | WHILE awaiting Play | The clock shall remain at zero. | Ignore repaints |
| REQ-03 | Start or replay | WHEN Play is pressed while stopped | A fresh run shall start at zero. | Discard old deadlines |
| REQ-04 | Repeat | IF Play is pressed while running | The run shall continue unchanged. | Ignore duplicate |
| REQ-05 | Reset | WHEN Stop is pressed in any state | The scene shall return to the initial point. | Cancel pending work |
| REQ-06, INV-4 | Endpoint | WHEN simulation time reaches 10 s | Advancement shall cease at frame 600. | Allow longer wall time in slowdown |
| REQ-07 | Inspect | WHILE automatically stopped | The view shall retain frame 600. | Redraw on view changes |
| REQ-08 | Late delivery | IF drop jumps beyond 600 | The view shall display frame 600. | Clamp before publishing |
| REQ-09 | Stop | WHEN reset | The view shall retain camera and zoom. | Preserve across repeated resets |
| REQ-10 | Replay | WHEN a run starts | The view shall retain camera and zoom. | Preserve after completion |
| REQ-11, INV-5 | Orbit | WHEN dragged in any state | The camera shall respond immediately. | Isolate button clicks |
| REQ-12, INV-5 | Zoom | WHEN scrolled in any state | Zoom shall respond immediately. | Keep current limits |
| REQ-13 | Lighting | In every state | The light shall remain fixed in world space. | Preserve on orbit |
| REQ-14 | Placement | WHILE the view is visible | The bar shall remain bottom-centered. | Reposition on resize |
| REQ-15 | Actions | In every state | The bar shall contain only Play and Stop. | No extra controls |
| REQ-16 | Running | WHILE running | Only Play shall have a white outline without selection fill. | Ignore focus changes |
| REQ-17 | Stopped | WHILE stopped | Only Stop shall have a white outline without selection fill. | Include completion |

</frozen-after-approval>

## Code Map

- `src/emission.h`, `src/emission.cpp`: reuse `FrameSchedule` (60 Hz), drop repaint and slowdown `framePainted`. Keep configuration parsing.
- `src/space-view.cpp`: `setSimulationFrame(0)` shows only the point. Keep arbitrary-frame rendering and view state intact.
- `src/main.cpp`: creates `SpaceView` and `EmissionClock`. `CMakeLists.txt` shares `space-view` with tests.

## Tasks & Acceptance

**Execution:**
- [x] `src/emission.h`, `src/emission.cpp` — implement idle, Play, Stop and completion. Reset elapsed time and schedule on fresh runs; guard both timer and paint paths. Expose running changes.
- [x] `src/run-controls.h`, `src/run-controls.cpp`, `src/main.cpp`, `CMakeLists.txt` — build and attach the two-button overlay, matching the reference icons, dark bar and outlines. Bind actions and state to the clock.
- [x] `src/space-view-test.cpp` — adapt `delayedRendering` to explicit Play and `frameDeadlines` to the bound. Exercise the matrix with synthetic deadlines and actual Qt clicks, paints, resize, drag and wheel events in both modes. Compare retained output against frame 600 and verify transforms and world light.

**Acceptance Criteria:**
- INV-4: WHEN slowdown misses deadlines, the viewer shall see each consecutive frame through 600.
- INV-5: WHEN view input causes extra paints, the run shall keep its timing policy.

## Implementation Notes

## Plan Change Log

## Review Triage Log

- **medium / patch (fixed):** `src/run-controls.cpp` allowed the parent view to shrink below the fixed control bar's dimensions, clipping the controls and violating bottom-centered visibility. The view's minimum size now fits the bar, with a regression test.

## Design Notes

Use the clock as the single source of running state. Stopped at 600 and stopped at zero share the same indicator. Attach the bar to the application view so standalone scene tests still measure the full image.

## Verification

- `./src/compile.sh` — configure and build Chaos.
- `cmake --build build/space-view --parallel 3` — build Qt tests.
- `ctest --test-dir build/space-view --output-on-failure` — all cases pass; repeat with `QT_SCALE_FACTOR=2`.
- Inspect Qt widget captures in both modes at startup, during play, after completion, on replay and after early Stop. Check the reference styling, centered placement, retained scene and adjusted view.
