---
title: 'Remove legacy writers after parity'
type: feature
ticket: 1
created: '2026-12-31'
status: done
baseline_revision: '078fb1d172f781a5a2c604ebbd44d9c9603ede84'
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
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg
  - src/interaction/include/chaos/interaction/session.h
  - tests/architecture/inventory.md
  - tests/gui/TESTING.md
warnings: [oversized]
deferred:
  - summary: >-
      Integration-owner approval for the G3 shared allowlist, inventory and trusted scope changes is not recorded in this unattended run.
    evidence: |-
      tests/architecture/allowlist.json, tests/architecture/inventory.md and tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json are Integration-owned shared policy paths; TESTING.md requires an Integration decision. The scope records GUI module-owner approval and the new test-only exception records GUI test-owner approval, but no human Integration decision was available; the check remains an operator action.
    location: tests/architecture/allowlist.json
    severity: medium
operator_actions:
  - 'Record the Integration decision approving the G3 shared tests/architecture/allowlist.json, tests/architecture/inventory.md and trusted scope changes on candidate commit 03559e58d6200c349aa33a2b74e36ab1ec0b8d2f.'
  - 'Confirm the separate reviewer audit of the G3 production no-caller search and previous-green recovery rehearsal evidence before closure.'
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05; INV-1, INV-2, INV-3

**Problem:** The desktop still exposes legacy frame/phase writers, redundant presentation fields, and a compiled legacy emission adapter that includes and calls Simulation directly. Existing Qt tests depend on those writers and the legacy `EmissionClock` constructor, and the GUI links `chaos-simulation` directly.

**Approach:** Make `SpaceView` render and accept input only from the attached Interaction `SessionDriver` view, reduce `EmissionClock` to the session-backed `open` adapter, migrate Qt tests to fresh-session/synthetic-view fixtures with independent oracle helpers, remove all direct GUI→Simulation links/includes/references and bridge exceptions, and verify caller proof, recovery rehearsal, and fresh gates.

## Boundaries & Constraints

**Always:** INV-1: orthographic projection with shadows disabled and fixed light; INV-2: only the Interaction session writes run state, and Start/Pause/Stop/AV/resolution changes dispatch through it; INV-3: orbit and zoom remain usable in every run phase without advancing simulation. Preserve all existing focused selectors, both DPR registrations, probe/config lookup, popup/accessibility/focus behavior, and rendered-surface assertions.

**Never:** relocate GUI files (M1), change approved UX/popup geometry, add controls or production simulation APIs, weaken or delete assertions to clear a guard, add a production exception, or update the ticket plan status. Do not edit protected root docs; append any central `TESTING.md` proposal to `PROPOSALS.md`.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01 | Synthetic/fresh-session fixture | Frame/phase/AV/resolution/alternating/complementary/preview combinations | Isolated view or fresh `Session` produces the requested state without mutating a live run; all mapped desktop selectors still run | Invalid AV/unknown resolution preserve prior view/session state |
| REQ-02, INV-2 | Legacy writer removal | No-session view or attached session receiving pointer/wheel/commands/popup edits | No legacy `setSimulationFrame`/`setPhase` or local state writer exists; all run changes go through `SessionDriver`; view reflects the presented `FrameView` | Detached view ignores writes/input safely; rejected session commands leave state unchanged |
| REQ-03 | Production caller proof | Full GUI source/include/link scan and configured target graph | Zero GUI includes, qualified references, declarations, calls, or links to Simulation; no production Simulation bridge exceptions | Guard reports zero violations and unused exceptions fail |
| REQ-04 | Recovery rehearsal and gates | Fresh isolated previous-green checkout at baseline, then final candidate | Baseline build and affected automated desktop/native checks pass; rehearsal recorded; owner waiver and unverified human observations recorded separately | Any failed/unavailable required automated gate blocks closure; human observations remain NOT VERIFIED |
| REQ-05, INV-1, INV-3 | Behavior and dependency gates | Final candidate with Tools disabled/enabled matrix, both DPRs, Qt-free core, native selectors | All automated behavior, dependency, scope, and native checks pass; orthographic view and phase-independent camera/zoom remain intact | Missing/expired exception, link, or failed selector blocks completion |

</intent-contract>

## Code Map

- `src/emission.h`, `src/emission.cpp` -- remove legacy Simulation includes/aliases/geometry/role/startup/schedule wrappers and the legacy `EmissionClock` constructor/fields/timer path; keep only `EmissionClock::open`/`SessionDriver` adapter, phase/handling getters, signals, and Interaction-facade types.
- `src/space-view.h`, `src/space-view.cpp` -- remove legacy frame/phase/preview/AV/resolution/alternating/complementary fields, setters, legacy presentation/input branches and Simulation-shaped helpers; derive getters, projection, hit testing, preview and paint only from the attached `FrameView`; keep popups/accessibility/focus geometry and `SessionDriver` input effects.
- `src/main.cpp`, `src/run-controls.h`, `src/run-controls.cpp` -- audit and retain Interaction-facade-only callers (`EmissionClock::open`, probe setters/getters, run controls); no direct Simulation access.
- `src/gui/CMakeLists.txt` -- remove `chaos-simulation` from `space-view` links and remove the redundant direct `chaos-interaction` link from `space-view-test` (it links through `space-view` public usage requirements).
- `src/space-view-test.cpp` -- replace direct Simulation includes/references with test-local independent geometry/role/startup helpers using the Interaction facade; add a fresh-session fixture view that deterministically reaches target frame/phase/config via virtual monotonic wake times, records/replays camera inputs across rebuilds, and keeps all selectors and assertions; rewrite adapter-named selectors against the public Interaction seam.
- `src/session-driver-test.cpp`, `src/session-input-presentation-test.cpp`, `src/session-popup-test.cpp` -- remove the legacy setter-inert checks and migrate all legacy `EmissionClock` constructions to `EmissionClock::open` config bytes.
- `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json` -- retire all five GUI→Simulation production exceptions and the obsolete test-only Simulation/link exceptions, add only the named Interaction fixture test exception/retirement trigger if references require it, record the G3 receipt, and create the trusted scope based at the baseline revision.
- `tests/gui/TESTING.md`, `PROPOSALS.md`, `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g3-cleanup/tickets/story-remove-legacy-writers-after-parity-result.md` -- update the GUI guide, append any protected central-index proposal, and record S0 inventory, caller proof, rehearsal, gates, waiver, and result evidence.

## Tasks & Acceptance

**Execution:**
- [x] `src/emission.h`, `src/emission.cpp`, `src/main.cpp`, `src/run-controls.*`, `src/gui/CMakeLists.txt` -- remove legacy adapter/writers and direct Simulation link/includes/calls while preserving session-backed clock, controls, probe and behavior.
- [x] `src/space-view.h`, `src/space-view.cpp` -- make the attached `FrameView`/`SessionDriver` the sole presentation/input source, remove redundant fields and legacy writers, and preserve INV-1/2/3 plus popup/accessibility behavior.
- [x] `src/space-view-test.cpp`, `src/session-*.cpp` -- migrate every legacy test call to isolated synthetic-view/fresh-session fixtures with independent oracle formulas and session-backed clock config; preserve every selector, assertion, both DPRs and probe/config lookup.
- [x] `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json`, `tests/gui/TESTING.md`, `PROPOSALS.md` -- record caller proof, retire expired exceptions, update guides/proposals, and keep the trusted scope complete from the start.
- [x] Run focused/Qt-free/guard checks, rehearse the fresh previous-green baseline checkout, run automated native selectors sequentially, and commit implementation, scope, docs and record updates.

**Acceptance Criteria:**
- REQ-01: WHEN desktop tests need a specific synthetic state, the test support shall construct an isolated view or fresh session without mutating a live run, and every pre-existing desktop selector shall still execute assertions.
- REQ-02: The GUI production target shall expose no legacy frame/phase/preview/AV/resolution/alternating/complementary writers and no direct Simulation include, declaration, qualified use, call, or link.
- REQ-03: WHEN the architecture guard checks the final production graph and caller search, the GUI shall have zero remaining direct Simulation callers and zero unused or temporary GUI→Simulation bridge exceptions.
- REQ-04: WHEN recovery rehearsal is run from a fresh checkout of the recorded green predecessor, the baseline build and affected automated checks shall pass, and human native observations waived by the owner shall be recorded as unverified, not passed.
- REQ-05: WHEN the fresh final gates run, the Tools-free/Tools-enabled dependency checks, both DPR registrations, Qt-free suites, focused behavior selectors, scope/guard checks, and applicable automated native checks shall pass.
- INV-1: Session-backed SpaceView painting shall remain orthographic with shadows disabled and fixed light.
- INV-2: Start, Pause, Stop, AV and resolution changes shall dispatch through the Interaction session with no alternate GUI writer.
- INV-3: Orbit and zoom shall remain usable in every run phase without changing simulation state.

## Implementation Notes

- 2026-12-31: `EmissionClock` is now only the `open`/`SessionDriver` signal/state adapter around Interaction values; all legacy Simulation includes/aliases, geometry/role/startup/schedule wrappers, legacy constructor, timer and direct GUI→Simulation link were removed. `SpaceView` derives projection, hit testing, preview, palette roles and paint solely from its attached `FrameView`; detach resets popups/state and invalid moves reset the cursor. `main`, probe and `RunControls` were audited and remain Interaction-facade-only.
- 2026-12-31: desktop tests preserve all 88 selectors and both DPR registrations using fresh-session `FixtureView` fixtures with virtual wake deadlines, an attached-driver-aware recorded camera history, test-local spec geometry/role oracles and literal startup expectations. Runtime `EmissionClock` construction sites migrated to `open`; session topic tests exercise detached resets and right-click ignore behavior.
- 2026-12-31: review patches in `03559e58d6200c349aa33a2b74e36ab1ec0b8d2f` fixed fixture/clock driver divergence, restored level-1 stopped resolution-switch coverage, stronger stale-wake testing, production `Session` role/geometry/startup checks, detach/cursor/reset behavior, and corrected GUI/inventory documentation. Integration-owner approval for shared policy files remains an operator action.

## Plan Change Log

## Review Triage Log

### 2026-12-31 — Review pass
- verdicts: 29 findings — high 0, medium 20, low 9, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` Detaching a session-backed view left popups, pending anchor and stale presented state — `attachSession(nullptr)` now clears pending popup state, closes both popups, applies default `FrameView{}` and updates.
  - `[low]` `[patch]` Invalid pointer move left a stale pointing-hand cursor — `mouseMoveEvent` resets `Qt::ArrowCursor` before ignoring invalid positions.
  - `[medium]` `[patch]` `FixtureView` read its stale private driver after `EmissionClock` attached — fixture now tracks `attachedSessionDriver()` for camera state and rebuild state.
  - `[medium]` `[patch]` `FixtureView::setResolution(1)` rebuilt and replaced an attached clock driver — fixture setters now detect external drivers and never rebuild/steal their session.
  - `[medium]` `[patch]` `resolutionPauseAvAndStoppedLifecycle` skipped level-1 resolution-switch assertions — level 1 now runs equivalent stopped preview/image switch checks through an un-clocked fresh-session fixture.
  - `[medium]` `[patch]` `roleAdapterColorMapping` was self-referential — it now checks production `Session::view().roles` against literal Chosen/Paired/Hidden cases and palette source mapping.
  - `[medium]` `[patch]` `geometryDesktopHelperForwardsCore` invalid-resolution and out-of-range blocks compared only local oracles — now checks production `Session::open` fallback and virtual wake frame-0/Held-600 boundaries.
  - `[low]` `[patch]` Invalid left release left stale fixture gesture state — fixture clears gesture state on invalid/cancelled release and lifecycle cancel events.
  - `[medium]` `[patch]` `FixtureView` rebuild used desired frame/phase stale after an external session moved — external-driver setters are guarded so fixture rebuilds cannot reset a live clock session.
  - `[low]` `[patch]` GUI/architecture documentation overstated clock/timer and fixture behavior — corrected `EmissionClock`/`SessionDriver` ownership and actual fixture/replay scope.
  - `[medium]` `[patch]` Duplicate edge-case finding: `setResolution(1)` could detach an attached clock — fixed by external-driver guard and level-1 un-clocked coverage.
  - `[low]` `[patch]` Duplicate edge-case finding: invalid release retained gesture history — same fixture gesture reset fix covers it.
  - `[low]` `[patch]` Duplicate edge-case finding: invalid move retained cursor — same cursor reset fix covers it.
  - `[medium]` `[patch]` Duplicate edge-case finding: geometry fallback/clamp checks were oracle-only — replaced with production `Session` checks.
  - `[medium]` `[patch]` No test covered attach-then-detach reset state — `sessionInputRoutingTest` now attaches non-default state, opens popups, detaches and asserts reset defaults/preview/input ignore.
  - `[low]` `[patch]` Detached right-click ignore was untested — detached-block test now right-clicks and asserts the resolution popup stays hidden and state unchanged.
  - `[medium]` `[patch]` Duplicate verification-gap finding: shell-role selector self-tested local oracle — production `Session` roles plus literal role expectations now cover Chosen/Paired/Hidden.
  - `[medium]` `[patch]` Duplicate verification-gap finding: geometry invalid-range blocks lacked production coverage — now production Session startup/wake checks.
  - `[medium]` `[patch]` Duplicate intent finding: fixture level-1 resolution path detached clock and skipped checks — external-driver guard and separate baseline fixture restore coverage.
  - `[medium]` `[patch]` Duplicate intent finding: fixture camera state ignored attached clock driver — active attached driver tracking records/replays exact camera state.
  - `[medium]` `[patch]` Duplicate intent finding: role adapter checks were local-only — production Session role classification now tested.
  - `[medium]` `[patch]` Duplicate intent finding: geometry invalid/out-of-range checks were local-only — production Session fallback/boundary checks added.
  - `[low]` `[patch]` `startupDecoderLegacyParity` compared local readers against the same parser's Session result — both `Session::open` and local readers now compare directly to literal expected/fallback values.
  - `[medium]` `[patch]` `alternatingTimingModes` post-Held stale wake used a default empty token — now reuses the previously issued valid wake token and asserts no repaint.
  - `[low]` `[patch]` Duplicate intent finding: documentation overstated verification surface — GUI guide and inventory now describe actual production/Interaction checks and fixture limits.
  - `[low]` `[patch]` New oracle helpers duplicated spec formulas and left unused `oracleSourceRole` — unused helper removed; remaining helpers implement independent specification equations without production calls.
  - `[medium]` `[patch]` Duplicate repo-rules finding: role adapter selector was vacuous — retargeted to production Session roles and literal color/role expectations.
  - `[medium]` `[patch]` Duplicate repo-rules finding: fixture camera tracking used stale driver — active attached driver tracking and external-driver guard applied.
  - `[medium]` `[defer]` Integration-owned shared allowlist/inventory/scope changes lack a recorded Integration decision — no human Integration approval was available in this unattended run; recorded in `deferred` and `operator_actions` for the human owner.

## Design Notes

- `SpaceView` keeps only presentation/session state: chosen palette index and popup/focus state stay GUI-owned; run/frame/parameter/camera values come from the presented `FrameView`. `SessionDriver` is the sole input/command writer; detached views safely ignore writes and Qt events.
- Test fixtures build a fresh `Session` from startup config bytes and drive it deterministically through `Session::open`, `dispatch` and virtual `wake` deadlines; a recorded semantic camera-input history is replayed after fixture rebuilds so orbit/zoom survival remains exact. Test-local oracles implement geometry/roles/startup expectations independently; no production Simulation helper is reintroduced.
- Keep `EmissionClock` as the Qt signal/state adapter around `SessionDriver` (which owns the single `QChronoTimer`): `open` returns empty only when session creation fails; phase/handling are read from the opened session view/settings; run/pause/Held/Stop behavior remains covered by session and native selectors.

## Verification

**Commands:**
- `./src/compile.sh` && `cmake --build build/space-view --parallel 3` -- expected: desktop targets build without the `space-view → chaos-simulation` link.
- `ctest --test-dir build/space-view -N` -- expected: 16 registered tests including `space-view`, `space-view-dpr2` and 14 Qt-free tests.
- `./build/space-view/space-view-test <affected selectors> -platform offscreen` and `QT_SCALE_FACTOR=2 ...` -- expected: all migrated/preserved selectors pass at both DPRs.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: 14 Qt-free iteration suites pass; full desktop gate remains orchestrator verify-owned and is cited, not rerun by dev.
- `python3 tests/architecture/test_guards.py --root .`; `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json`; clean-candidate `tests/architecture/run-integration-check.sh <scope> <candidate>` -- expected: guards, fixtures, scope, and isolation rows pass.
- Isolated baseline rehearsal checkpoint at baseline revision: fresh configure/build and focused desktop/Qt-free/affected native checks -- expected: pass; record waiver and unverified human observations.
- `git diff --exit-code 078fb1d172f781a5a2c604ebbd44d9c9603ede84 -- src/config.toml` -- expected: no startup-file change.
- Sequential native xcb selectors on the final candidate -- expected: available affected selectors pass; record waiver/unverified human checks.

## S0 Inventory

- Current selector roster (88 QTest functions, both `space-view` and `space-view-dpr2` registrations preserved): `alternatingAvPauseHeldStopAndResolutionInteractions`, `alternatingBoundariesGapsAndMotion`, `alternatingConfigurationAndIndependence`, `alternatingHeldLifecycleAndPreview`, `alternatingTimingModes`, `cameraEngineParity`, `clampPopupKeepsControlsAccessible`, `colorControlKeyboardAndDirtyAv`, `complementaryDisplayImpulseRendering`, `complementaryDisplayRecolor`, `complementaryDisplaySurfaceParity`, `configIndependenceForColors`, `configuration`, `controlsAtMinimumSize`, `delayedRendering`, `diagonalOrbitIgnoresEventCoalescing`, `fixedPointAcrossZoomAndResize`, `frameDeadlines`, `geometryDerivation`, `geometryDesktopHelperForwardsCore`, `heldEndpointColorComposition`, `heldEndpointSceneAndPopup`, `immediateRecolorAcrossStates`, `jelenpontPhaseColorAndBoundary`, `liveInputAndBackground`, `movingWaveForms`, `newRunFromHeld`, `orbitThroughVerticalAndRestart`, `paletteDefinition`, `paletteFallbackAndRetention`, `paletteRenderingAtRest`, `paletteShellAndChrome`, `pauseAndResumeControls`, `pauseNearEndpointResumeHeld`, `phaseImpulseRenderingAndOmission`, `popupAtMinimumViewSize`, `popupColorControl`, `previewAndGestures`, `previewCircleGeometry`, `previewConfiguration`, `previewHiddenWhileRunningAndPausedAtZero`, `projectedMotion`, `projectedShells`, `recalculateAvWhileRunningAndPaused`, `resizeKeepsSourceAndControlsAccessible`, `resizePreservesScale`, `resolutionAlternatingCadenceAndRecalculation`, `resolutionCadenceGeometry`, `resolutionChangeColorComposition`, `resolutionFormsAppearanceAndPreview`, `resolutionFullRunLoadAndHeldLifecycle`, `resolutionHeldCompositionAndRecalculation`, `resolutionPauseAvAndStoppedLifecycle`, `resolutionPopupCoexistence`, `resolutionPopupColorIndependence`, `resolutionPopupControlsAndMinimumView`, `resolutionPopupKeyboardAndDismissal`, `resolutionPopupLayoutAndAccessibility`, `resolutionPopupRightClickPlacement`, `resolutionPopupSelectionPreservesState`, `resolutionPopupSessionRetentionAndConfig`, `resolutionTimingModesAndLoad`, `restartDoesNotPersistAv`, `restartDoesNotPersistColor`, `roleAdapterColorMapping`, `runControls`, `sessionCameraPhasesTest`, `sessionCoherentPresentationTest`, `sessionCommandPathTest`, `sessionDesktopDraftInputTest`, `sessionDesktopHeldEndpointTest`, `sessionDesktopLifecycleTest`, `sessionDriverDelayedPaintAndReadErrorTest`, `sessionDriverHeldEndpointTest`, `sessionDriverLifecycleTest`, `sessionDriverReentrantCancellationTest`, `sessionDriverStalePaintTokenTest`, `sessionDriverStaleWakeTokenTest`, `sessionInputRoutingTest`, `sessionPopupAccessibilityFocusTest`, `sessionPopupEffectsCoexistenceTest`, `sourcePopup`, `startupBesideExecutableConfig`, `startupDecoderLegacyParity`, `startupDecoderProbeWiring`, `startupResolutionAndAlternatingConfiguration`, `stopResetsAndRetainsState`, `surfaceAcrossViewportBoundary`, `translucentSurfaces`, `wheelDirectionAndLimits`.
- Fixture changes: fresh-session `FixtureView` drives frames/phases/config through `Session::open`/dispatch/virtual wake deadlines, records semantic camera input against the actually attached driver, replays only across fixture-owned rebuilds and never replaces an `EmissionClock` driver; test-local geometry/role/startup oracles derive expectations from specification formulas/literals; legacy `EmissionClock` constructors migrated to `open` config bytes; detached reset/right-click and level-1 resolution-switch coverage added.
- Focused commands: `./build/space-view/space-view-test <selector> [-platform offscreen]` (and `QT_SCALE_FACTOR=2` for DPR 2); `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`; native selectors run sequentially as `DISPLAY=:0 QT_QPA_PLATFORM=xcb LD_LIBRARY_PATH=<runtime> ./build/space-view/space-view-test <selector>`.
- Overlap candidates retained for the joint G3/T3 proof and final optimization: desktop geometry/role/startup adapter-named checks (`geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity`) overlap the pure Simulation/Interaction suites but exercise the Interaction façade/Session outputs and GUI presentation contracts; `frameDeadlines`/timing selectors overlap the pure schedule suite but keep Qt edge coverage; no selector was deleted, disabled, or weakened. Probe location (`chaos-session-probe` beside the test), config lookup (`QFINDTESTDATA("config.toml")`) and both DPR registrations remain verified.

## Auto Run Result

Status: awaiting-operator
Summary: The GUI legacy frame/phase/config writers, legacy `EmissionClock` constructor and all direct GUI→Simulation includes/links/references were removed; `SpaceView` now presents and routes input only from the attached Interaction `FrameView`/`SessionDriver`, and all 88 existing desktop selectors were migrated to fresh-session fixtures with preserved assertions and both DPR registrations. Integration-owner approval for shared architecture policy/inventory/scope changes and the separate reviewer audit confirmation remain human/operator actions; this awaiting-operator park ran only the inline thorough lens pass (no separate orchestrator review session ran).
Files changed:
- `src/emission.h`, `src/emission.cpp` — removed legacy Simulation wrappers/schedule/clock writer; retained `EmissionClock::open` adapter.
- `src/space-view.h`, `src/space-view.cpp` — removed legacy writers/fields/branches; added safe detach reset, active-driver accessor and cursor reset.
- `src/gui/CMakeLists.txt` — removed `space-view → chaos-simulation` and redundant test direct Interaction link.
- `src/space-view-test.cpp`, `src/session-driver-test.cpp`, `src/session-input-presentation-test.cpp` — fresh-session fixture migration, independent oracles, session-backed clocks, detached/right-click/level-1/stale-token coverage.
- `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json` — retired five GUI→Simulation production exceptions and obsolete GUI Simulation/link exceptions; added narrowly named Interaction fixture exception, G3 receipt and trusted scope.
- `tests/gui/TESTING.md`, `PROPOSALS.md` — updated GUI guide and appended protected central-index proposal.
- `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g3-cleanup/tickets/story-remove-legacy-writers-after-parity-result.md` — plan, S0 inventory, triage and awaiting-operator result.
Review findings breakdown: This inline thorough pass (2026-12-31) evaluated 29 findings — high 0, medium 20, low 9, false 0, maybe-false 0. Patched 28 (19 medium, 9 low) in commit `03559e58d6200c349aa33a2b74e36ab1ec0b8d2f`; deferred 1 medium (Integration-owned shared policy/scope approval, recorded in `deferred` and `operator_actions`); rejected 0. Follow-up review recommendation: true — several fixture/detach/documentation medium findings were patched after the single inline lens pass, so another review pass or orchestrator verification should re-check the patched fixture behavior and the unverified shared-policy approval; no second lens/orchestrator review ran in this awaiting-operator park.
Verification performed:
- `./src/compile.sh && cmake --build build/space-view --parallel 3` passed after implementation and after review patches; `ctest --test-dir build/space-view -N` listed 16 tests including `space-view`, `space-view-dpr2` and 14 Qt-free tests.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-remove-legacy-writers-after-parity.json` passed with 130/130 guard fixtures and trusted scope; `git diff --exit-code 078fb1d... -- src/config.toml` clean.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` passed 14/14 (72.67 s on final patched tree).
- Focused desktop selectors passed at DPR 1 and DPR 2 offscreen; final patched selectors `roleAdapterColorMapping geometryDesktopHelperForwardsCore startupDecoderLegacyParity resolutionPauseAvAndStoppedLifecycle alternatingTimingModes sessionInputRoutingTest sessionCommandPathTest sessionDesktopLifecycleTest paletteFallbackAndRetention sessionPopupEffectsCoexistenceTest` passed 12/12 at both DPRs; broader 26-selector focused matrix passed at both DPRs before the final patch.
- Earlier clean-candidate `tests/architecture/run-integration-check.sh` at `58d6c4903b0061e2478a2831b67e532c8939521c` passed with isolation rows `simulation-qt-free` 7, `interaction-qt-free` 3, `tools-qt-free` 2, `source-interaction-qt-free` 1 and `gui-without-tools` 2 suites (both offscreen DPR desktop suites). The final full desktop `ctest --test-dir build/space-view --output-on-failure` gate on candidate `03559e58d6200c349aa33a2b74e36ab1ec0b8d2f` is orchestration-owned and not re-run by this dev session.
- Recovery rehearsal in a fresh detached worktree at baseline `078fb1d172f781a5a2c604ebbd44d9c9603ede84`: fresh configure/build passed; `ctest -R '^chaos-'` 14/14 (59.58 s); 18 focused offscreen selectors and 12 sequential native xcb selectors passed (runtime `LD_LIBRARY_PATH` used to resolve missing `libxcb-cursor0`); rehearsal recorded `BASELINE_REHEARSAL_PASSED`, worktree removed.
- Final candidate native xcb selectors: 15/15 passed sequentially on `DISPLAY=:0` after the review patch (popup layout/coexistence/minimum/keyboard/right-click/reachability/clamp, color keyboard, and six session topic selectors). Human visual native observations remain NOT VERIFIED under the ticket-recorded owner waiver.
Residual risks: Integration-owner approval for shared `tests/architecture/allowlist.json`, `tests/architecture/inventory.md` and scope changes remains pending (operator action); the separate reviewer audit confirmation of no-caller/recovery evidence remains owed; final full desktop suite and orchestrator verification remain to run on the final code state. No unresolved code or test defect is known.
Operator actions:
- Record the Integration decision approving the G3 shared `tests/architecture/allowlist.json`, `tests/architecture/inventory.md` and trusted scope changes on candidate commit `03559e58d6200c349aa33a2b74e36ab1ec0b8d2f`.
- Confirm the separate reviewer audit of the G3 production no-caller search and previous-green recovery rehearsal evidence before closure.

## Operator Confirmation

Confirmed 2026-12-31: the external actions this story owed were carried out.

- Record the Integration decision approving the G3 shared tests/architecture/allowlist.json, tests/architecture/inventory.md and trusted scope changes on candidate commit 03559e58d6200c349aa33a2b74e36ab1ec0b8d2f.
- Confirm the separate reviewer audit of the G3 production no-caller search and previous-green recovery rehearsal evidence before closure.

_Appended by the bmad-loop orchestrator (`bmad-loop confirm`, #335): a human confirmed these external actions out of band, and the story was advanced from `awaiting-operator` to `done`._
