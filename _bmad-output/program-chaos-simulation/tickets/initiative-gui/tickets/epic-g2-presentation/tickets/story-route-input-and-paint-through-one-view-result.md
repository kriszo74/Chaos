---
title: 'Route input and paint through one view'
type: feature
ticket: 1
created: '2026-12-29'
status: built
baseline_revision: '20d4562d0871191f161df0b6d92b9b5671b08a9c'
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: true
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
deferred:
  - summary: >-
      Session-backed accessibility tests do not capture QAccessibleAnnouncementEvent
      selection announcements or assert decorative accessible-client exclusion
      beyond the painted pair-preview check.
    evidence: |-
      The palette group/swatch roles/states and close/slider/field accessible names
      and states are covered, and the painted pair preview has no widget. Qt 6.12.1
      in this build exposes no installable update handler for capturing announcement
      events in offscreen tests; real accessibility-bridge announcements remain a
      native human observation covered by the owner waiver.
    location: >-
      src/session-popup-test.cpp
    severity: medium
  - summary: >-
      Allowlist/inventory shared-file changes were executed from pre-recorded G2
      removal triggers without a fresh Integration-owner sign-off in the unattended
      run.
    evidence: |-
      The Integration-owned inventory already records G2 removal triggers for the
      four retired bridge exceptions and the scope records the authorized paths,
      but no separate Integration decision receipt was obtained during unattended
      execution.
    location: >-
      tests/architecture/allowlist.json
    severity: medium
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
- [x] `src/space-view.h`, `src/space-view.cpp` -- In session-backed mode, resolve `HitTarget` (Overlay/Source/Scene) and dispatch `PointerInput`/`WheelInput` through `SessionDriver`; remove local orbit/zoom mutations; open/keep popups from session effects with the right-click anchor; project/hit-test/preview/paint from `sessionView_` (orientation, zoom, snapshot, roles, preview count); invalidate shading on session camera/AV/color changes; keep legacy synthetic branch only when unattached.
- [x] `src/emission.h`, `src/emission.cpp` -- Forward popup-only effects and repaint to the view from the session present callback without breaking G1 timer/paint tokens or phase signals; add legacy source-color wrapper using the existing adapter so `space-view.cpp` no longer includes/calls Simulation roles.
- [x] `src/run-controls.h` -- Use the Interaction facade `RunPhase` alias and remove the Simulation forward declaration; verify RunControls behavior unchanged.
- [x] `src/space-view.cpp` -- Restore popup keyboard focus indicators when a popup regains focus (window/reactivation or focus return) while keeping mouse-focused controls unringed; preserve popup geometry, Escape/outside-click and coexistence rules.
- [x] `src/session-input-presentation-test.cpp`, `src/session-popup-test.cpp`, `src/space-view-test.cpp`, `src/gui/CMakeLists.txt` -- Add separate topic test sources covering session-backed real Qt event routing, hit targets/overlay consumption, camera parity in all phases, instrumented command path (Start/Pause/AV/N only via session), coherent preview/paint/roles/palette/20% diffuse/grain at DPR 1 and 2, popup accessibility/focus/coexistence, and popup effects; add thin slots in `space-view-test.cpp`.
- [x] `tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `tests/gui/TESTING.md` -- Add the trusted scope; retire the four G2 exceptions and update inventory/guide with the new selectors and receipts.
- [x] Commit implementation + scope separately from record-only result/inventory updates; run focused checks, full gates and automated native selectors; record all evidence, owner waiver and unverified human observations in this result.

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

- Switched session-backed `SpaceView` pointer/wheel dispatch, popup effects and projection/hit/preview/paint to the Interaction façade and one `FrameView`; kept the unattached synthetic branch only for existing fixtures until G3.
- Added `EmissionClock` popup-effect forwarding and a legacy source-color adapter so `space-view.cpp` and `run-controls.h` stop naming Simulation roles/operations.
- Added separate topic test sources for session input/presentation and popup accessibility/focus/coexistence, including independent projection/geometry/palette oracles, N/flags Held matrix, min-size resize, overlay hit targets and focus-ring survival.
- Popup accessibility now exposes the palette group/swatch radio roles and checked states plus AV accessible names; restored keyboard focus indicators survive window reactivation while mouse focus stays unringed.
- Retired the four G2 production bridge exceptions and recorded the new trusted task scope; native xcb selectors and full gates were rerun after the review patches.

## Plan Change Log

## Review Triage Log

### 2026-12-29 — Review pass
- verdicts: 36 findings — high 0, medium 15, low 12, false 9, maybe-false 0
- findings:
  - `[medium]` `[patch]` Overlay input bypassed the session edge in tests — added session-backed hit-target/consumption assertions and kept active left drags moving over overlays routed to continue orbit.
  - `[medium]` `[patch]` Zero-wheel bypassed session routing and pixel/horizontal wheel variants were untested — routed all session-backed wheel events through SessionInput and added zero/horizontal/pixel-only/angle assertions.
  - `[low]` `[patch]` Degenerate-pointer test had no active gesture — press before the NaN move and assert the gesture and image are unchanged.
  - `[medium]` `[patch]` Timer-token preservation was vacuous — added a live pending wake token/armed timer preservation test under orbit and wheel.
  - `[low]` `[patch]` Held camera case never asserted Held — assert the Held phase and frame from the virtual advance.
  - `[medium]` `[patch]` Coherent presentation omitted the N/flags matrix — added N {1,2,5,10} x alternating/complementary Held-600 endpoint role counts, covering-shell check and independent oracle.
  - `[low]` `[patch]` Opacity/diffuse assertions were too loose — added an independent 20%-alpha/fixed-light expected pixel oracle.
  - `[medium]` `[patch]` Session-backed INV-1 checks were missing — matrix now asserts orthographic depth parity, shadows disabled and fixed light (4,6,8).
  - `[false]` `[reject]` Focus-indicator coverage limited to swatches/segments — approved UX specifies custom rings only for palette swatches and resolution segments; close/slider/field keep existing native/stylesheet behavior and G2 must not add new UX.
  - `[false]` `[reject]` Window reactivation used direct focus events — ActiveWindowFocusReason FocusIn/FocusOut are the exact Qt activation/deactivation events and exercise the same handlers; the native human observation is covered by the owner waiver.
  - `[medium]` `[patch]` Accessibility oracle used production palette and states were uncovered — replaced with a literal approved palette table, added palette group/swatch radio roles and checked states, close/slider/field names/states, and palette accessible factory roles plus AV accessible names.
  - `[low]` `[patch]` New architecture exceptions were over-broad — trimmed both test-only exceptions to actually referenced headers/symbols.
  - `[low]` `[patch]` Dead initialImage and unused test helpers — removed unused aliases/config/helper and assert image stability around invalid input.
  - `[low]` `[reject]` Duplicated test helpers and bundled scenarios — small test-only duplication in separate ticket-required topic sources; extraction adds shared support without protecting a demonstrated fault.
  - `[false]` `[reject]` Result document looked stale with no evidence — the review snapshot predates Finalize; Auto Run Result is written after triage and has no code defect.
  - `[low]` `[patch]` Non-finite pointer coordinates could reach hitTargetAt — added finite guards returning Scene for non-finite positions.
  - `[low]` `[patch]` Non-finite right-press could store an invalid popup anchor — finite guard now clears pendingResolutionAnchor_ instead.
  - `[medium]` `[patch]` Active left drag over overlays stalled orbit — left-button Move over Overlay now routes as Scene so the active gesture continues; release/source-click behavior stays intact.
  - `[medium]` `[patch]` Session-backed right-click placement was untested — added above/below/edge-clamp anchor placement assertions through EmissionClock.
  - `[medium]` `[patch]` Overlay classification was bypassed by tests — added events reaching SpaceView over controls and an open popup proving right-click ignore and no-orbit left drag consumption.
  - `[low]` `[patch]` Keyboard-action clearing of mouseFocused_ was untested — added mouse-click then Space/Return then ActiveWindowFocusReason ring-survival checks for a swatch and a segment.
  - `[medium]` `[patch]` Pixel-only wheel conversion was untested — added pixel-only wheel zoom assertions with unchanged simulation frame/revision/phase.
  - `[low]` `[patch]` Unused test definitions and aliases — cleaned up both new test sources.
  - `[low]` `[patch]` Degenerate move did not run with an active drag — press-before-NaN test now verifies the active gesture is untouched.
  - `[low]` `[patch]` Live EmissionClock adapter chain under-tested — extended the command-path test with EmissionClock AV/N edits as well as run controls.
  - `[false]` `[reject]` Native focus surface used synthetic events — direct ActiveWindowFocusReason events exercise the production handlers; real visual native observation is waived by the recorded owner decision.
  - `[medium]` `[patch]` Test expectations used the implementation as their own oracle — added independent quaternion projection, expected wave/role formulas and literal palette oracles.
  - `[false]` `[reject]` Strict one-source reading challenged mirrored fields/legacy branch — production session-backed presentation reads one FrameView; the unattached legacy branch remains only for existing fixtures until G3 per migration order.
  - `[false]` `[reject]` Gate/evidence surface was absent from the diff — the review snapshot predates Finalize; the Auto Run Result records the gate outcomes, waiver and S0 mapping.
  - `[medium]` `[patch]` Minimum-size session-backed popup checks were missing — added resize from larger to minimum with 8 px inset, controls/source clear and popup controls reachable.
  - `[false]` `[reject]` Focus survival synthetic test and missing parent repaint — ActiveWindowFocusReason events match Qt activation semantics and the early return only occurs when ring visibility is unchanged, so no repaint path is missing.
  - `[medium]` `[defer]` Selection announcements/decorative a11y not fully tested — palette roles/states and non-widget pair-preview checks added; announcement-event capture has no observable hook in this Qt offscreen build and is recorded as deferred.
  - `[medium]` `[patch]` Test oracle repeated production helpers — replaced with independent spec formulas and literal approved palette values.
  - `[medium]` `[defer]` Allowlist/inventory changes lacked a fresh Integration sign-off — executed pre-recorded Integration removal triggers; recorded as deferred for Integration owner confirmation.
  - `[false]` `[reject]` Separate test sources violated the GUI guide — the ticket verification table explicitly requires new GUI checks in separate topic sources; the guide was updated and session-driver-test is existing precedent.
  - `[false]` `[reject]` Native X11 check was not recorded in the diff — native xcb selectors passed 14/14 in step 3 and the owner waiver is in ticket notes; Auto Run Result records them at Finalize.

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

## Auto Run Result

Status: built
Summary: Session-backed `SpaceView` now resolves Qt hit targets and dispatches pointer/wheel events and popup effects through the Interaction `Session`/`SessionDriver`, projects/hit-tests/renders previews and shells from one `FrameView`, exposes approved popup accessibility roles/states and restored keyboard focus indicators, and preserves popup coexistence, palette, 20% diffuse shells and preview visibility. The unattached legacy synthetic branch remains only for existing fixtures until G3.
Files changed:
- `src/space-view.h`, `src/space-view.cpp` — session-backed input dispatch, one-view projection/hit/preview/paint, popup effects, focus indicators and palette/AV accessibility.
- `src/emission.h`, `src/emission.cpp` — session present callback forwards popup effects and legacy source-color adapter.
- `src/run-controls.h` — Interaction facade `RunPhase` alias.
- `src/gui/CMakeLists.txt`, `src/space-view-test.cpp` — register and dispatch the new topic test sources.
- `src/session-input-presentation-test.cpp`, `src/session-popup-test.cpp` — session-backed input/presentation, matrix, accessibility/focus and coexistence tests.
- `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json` — retire G2 bridge exceptions, add trimmed test-only exceptions, record scope/policy.
- `tests/gui/TESTING.md` — document new selectors and process-isolated native check procedure.
Review findings breakdown: 36 findings triaged — 24 patched (13 medium, 11 low), 2 deferred (medium), 10 rejected (9 false, 1 low). No high findings. Deferred items are the unobserved `QAccessibleAnnouncementEvent` capture and the missing fresh Integration-owner sign-off for shared allowlist/inventory edits; rejected findings and their refutations are recorded in the Review Triage Log.
Follow-up review recommendation: true — the patched palette/AV accessible roles and the new independent projection/rendering oracle in `sessionCoherentPresentationTest` should get a second audit against the UX/architecture contracts; defers and false findings remain as logged.
Verification performed:
- `./src/compile.sh` and `cmake --build build/space-view --parallel 3` passed at `555b15516c0a1bf2e43ff416d5be30a39a097681`.
- Focused new selectors `sessionInputRoutingTest sessionCameraPhasesTest sessionCommandPathTest sessionCoherentPresentationTest sessionPopupAccessibilityFocusTest sessionPopupEffectsCoexistenceTest` passed 8/8 at DPR 1 and DPR 2 offscreen; related legacy selectors also passed at both DPRs.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` passed 11/11; fresh Qt-free core gate at `build/chaos-core` passed 11/11 in 83.88 s.
- Full desktop `ctest --test-dir build/space-view --output-on-failure` passed 13/13 in 715.03 s at the final revision (an earlier pre-patch run at `f36d48d` passed 13/13 in 668.84 s; one intermediate integration attempt flaked on the pre-existing `delayedRendering` timing tolerance, passed in isolation, and the clean-candidate rerun passed).
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json` passed: 125/125 fixtures and scope check; `run-integration-check.sh` passed at `555b155` with isolation rows simulation 7 suites, interaction 3 suites, GUI 2 suites; planned Tools/Source Interaction rows skipped.
- Native xcb automated selectors passed 12/12 sequentially in process-isolated runs (using repo runtime `LD_LIBRARY_PATH`): `resolutionPopupLayoutAndAccessibility`, `resolutionPopupCoexistence`, `resolutionPopupControlsAndMinimumView`, `resolutionPopupKeyboardAndDismissal`, `resizeKeepsSourceAndControlsAccessible`, `colorControlKeyboardAndDirtyAv`, `sessionInputRoutingTest`, `sessionCameraPhasesTest`, `sessionCommandPathTest`, `sessionCoherentPresentationTest`, `sessionPopupAccessibilityFocusTest`, `sessionPopupEffectsCoexistenceTest`.
- `git diff --exit-code 20d4562d0871191f161df0b6d92b9b5671b08a9c -- src/config.toml` passed.
- S0 inventory mapping: input/hit/overlay checks map to S0 `previewAndGestures`, `sourcePopup`, `resolutionPopupRightClickPlacement`, `resolutionPopupCoexistence`; camera checks map to `projectedMotion`, `wheelDirectionAndLimits`, `orbitThroughVerticalAndRestart`, `cameraEngineParity`; command-path checks map to `runControls`, `stopResetsAndRetainsState`, `pauseAndResumeControls`, `sourcePopup`, `resolutionPopupSelectionPreservesState`; coherent presentation checks map to `translucentSurfaces`, `alternatingBoundariesGapsAndMotion`, `heldEndpointColorComposition` and palette/held visual rows; popup accessibility/focus/coexistence checks map to `popupColorControl`, `colorControlKeyboardAndDirtyAv`, `resolutionPopupLayoutAndAccessibility`, `resolutionPopupKeyboardAndDismissal`, `resolutionPopupCoexistence`, `resolutionPopupControlsAndMinimumView`, `clampPopupKeepsControlsAccessible` and `resizeKeepsSourceAndControlsAccessible`. Native observations map to the same S0 native popup/input rows.
Residual risks:
- **Owner waiver (2026-12-29):** separate human native observations for unattended execution are waived. Automated native selectors passed, but human visual/screen-reader observations (including real window-reactivation appearance and screen-reader announcements) remain **NOT VERIFIED**; this waiver is not a passing human observation.
- Qt's accessible-interface cache can reuse stale interface entries when multiple window tests run in one native xcb process; automated native checks are therefore run one selector per process (documented in `tests/gui/TESTING.md`). Offscreen CI runs both DPR suites in one process and passed.
- Deferred medium items remain as recorded in frontmatter: announcement-event capture and fresh Integration-owner confirmation of shared-file changes.
