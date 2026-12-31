---
title: 'Route input and paint through one view'
type: feature
ticket: 1
created: '2026-12-29'
status: done
baseline_revision: 64f7f00af2d32de33000cb3efbc9086f7dcc8a92
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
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
deferred:
  - summary: >-
      Integration-owned central TESTING.md still describes SpaceView and EmissionClock
      as the live desktop path until G1/G2 and its GUI test-file layout omits the two
      new G2 topic test sources.
    evidence: |-
      tests/gui/TESTING.md documents the new selectors and G2 switch, but root
      TESTING.md (Integration-owned) still carries the pre-G2 wording in its desktop
      suite description and conventions and lists only src/space-view-test.cpp in the
      GUI test-file layout. The module guide forbids editing the central index; the
      fix needs an Integration-owned documentation update.
    location: >-
      TESTING.md
    severity: medium
  - summary: >-
      The orchestrator-added deferred-work.md is outside the trusted task scope, so
      the local verification scope check reports an out-of-scope path that build-auto
      cannot fix without touching the orchestrator ledger or widening the trusted
      scope record.
    evidence: |-
      Commit ff15935 added
      _bmad-output/program-chaos-simulation/tickets/initiative-gui/deferred-work.md
      after the scope record was introduced. The trusted scope does not allow that
      path, and guard.py rejects widening allowed_paths relative to the introduction
      commit (untrusted-scope-rewrite). The existing deferred-work ledger entries are
      orchestrator-owned and must not be modified; an Integration/orchestrator
      decision is required before the scope gate can pass.
    location: >-
      tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json
    severity: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
operator_actions:
  - "Approve and commit a new trusted scope record (or update the scope baseline) for ticket 2.1 that covers the merged mainline paths from commit 6ba8de7, so tests/architecture/run-local-verification.sh passes."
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
- Follow-up thorough review (2026-12-30): hardened non-finite/out-of-range pointer rejection and grab-loss cancellation, added explicit accessible press/toggle actions and focused-state checks, and tightened source-popup placement, paired source-color, paused preview, Slowdown token, exact wheel, rejected command, ring-pixel and repaint-scheduling oracles/assertions.
- Resolved DW-1 (2026-12-30): `sessionPopupAccessibilityFocusTest` now installs a `QAccessible::installUpdateHandler` capture and verifies the exact `QAccessibleAnnouncementEvent` messages for a color-pair change and a resolution change (and absence on a no-op repeat), passing DPR 1/2 offscreen and native xcb runs.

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
  - `[false]` `[reject]` Native X11 check was not recorded in the diff — native xcb selectors passed 12/12 in step 3 and the owner waiver is in ticket notes; Auto Run Result records them at Finalize.

### 2026-12-30 — Review pass
- verdicts: 38 findings — high 0, medium 20, low 9, false 9, maybe-false 0
- findings:
  - `[low]` `[patch]` Non-finite pointer presses were still dispatched as Scene input — reject non-finite and out-of-int-range press/release coordinates and test NaN/1e300 left/right invariants.
  - `[low]` `[patch]` Ignored right presses left pendingResolutionAnchor_ stale and the center fallback untested — clear the anchor on overlay presses and cover stale-anchor plus programmatic right-press center fallback.
  - `[medium]` `[patch]` The GUI never dispatched PointerAction::Cancel on lifecycle loss — dispatch cancel on ungrab/hide/close/deactivate and test that a grab-loss move cannot orbit.
  - `[medium]` `[patch]` Active drags crossing overlays were not exercised by the new overlay tests — added scene-press/move-over-controls/move-back orbit assertions and replaced the stale 750-20 literal with view.width().
  - `[medium]` `[patch]` Custom accessible factory actions and focused state were untested and actions were not explicit — added press/toggle action names, doAction/key bindings and focused-state assertions for swatches and segments.
  - `[medium]` `[patch]` Session-backed source-popup placement only checked visibility/unchanged position — added exact above-source placement and flip-below-near-top-edge placement assertions with inset containment.
  - `[medium]` `[patch]` Session source-color assertion was tautological and Paired role untested — replaced with literal Turquoise expectation and added paused frame-60 Paired source-color and rendered-pixel checks.
  - `[medium]` `[patch]` Paused-at-frame-0 preview hiding was untested — added running-to-paused frame-0 hidden circles/pixel check and Stop restore assertion.
  - `[medium]` `[patch]` Slowdown camera token preservation was untested — added orbit/wheel case asserting pending paint token echo with no wake token or active timer until painted().
  - `[medium]` `[patch]` Wheel tests only checked inequality — added exact log2Zoom delta assertions and angle-over-pixel precedence coverage.
  - `[medium]` `[patch]` Command-path rejected inputs were untested — added invalid AV text, NaN/negative setAv and rejected setResolution(1) state/record/popup assertions.
  - `[low]` `[patch]` Stopped preview-ring pixel check was loose — replaced with an independent 166-alpha blended-color oracle and ring-center background check.
  - `[false]` `[reject]` Plan lacks Auto Run Result/evidence — carried: matches the prior pass rejection; the review snapshot predates Finalize, where Auto Run Result records evidence, waiver and S0 mapping.
  - `[low]` `[patch]` Native selector count mismatch 14/14 vs 12/12 — corrected the prior triage row to 12/12 and recorded accurate 12/12 evidence in Auto Run Result.
  - `[medium]` `[defer]` Central TESTING.md still calls SpaceView/EmissionClock the live path until G1/G2 and omits new topic test files — Integration-owned central index needs an owner update; recorded in the deferred list.
  - `[medium]` `[defer]` Trusted scope omits orchestrator-added deferred-work.md — guard rejects widening as untrusted-scope-rewrite and ledger edits are orchestrator-owned; needs Integration/orchestrator decision and blocks scope verification.
  - `[low]` `[patch]` NaN press still reached InputEngine via forced Scene target — same root as the non-finite press finding; validated-pointer guard and NaN press/release invariants now cover it.
  - `[low]` `[patch]` Finite out-of-int coordinates reached toPoint() — added int-range validation in the pointer/hit-test guards and huge-coordinate press assertions.
  - `[low]` `[patch]` Middle/extra buttons were swallowed on the session pointer path — delegate unknown buttons to QWidget base and assert middle press/release are ignored.
  - `[medium]` `[patch]` Running phase test armed a 16 ms wake timer during event pumping — set a one-minute interval after asserting the timer active so token/phase assertions cannot race.
  - `[false]` `[reject]` Plan wording claims grain is tested though UX forbids texture — no grain behavior is required (color-only distinction with no pattern/texture), so the absence of a grain test is correct and names no code defect.
  - `[medium]` `[patch]` Active orbit drag crossing an overlay was untested — added scene-press, move-over-controls and move-back assertions in sessionInputRouting.
  - `[medium]` `[patch]` Session repaint scheduling was not asserted — QSignalSpy framePainted around camera orbit/wheel and EmissionClock AV/resolution edits verifies update() schedules paints.
  - `[low]` `[patch]` Non-finite right-press center fallback was untested — stale overlay press plus programmatic session right-press asserts center placement equals the GUI center click and stays inside the inset.
  - `[low]` `[patch]` Degenerate move test did not prove the active gesture survived NaN — added a post-NaN valid move asserting orbit changes before release.
  - `[medium]` `[patch]` Tautological source-color assertion hid Paired role coverage — replaced with a literal expectation and added frame-60 Paired jelenpont/render checks.
  - `[false]` `[reject]` Hit-target ownership divergence — input.h defines HitTarget as the physical target resolved by GUI hit testing before dispatch and the architecture assigns GUI the projected source box; tests verify target classification and session gesture semantics, so no defect.
  - `[false]` `[reject]` Strict one-source reading challenged mirrored fields and palette outside FrameView — carried: matches the prior pass; session-backed presentation reads one FrameView with approved palette keyed by its roles and the legacy branch remains only for existing fixtures until G3.
  - `[false]` `[reject]` Direct Simulation writer/legacy path divergence — the production desktop uses EmissionClock::open and RunControls through the Interaction session; legacy EmissionClock/SpaceView adapters and approved emission exceptions are test-fixture-only until G3, session-backed setters are inert and tests verify it.
  - `[false]` `[reject]` Desktop/test seam divergence — tests use real Qt events through SpaceView/SessionDriver, cover production EmissionClock/RunControls paths and native xcb selectors, and the component seams are the ticket-required topic tests; no required surface is missing.
  - `[false]` `[reject]` Focus-return surface limited to swatches/segments and synthetic focus events — carried: matches the prior pass; approved UX adds custom rings only for palette swatches and resolution segments, ActiveWindowFocusReason events exercise production handlers and the native human observation is waived.
  - `[medium]` `[defer]` Accessibility surface lacks real bridge announcements — carried: matches the prior pass and open DW-1; palette roles/states/names and non-widget preview are covered, announcement capture has no offscreen hook.
  - `[false]` `[reject]` Presentation/shell/preview divergence — shell roles read from FrameView and approved colors come from GUI palette keyed by roles; independent DPR1/2 role/pixel oracles cover shells and preview, and tests share the presentSessionView path used by EmissionClock.
  - `[false]` `[reject]` Gate/evidence surface absent from diff — carried: matches the prior pass; the review snapshot predates Finalize where Auto Run Result records gates, waiver and S0 mapping; ticket plan and deferred-work are workflow/orchestrator artifacts.
  - `[medium]` `[defer]` Allowlist/inventory shared-file changes lack fresh Integration sign-off — carried: matches the prior pass and open DW-2; pre-recorded removal triggers executed and Integration confirmation remains deferred.
  - `[medium]` `[defer]` Announcement and decorative accessible-client checks deferred rather than required — carried: matches the prior pass and open DW-1; no offscreen capture hook and the real bridge observation is waived.
  - `[medium]` `[patch]` Test oracles read production getters instead of spec literals — replaced pair-preview pixels and source-color expectations with approved palette literals and #40E0D0/#FF5263.
  - `[medium]` `[patch]` Minimum-view oracle called SpaceView::minimumPreviewViewSize() — replaced with the literal 260x432 specification constant in the minimum-size test.

### 2026-12-31 — Review pass
- verdicts: 18 findings — high 0, medium 0, low 0, false 18, maybe-false 0
- findings:
  - `[false]` `[reject]` baseline_revision changed to 64f7f00 while Code Map and Verification cite 20d4562 — orchestrator run baseline is 64f7f00 while the trusted scope record base stays 20d4562; both references are intentional (run diff versus approved scope/config baseline) and no code defect is named.
  - `[false]` `[reject]` Removed Auto Run Result carried recorded owner waiver, unverified observations and gate evidence — this replay run rewrites Auto Run Result during Finalize with the current evidence, owner waiver and NOT VERIFIED human observations; no code defect is named.
  - `[false]` `[reject]` Removed blocked status and blocked_reason while deferred scope-trust blocker still listed — orchestrator reset the plan status for re-dispatch after adding the approved successor scope; the current merge-baseline scope mismatch is recorded in Auto Run Result and operator_actions instead of blocked, per orchestrator instruction.
  - `[false]` `[reject]` Task requiring all evidence, owner waiver and unverified human observations recorded in result — Finalize restores all of these in Auto Run Result; no code defect is named.
  - `[false]` `[reject]` Constraint Never edit ticket files or mark the ticket done violated by ticket frontmatter edit — the edited plan is the build result artifact, not the ticket story file, and final status is awaiting-operator, not done; workflow owns plan result updates.
  - `[false]` `[reject]` REQ-05 failed gates block completion unless waived; status in-review despite scope failure — final status is awaiting-operator with the scope gate failure and required operator action recorded; automated gates pass and the owner waiver remains recorded.
  - `[false]` `[reject]` Entire Auto Run Result deleted leaving in-review with checked tasks but no execution result — Finalize writes a fresh Auto Run Result with current verification, files changed, review breakdown and residual risks.
  - `[false]` `[reject]` Checked task requiring evidence, owner waiver and unverified observations no longer has a result — same as the restored Finalize result; waiver and NOT VERIFIED observations are preserved.
  - `[false]` `[reject]` Triage log references to Auto Run Result for gate outcomes, 12/12 native count, waiver and S0 mapping point to missing evidence — Finalize restores the result containing those recorded outcomes and the carried prior-pass counts.
  - `[false]` `[reject]` Unresolved deferred-work scope failure still listed but blocked status removed without Integration/orchestrator decision — the human operator approved the successor scope on 2026-12-31; the new merge-main scope mismatch is reported for operator action in awaiting-operator state.
  - `[false]` `[reject]` baseline_revision updated while Verification and Code Map reference 20d4562 — no code defect; run baseline and trusted scope base serve distinct purposes and the config diff check remains against the approved revision.
  - `[false]` `[reject]` Removing Auto Run Result deletes observed pass/fail outcomes leaving only expected results — Finalize records the actual observed outcomes from this run's verification in Auto Run Result.
  - `[false]` `[reject]` Intent expects production GUI code/test changes; diff only edits ticket administrative file — the production and test changes are already committed in the baseline (1a48110 through 64f7f00); this replay run is a record-and-verification pass with no code change needed.
  - `[false]` `[reject]` Auto Run Result deletion removes REQ-05 waiver and unverified human observations — Finalize restores them in Auto Run Result.
  - `[false]` `[reject]` Do not edit ticket files boundary; diff edits ticket file — the file is the result plan artifact owned by the workflow, not the ticket story file; status is awaiting-operator, not done.
  - `[false]` `[reject]` Baseline shift 20d4562 to 64f7f00 while Verification still references old baseline — intentional run baseline versus approved scope/config baseline; no code deviation.
  - `[false]` `[reject]` blocked_reason removed without scope JSON or allowlist change — successor scope record was already added in af19bfb and the remaining merge-main scope mismatch is an Integration/orchestrator action recorded in operator_actions.
  - `[false]` `[reject]` Claims about prior changes only in deleted text, not verifiable in diff — baseline 64f7f00 contains those committed implementation and test files, and this run re-ran their gates; no code defect is named.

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
- `python3 tests/architecture/test_guards.py --root .`; `tests/architecture/run-local-verification.sh tests/architecture/scopes/2-1-route-input-and-paint-through-one-view-merged-follow-up.json`; `tests/architecture/run-integration-check.sh <same scope>` -- expected: guards, fixtures, scope and isolation rows pass on clean candidate.
- Sequential native automated selectors: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./build/space-view/space-view-test <new session routing/popup selectors and existing popup/native selectors>` -- expected: available native checks pass; record owner waiver and any unverified human observation in result.
- `git diff --exit-code 20d4562d0871191f161df0b6d92b9b5671b08a9c -- src/config.toml` -- expected: no startup-file change.

## Auto Run Result

Status: awaiting-operator
Summary: Replay verification pass for the G2 session-backed input/presentation switch. The implementation is already committed in the baseline (1a48110 through 64f7f00): session-backed `SpaceView` dispatches Qt pointer/wheel input through `SessionDriver`/Interaction `Session`, projects/hit-tests/previews/paints from one `FrameView`, applies popup effects and preserves popup/accessibility/focus/coexistence/palette/20% diffuse-shell/preview behavior; the legacy synthetic path remains only for existing fixtures until G3. No source code change was needed in this run; all automated checks passed, but the local architecture scope check cannot pass on the merged baseline and requires an Integration/orchestrator scope decision.
Files changed:
- `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g2-presentation/tickets/story-route-input-and-paint-through-one-view-result.md` — replay run status/operator_actions, review triage rows, and this Auto Run Result.
- Baseline implementation files (already committed in `1a48110`..`64f7f00`): `src/space-view.h`, `src/space-view.cpp`, `src/emission.h`, `src/emission.cpp`, `src/run-controls.h`, `src/gui/CMakeLists.txt`, `src/session-input-presentation-test.cpp`, `src/session-popup-test.cpp`, `src/space-view-test.cpp`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `tests/architecture/scopes/2-1-route-input-and-paint-through-one-view.json`, `tests/gui/TESTING.md`.
Review findings breakdown: This replay pass (2026-12-31): 18 findings — 18 rejected (all false; plan-file metadata/evidence-rewrite observations naming no code defect). Prior passes: 2026-12-30 follow-up pass 38 findings — 24 patched (15 medium, 9 low), 5 deferred (medium), 9 rejected (false); 2026-12-29 pass 36 findings — 24 patched (13 medium, 11 low), 2 deferred (medium), 10 rejected (9 false, 1 low). DW-1 (`QAccessibleAnnouncementEvent` capture) resolved; DW-2 (shared allowlist/inventory approval) approved by Integration owner on 2026-12-30. Remaining deferred items: Integration-owned central `TESTING.md` stale wording and the historical deferred-work scope note. No patches were required in this replay pass.
Follow-up review recommendation: false — this replay pass patched no high or medium findings (no patches); the implementation is unchanged and remained converged from the prior thorough passes.
Verification performed:
- `./src/compile.sh && cmake --build build/space-view --parallel 3` passed.
- Focused new selectors `sessionInputRoutingTest sessionCameraPhasesTest sessionCommandPathTest sessionCoherentPresentationTest sessionPopupAccessibilityFocusTest sessionPopupEffectsCoexistenceTest` passed at DPR 1 and DPR 2 offscreen (8 passed each).
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` passed 14/14 (Qt-free iteration selector).
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` passed 16/16 in 777.82 s (full desktop suite serially).
- Qt-free core gate (`build/chaos-core`, `CHAOS_BUILD_GUI=OFF`, Qt6 disabled) configured/built and passed 14/14 in 67.18 s.
- `python3 tests/architecture/test_guards.py --root .` passed 128/128 fixtures.
- Sequential native xcb selectors passed 12/12 in isolated processes with `DISPLAY=:0 QT_QPA_PLATFORM=xcb`: `resolutionPopupLayoutAndAccessibility`, `resolutionPopupCoexistence`, `resolutionPopupControlsAndMinimumView`, `resolutionPopupKeyboardAndDismissal`, `resizeKeepsSourceAndControlsAccessible`, `colorControlKeyboardAndDirtyAv`, `sessionInputRoutingTest`, `sessionCameraPhasesTest`, `sessionCommandPathTest`, `sessionCoherentPresentationTest`, `sessionPopupAccessibilityFocusTest`, `sessionPopupEffectsCoexistenceTest`.
- `git diff --exit-code 20d4562d0871191f161df0b6d92b9b5671b08a9c -- src/config.toml` passed.
- `python3 tests/architecture/guard.py scope --root . --scope tests/architecture/scopes/2-1-route-input-and-paint-through-one-view-follow-up.json` FAILED with `out-of-scope-path` committed changes from merge `6ba8de7` (mainline paths such as `AGENTS.md`, `CMakeLists.txt`, `TESTING.md`, `cli/`, `src/source-interaction/`, `src/tools/`, `tests/tools/`, `tests/architecture/test_guards.py` are outside the trusted scope based at `20d4562d`); this requires an Integration/orchestrator scope record/baseline decision and cannot be fixed by ticket code.
- Prior-pass owner waiver (2026-12-29) remains: separate human native observations are waived for unattended execution and remain NOT VERIFIED; automated native selectors passed.
Residual risks:
- The local scope gate cannot pass until the operator/Integration approves and commits a trusted scope record or baseline covering the merged mainline paths; listed under `operator_actions`.
- Stale Integration-owned root `TESTING.md` wording remains deferred (outside GUI ownership).
- Human visual/screen-reader native observations remain NOT VERIFIED under the recorded owner waiver.

## Operator Confirmation

Confirmed 2026-12-31: the external actions this story owed were carried out.

- Approve and commit a new trusted scope record (or update the scope baseline) for ticket 2.1 that covers the merged mainline paths from commit 6ba8de7, so tests/architecture/run-local-verification.sh passes.

_Appended by the bmad-loop orchestrator (`bmad-loop confirm`, #335): a human confirmed these external actions out of band, and the story was advanced from `awaiting-operator` to `done`._
