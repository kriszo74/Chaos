---
title: 'Route input and paint through one view'
type: feature
ticket: 1
created: '2026-12-29'
status: in-progress
baseline_revision: '20d4562d0871191f161df0b6d92b9b5671b08a9c'
route: full
route_source: auto
risk: high
review: ''
review_source: ''
lenses_ran: []
review_loop_iteration: 0
followup_review_recommended: false
context:
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg
  - src/interaction/include/chaos/interaction/session.h
  - tests/gui/TESTING.md
  - tests/architecture/inventory.md
warnings: [oversized]
deferred: []
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05; INV-1, INV-2, INV-3

**Problem:** The desktop still resolves Qt input, camera motion and popup intents in `SpaceView` and uses legacy Simulation helpers for presentation, so input and painting do not run through one Interaction session view.

**Approach:** In session-backed mode, route hit-tested pointer and wheel events, and run commands, through `SessionDriver`; apply returned camera, snapshot, roles, preview settings and popup effects to projection, hit testing, preview and paint. Keep the legacy synthetic path only for existing test fixtures until G3; add separate topic tests, retire the G2 bridge exceptions and verify both DPRs and native gates.

## Boundaries & Constraints

**Always:** INV-1: orthographic projection, shadows disabled, fixed light; INV-2: every GUI start, pause, Stop, AV and resolution change goes through the session, with no direct Simulation writer; INV-3: orbit and zoom work in stopped, running, paused and held states without advancing simulation. Session-backed hit testing, preview and paint consume the same `FrameView` snapshot/roles; popup geometry and approved UX stay unchanged.

**Never:** relocate GUI files (M1), add controls or new UX, change popup geometry, expose Simulation operations or internal headers to production GUI, or add a second clock/writer. Do not edit ticket files or mark the ticket done.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01 | Source click/drag/wheel | Left press+move+release on source below/above Qt drag threshold; wheel delta | Below threshold opens source popup; threshold crossing orbits without popup; wheel changes zoom only | Invalid/degenerate wheel/pointer is unchanged, no orbit |
| REQ-01 | Resolution and overlay presses | Right press on scene or source; left press on popup controls/control bar | Session requests resolution popup without orbit; overlay press consumed, no orbit | Right press inside popup/control bar ignored |
| REQ-01 | Hit target and popup effects | Projected source at session camera; source popup open, right click elsewhere | Hit target uses current FrameView projection; resolution opens while source popup stays open/fixed/retained | Already-open source/resolution popup stays fixed |
| REQ-02, INV-3 | Camera in every phase | Orbit/wheel in Stopped/Running/Paused/Held | Projection uses `FrameView.orientation` and `log2Zoom`; frame/time unchanged; camera retained across Stop/new run | No simulation revision or timer change from camera |
| REQ-03 | Coherent preview/paint/hit | Session view with AV/N/phase/palette/alternating changes; covering surface | Projection, source hit box, preview circles, roles, colors and shells all come from one FrameView; DPR 1/2 pixels match | Hidden preview while Running/Paused/Held; preview visible only Stopped/0 |
| REQ-04, INV-2 | Palette, accessibility, focus, coexistence | Ten palette pairs; popup controls focused by mouse/keyboard then window reactivation; both popups used | Reciprocal pairs/colors; approved names/states; regained keyboard focus shows indicator; popups independent; shells 20% diffuse; preview chosen color | Invalid selection falls back to Turquoise/Coral pair |
| REQ-05 | Gates after switch | Focused, full desktop, Qt-free core, architecture guards/scope, native automated checks | All gates pass; waiver and unverified human observations recorded in result | Any failed/unavailable gate blocks completion unless explicitly waived as non-automatable |

</intent-contract>

## Code Map

- `src/space-view.h`, `src/space-view.cpp` -- session-backed input/wheel/camera/paint/preview/hit-test ownership; currently local `orientation_`, `log2Zoom_`, `sourceClick_` and direct Simulation `roles.h`/`sourceRole` usage remain. Keep legacy branch for unattached test fixtures.
- `src/gui/session-driver.h`, `src/gui/session-driver.cpp` -- existing Qt edge: `dispatch`, `toggle/stop/setAv/setResolution`, keyed wake/paint tokens, single `QChronoTimer`; present callback is where popup/repaint effects reach `SpaceView`.
- `src/emission.h`, `src/emission.cpp` -- `EmissionClock` session-backed present lambda currently ignores popup-only effects; legacy source/geometry/startup adapters still used by synthetic tests. Add a legacy source-color wrapper so `space-view.cpp` stops importing Simulation roles.
- `src/run-controls.h`, `src/run-controls.cpp` -- `RunControls` consumes `EmissionClock`/phase; replace Simulation `RunPhase` forward declaration/alias with `chaos::interaction::RunPhase` from the facade.
- `src/colors.h`, `src/colors.cpp` -- approved ten-color palette/pairs; no contract change expected.
- `src/session-driver-test.cpp`, `src/space-view-test.cpp`, `src/gui/CMakeLists.txt` -- existing session lifecycle tests and monolith; add new topic test sources in `src/` compiled into `space-view-test` and call them from new slots.
- `tests/architecture/allowlist.json`, `tests/architecture/inventory.md` -- retire `gui-simulation-bridge-include-space-view`, `gui-simulation-bridge-ref-space-view`, `gui-simulation-bridge-ref-run-controls`, `gui-simulation-bridge-forward-run-controls` at their G2 triggers; record new scope and receipts.
- `tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json` -- new trusted scope record based at `20d4562d0871191f161df0b6d92b9b5671b08a9c`.
- `tests/gui/TESTING.md` -- document new topic selectors and required runs.

## Tasks & Acceptance

**Execution:**
- [ ] `src/space-view.h`, `src/space-view.cpp` -- In session-backed mode, resolve `HitTarget` (Overlay/Source/Scene) and dispatch `PointerInput`/`WheelInput` through `SessionDriver`; remove local orbit/zoom mutations; open/keep popups from session effects with the right-click anchor; project/hit-test/preview/paint from `sessionView_` (orientation, zoom, snapshot, roles, preview count); invalidate shading on session camera/AV/color changes; keep legacy synthetic branch only when unattached.
- [ ] `src/emission.h`, `src/emission.cpp` -- Forward popup-only effects and repaint to the view from the session present callback without breaking G1 timer/paint tokens or phase signals; add legacy source-color wrapper using the existing adapter so `space-view.cpp` no longer includes/calls Simulation roles.
- [ ] `src/run-controls.h` -- Use the Interaction facade `RunPhase` alias and remove the Simulation forward declaration; verify RunControls behavior unchanged.
- [ ] `src/space-view.cpp` -- Restore popup keyboard focus indicators when a popup regains focus (window/reactivation or focus return) while keeping mouse-focused controls unringed; preserve popup geometry, Escape/outside-click and coexistence rules.
- [ ] `src/session-input-presentation-test.cpp`, `src/session-popup-test.cpp`, `src/space-view-test.cpp`, `src/gui/CMakeLists.txt` -- Add separate topic test sources covering session-backed real Qt event routing, hit targets/overlay consumption, camera parity in all phases, instrumented command path (Start/Pause/AV/N only via session), coherent preview/paint/roles/palette/20% diffuse/grain at DPR 1 and 2, popup accessibility/focus/coexistence, and popup effects; add thin slots in `space-view-test.cpp`.
- [ ] `tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `tests/gui/TESTING.md` -- Add the trusted scope; retire the four G2 exceptions and update inventory/guide with the new selectors and receipts.
- [ ] Commit implementation + scope separately from record-only result/inventory updates; run focused checks, full gates and automated native selectors; record all evidence, owner waiver and unverified human observations in this result.

**Acceptance Criteria:**
- REQ-01: WHEN a desktop pointer or wheel event occurs, the GUI shall resolve its hit target and dispatch a session input so Interaction owns gestures, camera, hit targets and popup requests.
- REQ-02: The GUI shall project with the session's orientation and zoom, and camera/zoom shall respond in every run phase without advancing simulation.
- REQ-03: WHEN the session publishes a view, the GUI shall use that single snapshot and roles for hit testing, preview and paint with no divergent cached state.
- REQ-04: The GUI shall present the ten fixed palette colors in their approved reciprocal pairs.
- REQ-04: WHEN a popup regains keyboard focus, the GUI shall display its focus indicator.
- REQ-04: The GUI shall expose each popup control's approved accessible name and state.
- REQ-04: The GUI shall leave the source popup open when the resolution popup is opened or used.
- REQ-04: The GUI shall render shells with the existing 20% opacity and diffuse light.
- REQ-04: WHILE stopped at frame 0, the GUI shall render the configured preview circles in the chosen color; WHILE running, paused or held, the GUI shall hide them.
- REQ-05: The automated behavior, desktop, Qt-free and applicable native checks shall pass after the adapter switch, with the owner waiver and unverified human observations recorded.
- INV-2: Start, pause, AV and resolution changes made in the GUI shall dispatch through the session with no direct GUI simulation writer.
- INV-1: Session-backed painting shall remain orthographic with shadows disabled and fixed light.

## Implementation Notes

## Plan Change Log

## Review Triage Log

## Design Notes

- Keep one presentation path for session-backed mode (`sessionView_`), with the legacy `orientation_`/`log2Zoom_`/`phase_`/`av_` branch only when `sessionDriver_ == nullptr` so existing synthetic tests and G3 migration stay possible. Do not add a second session or cache a parallel camera.
- Popup effects arrive synchronously from `SessionDriver` dispatch; store the pending right-click anchor on `SpaceView` immediately before dispatch and apply `sourcePopupRequested`/`resolutionPopupRequested` in the present path after publishing the view. Popup-only effects must still reach the view even when `requestRepaint` is false.
- For focus: mouse focus keeps the ring hidden; when a popup control receives focus because the window/popup regains focus (`Qt::ActiveWindowFocusReason` or keyboard focus return), show the existing ring; do not change geometry or add controls.
- `Gui` may keep legacy synthetic setters in G2, but on a session-backed view they must remain inert; G3 removes them and direct Simulation links.

## Verification

**Commands:**
- `./src/compile.sh` && `cmake --build build/space-view --parallel 3` -- expected: desktop targets build.
- `./build/space-view/space-view-test <new-topic-selectors> -platform offscreen` and `QT_SCALE_FACTOR=2` variant -- expected: focused routing, hit, paint, popup/focus/accessibility checks pass at both DPRs.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: eleven Qt-free suites pass while iterating.
- `ctest --test-dir build/space-view --output-on-failure` -- expected: full 13-test desktop suite passes serially (600000 ms timeout, background continuation if needed); do not rerun for receipt-only commits.
- `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` -- expected: Qt-free core gate passes.
- `python3 tests/architecture/test_guards.py --root .`; `tests/architecture/run-local-verification.sh tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json`; `tests/architecture/run-integration-check.sh <same scope>` -- expected: guards, fixtures, scope and isolation rows pass on clean candidate.
- Sequential native automated selectors: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./build/space-view/space-view-test <new session routing/popup selectors and existing popup/native selectors>` -- expected: available native checks pass; record owner waiver and any unverified human observation in result.
- `git diff --exit-code 20d4562d0871191f161df0b6d92b9b5671b08a9c -- src/config.toml` -- expected: no startup-file change.
