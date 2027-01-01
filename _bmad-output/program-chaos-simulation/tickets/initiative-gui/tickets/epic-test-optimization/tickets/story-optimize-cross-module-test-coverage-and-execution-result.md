---
title: "Optimize cross-module test coverage and execution"
type: feature
ticket: 1
created: '2026-12-31'
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash); GPT-6.3 Astra (openai/gpt-6.3-astra)"
status: done
baseline_revision: '8958e6eec1cd9496d828afa45524518dea335037'
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: false
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline.md", "TESTING.md", "REVIEW.md"]
warnings: [oversized]
deferred: []
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07; INV-1, INV-2, INV-3

**Problem:** The desktop Qt suite still compiles 10,878 lines of mixed rendering, input, popup and run-lifecycle checks into one executable, repeats pure rule checks at both DPRs, and provides no isolated parallel scheduling or traceable retirement of duplicated checks.

**Approach:** Split the desktop suite by responsibility into separately compiled rendering, input, popup and run-lifecycle Qt executables with a small shared test-support header and no test-body aggregate; retain a thin `space-view-test` dispatcher that preserves existing focused selector commands. Retire only pure rule/oracle self-checks that have passing Qt-free replacements, keep every production/rendering/timer assertion, register the four GUI topics at both DPRs with explicit shared-resource locks, and record full S0-to-selector traceability and measurement evidence.

## Boundaries & Constraints

**Always:** Preserve INV-1 orthographic projection/no shadows, INV-2 run changes through the Interaction session, and INV-3 camera/zoom in every run phase. Keep the probe, `QFINDTESTDATA("../config.toml")` lookup, independent expectations, real timer/load checks, native checks, joint desktop/CLI proof and every baseline production behavior mapped. Share only test support, never test bodies, in one translation unit.

**Never:** Do not edit `src/config.toml`, production behavior, tolerances, contracts or scenario limits. Do not edit `TESTING.md`, `AGENTS.md`, `REVIEW.md` or `_bmad/custom/rules.toml`; propose changes in `PROPOSALS.md`. Do not remove a check without a passing replacement for the same fault; do not weaken assertions. Do not run the full desktop suite in the dev session; the orchestrator verify owns it. Do not edit ticket plan files from the implementation subagent.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01 | Traceability | S0 69 selectors/125 rows plus extraction checks | Every behavior maps to a topic selector or documented passing replacement; overlaps name distinct risks | Missing mapping blocks completion |
| REQ-02 | Split build | Fresh desktop/Qt-disabled builds | Four separately compiled GUI topic sources; Qt-free rule suites unchanged | Aggregate/no-body include fails review |
| REQ-03 | Selection compatibility | Existing focused `space-view-test <function> -platform offscreen`, `-functions`, topic binary selector | Dispatcher routes by selector; topic binaries list/run independent selectors; config/probe working | Unknown selector exits non-zero |
| REQ-04 | Fault replacement | Injected zero-radius frame-60 shell; parser/timer faults | Original and successor fail on same faulty output or original retained; passing successor recorded | Restore green behavior and rerun |
| REQ-05 | DPR/pure rules | Default and QT_SCALE_FACTOR=2; 16 Qt-free tests | Scale-sensitive GUI topics registered at both DPRs; pure Qt-free suites registered once per configuration | Unexpected skip fails check |
| REQ-06 | Parallel isolation | Serial then parallel isolated suites | Identical outcomes; display/clock/writable resources serialized via CTest locks; independent suites concurrent | Race/timing divergence reverts to serial |
| REQ-07 | Measurement | S0, pre-split e77f252 and optimized revision | Elapsed times, case counts, skips and coverage changes recorded with orchestration ownership noted | Missing evidence recorded as residual risk |

</intent-contract>

## Code Map

- `src/gui/space-view-test.cpp` -- current 10,878-line monolith (helpers 45-1168, 82 slots 1193-10878); extract bodies mechanically, delete after split.
- `src/gui/gui-test-support.h` -- new shared test-only header (anonymous namespace, no test bodies) carrying constants, FixtureView/ObservedView, config/session helpers, geometry/role/impulse oracles and pixel/render helpers; remove `../interaction/internal/{camera,input}.h` from it.
- `src/gui/gui-rendering-test.cpp` -- rendering topic: `resolutionFormsAppearanceAndPreview`, `geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `paletteDefinition`, `paletteRenderingAtRest`, `jelenpontPhaseColorAndBoundary`, `phaseImpulseRenderingAndOmission`, `complementaryDisplaySurfaceParity`, `alternatingBoundariesGapsAndMotion`, `heldEndpointColorComposition`, `paletteShellAndChrome`, `resolutionChangeColorComposition`, `projectedMotion`, `movingWaveForms`, `translucentSurfaces`, `surfaceAcrossViewportBoundary`, `projectedShells`, `previewCircleGeometry`, `resolutionHeldCompositionAndRecalculation`, `resolutionAlternatingCadenceAndRecalculation`.
- `src/gui/gui-input-test.cpp` -- input topic incl. `../interaction/internal/{camera,input}.h` only here for `cameraEngineParity`: `previewAndGestures`, `liveInputAndBackground`, `fixedPointAcrossZoomAndResize`, `cameraEngineParity`, `diagonalOrbitIgnoresEventCoalescing`, `orbitThroughVerticalAndRestart`, `wheelDirectionAndLimits`, `resizePreservesScale`, plus wrappers `sessionInputRoutingTest`, `sessionCameraPhasesTest`, `sessionCommandPathTest`, `sessionCoherentPresentationTest` linked with `session-input-presentation-test.cpp`.
- `src/gui/gui-popup-test.cpp` -- popup topic: `popupColorControl`, `colorControlKeyboardAndDirtyAv`, `restartDoesNotPersistColor`, `complementaryDisplayRecolor`, `paletteFallbackAndRetention`, `immediateRecolorAcrossStates`, all `resolutionPopup*` selectors, `sourcePopup`, `restartDoesNotPersistAv`, `popupAtMinimumViewSize`, `clampPopupKeepsControlsAccessible`, `resizeKeepsSourceAndControlsAccessible`, plus wrappers `sessionPopupAccessibilityFocusTest`, `sessionPopupEffectsCoexistenceTest` linked with `session-popup-test.cpp`.
- `src/gui/gui-run-lifecycle-test.cpp` -- run-lifecycle topic: `configIndependenceForColors`, `alternatingConfigurationAndIndependence`, `startupDecoderLegacyParity`, `startupDecoderProbeWiring`, `startupBesideExecutableConfig`, `stopResetsAndRetainsState`, `delayedRendering`, `controlsAtMinimumSize`, `runControls`, `heldEndpointSceneAndPopup`, `newRunFromHeld`, `pauseAndResumeControls`, `pauseNearEndpointResumeHeld`, `recalculateAvWhileRunningAndPaused`, `previewHiddenWhileRunningAndPausedAtZero`, `resolutionPauseAvAndStoppedLifecycle`, `resolutionTimingModesAndLoad`, `alternatingTimingModes`, `resolutionFullRunLoadAndHeldLifecycle`, `alternatingAvPauseHeldStopAndResolutionInteractions`, `alternatingHeldLifecycleAndPreview`, plus 9 session-driver/lifecycle wrappers linked with `session-driver-test.cpp`.
- Remove 7 redundant pure/oracle selectors with Qt-free or retained replacements: `geometryDerivation`, `resolutionCadenceGeometry`, `frameDeadlines`, `configuration`, `previewConfiguration`, `startupResolutionAndAlternatingConfiguration`, `complementaryDisplayImpulseRendering`; replacements `chaos-simulation` `geometry-test`, `chaos-simulation-schedule`, `chaos-simulation-startup`, `chaos-simulation-roles`, `geometryDesktopHelperForwardsCore`, `phaseImpulseRenderingAndOmission`.
- `src/gui/space-view-test-dispatch.cpp` -- thin no-test-bodies dispatcher target `space-view-test`: routes focused function names/`-functions`/options to sibling `gui-*-test` binaries, forwards config/probe environment, exits non-zero on unknown selector; existing `session-*` test sources unchanged.
- `src/gui/CMakeLists.txt` -- build 4 topic executables + dispatcher; register 8 CTest cases `space-view-{rendering,input,popup,run-lifecycle}{,-dpr2}` with `WORKING_DIRECTORY`, offscreen, DPR env; set `RESOURCE_LOCK` for shared desktop display/clock resources; keep probe and `space-view`/`chaos`.
- `src/gui/space-view-test.cpp` -- delete monolith after extraction; update `src/gui/session-*-test.cpp` only if includes/links require no behavior change.
- `tests/architecture/{allowlist.json,test_guards.py,inventory.md,isolation-matrix.json}` + new trusted scope `tests/architecture/scopes/4-1-optimize-cross-module-test-coverage-and-execution.json` -- update GUI test targets/sources/exceptions/selector checks and record scope.
- `tests/gui/TESTING.md`, `PROPOSALS.md` -- document split commands/roster, propose central `TESTING.md`/`AGENTS.md` updates; no root protected edits.
- `_bmad-output/.../story-optimize-cross-module-test-coverage-and-execution-result.md` -- parent-owned traceability table, evidence, review and result only.

## Tasks & Acceptance

**Execution:**
- [x] Extract `src/gui/gui-test-support.h` and delete the monolith `src/gui/space-view-test.cpp` after splitting bodies into `gui-rendering-test.cpp`, `gui-input-test.cpp`, `gui-popup-test.cpp`, `gui-run-lifecycle-test.cpp`; each uses `QTEST_MAIN` + its `.moc` and links only its topic test TUs.
- [x] Retire the 7 listed duplicate pure/oracle selectors only after confirming their replacements pass; keep all other selectors, names and assertions intact.
- [x] Add `src/gui/space-view-test-dispatch.cpp`, update `src/gui/CMakeLists.txt` for 4 topic targets, 8 topic CTest registrations (both DPRs), resource locks and list-dependent build; preserve `chaos-session-probe` and `QFINDTESTDATA("../config.toml")`.
- [x] Update architecture allowlist/test_guards/inventory/isolation matrix and add trusted scope record; update `tests/gui/TESTING.md` and append `PROPOSALS.md` entries for `TESTING.md`/`AGENTS.md` rosters/commands.
- [x] Verify builds, selector preservation, config/probe, Qt-free selector, focused per-topic selectors at DPR1/2, architecture guards, fault-injection replacement proof; record exact commands/results.

**Acceptance Criteria:**
- REQ-01: WHEN S0 selectors/rows and extraction checks are reconciled, EVERY baseline behavior maps to a successor selector or documented passing replacement and retained overlaps name distinct risks.
- REQ-02: WHEN fresh desktop and Qt-disabled builds run, FOUR separately compiled GUI topic sources exist with no test-body aggregate and all module Qt-free rule suites run without Qt.
- REQ-03: WHEN existing focused commands, `-functions` or documented topic/module commands run, EACH executes its intended cases and config lookup/two-process probe still work.
- REQ-04: WHEN a zero-radius frame-60 fault or other replacement fault is injected in isolation, ORIGINAL and successor checks fail on the same output or the original is retained; a passing successor blocks removal and green rerun restores behavior.
- REQ-05: WHEN default and DPR2 registrations are inspected/run, BOTH DPRs remain for scale-sensitive GUI topics and pure Qt-free suites register once per configuration.
- REQ-06: WHEN serial and parallel isolated suites run, OUTCOMES are identical and display/clock/writable resources are serialized with no shared-resource overlap.
- REQ-07: WHEN S0, pre-split `e77f252` and optimized revisions are compared, ELAPSED times, executed cases, skips and coverage changes are recorded with build time separated and orchestration-owned full gate noted.

## Implementation Notes

### Traceability record (REQ-01 / REQ-04)

- S0 baseline: 69 selectors / 125 inventory rows. Current pre-split revision `8958e6eec1cd9496d828afa45524518dea335037`: 90 selectors (69 baseline + 21 extraction checks). Optimized: 83 selectors (62 baseline retained + 21 extraction retained); 7 baseline pure/oracle duplicates retired with passing replacements.
- Topic selector counts: `gui-rendering-test` 20, `gui-input-test` 12, `gui-popup-test` 21, `gui-run-lifecycle-test` 30.

| S0 case / behavior | Primary module | Successor selector / topic executable | Overlap or removal reason (distinct risk / passing replacement) |
| --- | --- | --- | --- |
| `geometryDerivation` | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation geometry-test (full frame/AV/N oracle incl. frame-60 zero-radius exclusion) and retained geometryDesktopHelperForwardsCore. |
| `resolutionCadenceGeometry` / cadence, geometry, fallback | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation geometry-test plus retained geometryDesktopHelperForwardsCore and phaseImpulseRenderingAndOmission. |
| `resolutionCadenceGeometry` / impulse rendering routing | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation geometry-test plus retained geometryDesktopHelperForwardsCore and phaseImpulseRenderingAndOmission. |
| `resolutionFormsAppearanceAndPreview` / pure AV forms | Simulation | `resolutionFormsAppearanceAndPreview` in `gui-rendering-test` | Retained distinct risk: AV geometry forms fail at non-baseline resolutions. |
| `resolutionFormsAppearanceAndPreview` / GUI opacity, accumulation, zoom, mixed composition | GUI | `resolutionFormsAppearanceAndPreview` in `gui-rendering-test` | Retained distinct risk: Projection, shell opacity/shading/color, overlap accumulation, zoom culling/coverage, mixed complementary composition. |
| `resolutionFormsAppearanceAndPreview` / GUI per-shell lighting and orbit | GUI | `resolutionFormsAppearanceAndPreview` in `gui-rendering-test` | Retained distinct risk: Light vector anchored to wrong shell center, stale shading after orbit, complementary shell not lit/colored correctly, unexpected shadows/l… |
| `resolutionFormsAppearanceAndPreview` / GUI t=0 preview invariance | GUI | `resolutionFormsAppearanceAndPreview` in `gui-rendering-test` | Retained distinct risk: Resolution leaks into stopped t=0 preview rendering or preview circle count. |
| `frameDeadlines` | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation-schedule schedule-test (deadline matrix/cap) and retained real-timer run-lifecycle checks. |
| `configuration` | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation-startup startup-test (full parseStartup syntax/fallback matrix) and retained startupDecoderLegacyParity. |
| `previewConfiguration` | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation-startup startup-test and retained startupDecoderLegacyParity. |
| `startupResolutionAndAlternatingConfiguration` / resolution and cross-key | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation-startup startup-test and retained startupDecoderLegacyParity. |
| `startupResolutionAndAlternatingConfiguration` / alternating matrix | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation-startup startup-test and retained startupDecoderLegacyParity. |
| `startupResolutionAndAlternatingConfiguration` / complementary matrix | Simulation | removed in 4.1 | Removed: replaced by chaos-simulation-startup startup-test and retained startupDecoderLegacyParity. |
| `configIndependenceForColors` / shipped config and fresh defaults | Simulation | `configIndependenceForColors` in `gui-run-lifecycle-test` | Retained distinct risk: Color/palette keys shipped or accepted, duplicate/missing keys, default colors/index drift. |
| `configIndependenceForColors` / session color retention | Simulation | `configIndependenceForColors` in `gui-run-lifecycle-test` | Retained distinct risk: Chosen/complementary pair or alternating phase color role not derived/retained correctly. |
| `configIndependenceForColors` / temp ConfigCases and color-like keys | Simulation | `configIndependenceForColors` in `gui-run-lifecycle-test` | Retained distinct risk: Color-like keys parsed or affect other keys, readers write config, config settings overwrite session colors/fresh defaults. |
| `alternatingConfigurationAndIndependence` / shipped config values | Simulation | `alternatingConfigurationAndIndependence` in `gui-run-lifecycle-test` | Retained distinct risk: Shipped alternating defaults drift, duplicates, or reader mismatch. |
| `alternatingConfigurationAndIndependence` / two-process startup probe | GUI | `alternatingConfigurationAndIndependence` in `gui-run-lifecycle-test` | Retained distinct risk: Real `main.cpp` startup wiring or config override absent/wrong; probe command/startup state drift; process hang/timeout. |
| `alternatingConfigurationAndIndependence` / live clock and no runtime reload | Interaction | `alternatingConfigurationAndIndependence` in `gui-run-lifecycle-test` | Retained distinct risk: Runtime config reload, wrong run/stop phase or frame reset/retention, pre-run preview visibility, fresh-startup mismatch. |
| `alternatingConfigurationAndIndependence` / invalid alternating matrix | Simulation | `alternatingConfigurationAndIndependence` in `gui-run-lifecycle-test` | Retained distinct risk: Expanded invalid enable/duration/malformed/duplicate acceptance, false rejection of numeric `1.0`/quoted keys, cross-key corruption. |
| `alternatingConfigurationAndIndependence` / complementary, all-key, no-write | Simulation | `alternatingConfigurationAndIndependence` in `gui-run-lifecycle-test` | Retained distinct risk: Complementary exact-true/duplicate validation, malformed-line handling, cross-key fallback, reader write side effects. |
| `paletteDefinition` | Simulation (Qt harness) | `paletteDefinition` in `gui-rendering-test` | Retained distinct risk: Wrong palette order/name/hex/color; non-default fallback for invalid indices; wrong/involutive complement mapping; duplicate palette colors… |
| `popupColorControl` | GUI | `popupColorControl` in `gui-popup-test` | Retained distinct risk: Popup geometry/child structure/accessibility metadata wrong; swatch grid position/check/cursor wrong; preview lacks chosen/complementary co… |
| `colorControlKeyboardAndDirtyAv` — focus/tab/keys | GUI | `colorControlKeyboardAndDirtyAv` in `gui-popup-test` | Retained distinct risk: Wrong tab order/focus wrap; missing/incorrect focus ring rendering; grid navigation/wrap or Home/End/Up/Down mapping wrong; keyboard activa… |
| `colorControlKeyboardAndDirtyAv` — dirty AV field | GUI | `colorControlKeyboardAndDirtyAv` in `gui-popup-test` | Retained distinct risk: Live/dirty AV text committed on blur, color click, or Escape; field not reverting; swatch click losing popup position/focus or corrupting A… |
| `restartDoesNotPersistColor` | Interaction | `restartDoesNotPersistColor` in `gui-popup-test` | Retained distinct risk: Color selection leaks across process/session restart; invalid color index accepted instead of default 0; probe startup/reset not applied. |
| `paletteRenderingAtRest` — all 10 colors | GUI | `paletteRenderingAtRest` in `gui-rendering-test` | Retained distinct risk: At-rest source/ring missing or wrong color; anti-alias/edge/ring extent wrong; complementary color substituted; state mutated by selecting … |
| `paletteRenderingAtRest` — scroll/zoom Amber | GUI | `paletteRenderingAtRest` in `gui-rendering-test` | Retained distinct risk: Scrolling/zooming changes source color, drops source or alters ring/diameter/position. |
| `paletteRenderingAtRest` — stopped preview | GUI | `paletteRenderingAtRest` in `gui-rendering-test` | Retained distinct risk: Stopped preview absent/wrong location/alpha; preview rendered in complementary color; zoom/scroll corrupting preview. |
| `jelenpontPhaseColorAndBoundary` — phase schedule/color | GUI | `jelenpontPhaseColorAndBoundary` in `gui-rendering-test` | Retained distinct risk: Wrong t=1/2/3/10 phase parity or boundary ownership; negative/t>10 frame not clamped; alternating-off still colors complement; resolution c… |
| `jelenpontPhaseColorAndBoundary` — complementary-phase hit test | Interaction | `jelenpontPhaseColorAndBoundary` in `gui-rendering-test` | Retained distinct risk: Complementary-phase jelenpont not hit-testable/clickable or wrong cursor; preview still present; phase transition fails to close popup; ope… |
| `phaseImpulseRenderingAndOmission` — active phases | GUI | `phaseImpulseRenderingAndOmission` in `gui-rendering-test` | Retained distinct risk: Wrong t=0.9 continuous/alternating parity; shared boundary e=1 rendered in complementary color or wrong omission; complementary interior ga… |
| `phaseImpulseRenderingAndOmission` — held endpoint | GUI | `phaseImpulseRenderingAndOmission` in `gui-rendering-test` | Retained distinct risk: Held t=10 alternating/continuous composition wrong; N=1 vs N>1 omission difference missing; frozen jelenpont wrong color; held render diffe… |
| `phaseImpulseRenderingAndOmission` — isolated omission/boundary matrix | GUI | `phaseImpulseRenderingAndOmission` in `gui-rendering-test` | Retained distinct risk: Wrong interior pulse classification/count or gap at specific N/frame; shared-boundary ownership/color parity wrong; disabled complementary-… |
| `complementaryDisplayImpulseRendering` | Simulation (Qt harness) | removed in 4.1 | Removed: replaced by chaos-simulation-roles roles-test (routing/roles) and retained phaseImpulseRenderingAndOmission. |
| `complementaryDisplaySurfaceParity` — boundary/gap/held parity | GUI | `complementaryDisplaySurfaceParity` in `gui-rendering-test` | Retained distinct risk: Paired shell color scheme leaks into geometry/shading/alpha; complementary interior still drawn or not omitted; boundary e=2 wrongly paired… |
| `complementaryDisplaySurfaceParity` — radial isolated shells | GUI | `complementaryDisplaySurfaceParity` in `gui-rendering-test` | Retained distinct risk: Paired/accented shell silhouette radius/edge differs from chosen; opacity/diffuse shading mismatch; wrong anti-aliased edge; wrong target e… |
| `alternatingBoundariesGapsAndMotion` — pure schedule/routing/growth | Simulation (Qt harness) | `alternatingBoundariesGapsAndMotion` in `gui-rendering-test` | Retained distinct risk: Wrong emission cadence/count/radius/center/uniqueness; incorrect shared-boundary color ownership; off/on render counts/colors wrong; held i… |
| `alternatingBoundariesGapsAndMotion` — gap & expansion render | GUI | `alternatingBoundariesGapsAndMotion` in `gui-rendering-test` | Retained distinct risk: Rendered complementary interior not absent when display off; continuous emission missing same shell; visible shell fails to keep expanding … |
| `alternatingBoundariesGapsAndMotion` — jelenpont motion render | GUI | `alternatingBoundariesGapsAndMotion` in `gui-rendering-test` | Retained distinct risk: Rendered source at wrong world position/color across AV/frame rows; center pixel wrong at av0; preview circles leak into running scene; pha… |
| `alternatingBoundariesGapsAndMotion` — hit/click/invalid AV | Interaction | `alternatingBoundariesGapsAndMotion` in `gui-rendering-test` | Retained distinct risk: Source hit target/cursor wrong in any phase/position; click fails to open popup or changes jelenpont color; invalid negative/NaN/infinite A… |
| `alternatingBoundariesGapsAndMotion` — continuous mode | GUI | `alternatingBoundariesGapsAndMotion` in `gui-rendering-test` | Retained distinct risk: Alternating-disabled still omits shells or shows complementary colors; display flag changes continuous image; newest shell missing; wrong r… |
| `alternatingBoundariesGapsAndMotion` — stopped preview invariance | GUI | `alternatingBoundariesGapsAndMotion` in `gui-rendering-test` | Retained distinct risk: Preview changes with resolution/alternating/complementary flags; circle count/geometry drifts; preview colored complementary instead of cho… |
| `alternatingBoundariesGapsAndMotion` — time-only schedule | Simulation (Qt harness; no paint) | `alternatingBoundariesGapsAndMotion` in `gui-rendering-test` | Retained distinct risk: Phase color depends on AV/resolution instead of bounded sim time; boundary route parity differs by AV; alternating state toggle lost. |
| `heldEndpointColorComposition` — pure mode/count matrix | Simulation (Qt harness) | `heldEndpointColorComposition` in `gui-rendering-test` | Retained distinct risk: Wrong held routing/rendering for any of 4 flag combinations or N levels; wrong visible-only count `5(N+1)`; shared boundary loses parity or… |
| `heldEndpointColorComposition` — rendered held probes | GUI | `heldEndpointColorComposition` in `gui-rendering-test` | Retained distinct risk: Held scene misses chosen outer boundary or newest sphere; newest pixel wrong color for mode; omitted newest sphere still drawn; held jelenp… |
| `complementaryDisplayRecolor` — picker & state preservation | Interaction | `complementaryDisplayRecolor` in `gui-popup-test` | Retained distinct risk: Changing color during any phase resets/advances frame, phase, resolution, AV, or toggles; popup jumps/closes or fails to select; post-selec… |
| `complementaryDisplayRecolor` — rendered recolor/reference/preview | GUI | `complementaryDisplayRecolor` in `gui-popup-test` | Retained distinct risk: Color change not reflected in rendered surface or changes non-color state; image differs from fresh configured view; jelenpont phase color … |
| `paletteShellAndChrome` — shell/chrome pass | GUI | `paletteShellAndChrome` in `gui-rendering-test` | Retained distinct risk: Palette color not reflected in rendered shell or falloff breaks |
| `paletteShellAndChrome` — controls chrome | GUI | `paletteShellAndChrome` in `gui-rendering-test` | Retained distinct risk: Palette change mutates controls chrome/background/scene defaults |
| `paletteShellAndChrome` — popup panel | GUI | `paletteShellAndChrome` in `gui-rendering-test` | Retained distinct risk: Swatch selection changes popup chrome/slider/close or scene defaults |
| `paletteFallbackAndRetention` — palette/index normalization | Simulation (palette/index normalization… | `paletteFallbackAndRetention` in `gui-popup-test` | Retained distinct risk: Wrong normalization, complementary mapping, or defaults |
| `paletteFallbackAndRetention` — lifecycle retention | Interaction | `paletteFallbackAndRetention` in `gui-popup-test` | Retained distinct risk: Palette/AV/popup state lost or popup mis-closed across run transitions |
| `immediateRecolorAcrossStates` — state matrix | Interaction | `immediateRecolorAcrossStates` in `gui-popup-test` | Retained distinct risk: Recolor resets frame/AV/resolution/flags, alters geometry/transforms/preview counts, or wrong rendered set |
| `immediateRecolorAcrossStates` — no-op/reference pixel | GUI | `immediateRecolorAcrossStates` in `gui-popup-test` | Retained distinct risk: No-op selection repaints/mutates state; stale recolor in scene/preview/shell pixels |
| `resolutionChangeColorComposition` — geometry/view invariants | Interaction (view state/geometry invari… | `resolutionChangeColorComposition` in `gui-rendering-test` | Retained distinct risk: Resolution setter mutates phase/frame/colors/preview/camera or wave timing formula wrong |
| `resolutionChangeColorComposition` — pure seam matrix | Simulation (Qt harness) | `resolutionChangeColorComposition` in `gui-rendering-test` | Retained distinct risk: Wrong phase color, preview visibility, or impulse render/color counting across flags/levels |
| `resolutionChangeColorComposition` — rendered held palette sweep | GUI | `resolutionChangeColorComposition` in `gui-rendering-test` | Retained distinct risk: Rendered held shells use wrong paired/chosen color or omit newest sphere |
| `resolutionChangeColorComposition` — rendered reciprocal pair | GUI | `resolutionChangeColorComposition` in `gui-rendering-test` | Retained distinct risk: Paired reciprocal colors, omission, or shell rendering wrong in non-held states/flag combos |
| `resolutionPopupLayoutAndAccessibility` — geometry/a11y | GUI | `resolutionPopupLayoutAndAccessibility` in `gui-popup-test` | Retained distinct risk: Popup size/layout, level set, accessibility metadata, or focus policy wrong |
| `resolutionPopupLayoutAndAccessibility` — white indicator pixels | GUI | `resolutionPopupLayoutAndAccessibility` in `gui-popup-test` | Retained distinct risk: Selected level not visibly highlighted or baseline state mislabeled/selectable |
| `resolutionPopupRightClickPlacement` — open/ignored clicks | GUI | `resolutionPopupRightClickPlacement` in `gui-popup-test` | Retained distinct risk: Right-click steals state/opens source popup/repositions popup; right-click inside popup changes resolution; wrong placement or clamp |
| `resolutionPopupSelectionPreservesState` — click selection loop | GUI (with Interaction state assertions) | `resolutionPopupSelectionPreservesState` in `gui-popup-test` | Retained distinct risk: Widget click changes phase/frame/colors/AV/preview/camera or fails to repaint/retain level |
| `resolutionPopupKeyboardAndDismissal` — focus/Tab/ring | GUI | `resolutionPopupKeyboardAndDismissal` in `gui-popup-test` | Retained distinct risk: Tab order skips controls, focus not visible, or ring rendering absent/wrong |
| `resolutionPopupKeyboardAndDismissal` — key selection/dismissal | GUI | `resolutionPopupKeyboardAndDismissal` in `gui-popup-test` | Retained distinct risk: Arrow/Home/End/Space/Enter navigation wrong, wrap missing, Escape/outside click fails, or state not retained |
| `resolutionPopupSessionRetentionAndConfig` — config parsing | Simulation (typed config parsing; Qt ha… | `resolutionPopupSessionRetentionAndConfig` in `gui-popup-test` | Retained distinct risk: Config resolution parser wrong or value not applied to fresh view |
| `resolutionPopupSessionRetentionAndConfig` — session/control transitions | Interaction (with GUI popup visibility … | `resolutionPopupSessionRetentionAndConfig` in `gui-popup-test` | Retained distinct risk: Selection writes config, popup fails to close on run/stop, or level/held state lost; phase signal dependency missing |
| `resolutionPopupCoexistence` — dual-popup state/z-order/focus | GUI | `resolutionPopupCoexistence` in `gui-popup-test` | Retained distinct risk: One popup closes/steals focus/state/moves when interacting with the other; Tab order/z-order wrong |
| `resolutionPopupCoexistence` — context menu/overlap/outside click | Interaction (gesture/outside-click poli… | `resolutionPopupCoexistence` in `gui-popup-test` | Retained distinct risk: Context menu appears, overlapping popup cannot raise, outside click closes one not both, or click swallowed so orbit fails |
| `resolutionPopupControlsAndMinimumView` (`fromLarger=false,true`) | GUI | `resolutionPopupControlsAndMinimumView` in `gui-popup-test` | Retained distinct risk: Popup placement/hit-testing breaks at minimum view, ignored right-click dismisses popup, or starting run leaves popup open/source-resolutio… |
| `resolutionPopupColorIndependence` | GUI | `resolutionPopupColorIndependence` in `gui-popup-test` | Retained distinct risk: Resolution popup chrome/background inherits or changes with chosen/complementary color or alternating phase. |
| `sourcePopup` | GUI | `sourcePopup` in `gui-popup-test` | Retained distinct risk: Source popup input validation, field/slider sync, Escape/outside dismissal or resize clamping wrong. |
| `restartDoesNotPersistAv` | Interaction | `restartDoesNotPersistAv` in `gui-popup-test` | Retained distinct risk: AV value persists across fresh process/session restart. |
| `previewAndGestures` | GUI | `previewAndGestures` in `gui-input-test` | Retained distinct risk: Preview count/AV geometry/rendering wrong, drag accidentally opens popup, close fails, or Running/Paused repaint differs. |
| `projectedMotion` | Interaction | `projectedMotion` in `gui-rendering-test` | Retained distinct risk: Camera zoom/orbit/projection math or source world-to-screen mapping wrong, including DPR scaling. |
| `movingWaveForms` | Simulation | `movingWaveForms` in `gui-rendering-test` | Retained distinct risk: Wave radius/center/emission/surface edge, event horizon, or detached newest wave geometry wrong in rendered output. |
| `stopResetsAndRetainsState` (`Drop`,`Slowdown`) | Interaction | `stopResetsAndRetainsState` in `gui-run-lifecycle-test` | Retained distinct risk: Stop fails to reset frame/point or loses AV/camera/popup dismissal; preview visibility lifecycle wrong. |
| `popupAtMinimumViewSize` | GUI | `popupAtMinimumViewSize` in `gui-popup-test` | Retained distinct risk: Minimum-size view/controls or source popup hit-testing/visibility broken; play fails to dismiss popup. |
| `clampPopupKeepsControlsAccessible` (`fromLarger=false,true`) | GUI | `clampPopupKeepsControlsAccessible` in `gui-popup-test` | Retained distinct risk: Resize/orbit clamping lets source popup cover controls or leave viewport; controls lose top-edge hit region. |
| `resizeKeepsSourceAndControlsAccessible` | GUI | `resizeKeepsSourceAndControlsAccessible` in `gui-popup-test` | Retained distinct risk: Shrinking while source popup is open leaves popup over center source or obscures controls. |
| `delayedRendering` (`Slowdown`,`Drop`) | GUI | `delayedRendering` in `gui-run-lifecycle-test` | Delayed paints can overwrite a pending Slowdown frame or leave Drop behind the wall clock. Also checks that a configuration edit takes effect only on the next clock and repaint alone never advances the frame. |
| `controlsAtMinimumSize` (`previousMinimum={0,0},{180,120}`) | GUI | `controlsAtMinimumSize` in `gui-run-lifecycle-test` | Retained distinct risk: RunControls minimum-size policy, centering, bottom margin or button hit-testing wrong for pre-existing minimum. |
| `runControls` (a: startup/layout/indicators/focus) | GUI | `runControls` in `gui-run-lifecycle-test` | Retained distinct risk: Run controls button count/layout/icon painting/selection border, focus indicator, fixed point rendering or capture I/O wrong. |
| `runControls` (b: run/stop/timer/injected delay) | Interaction | `runControls` in `gui-run-lifecycle-test` | Retained distinct risk: Timer reset/recreation by paint/input, Drop vs Slowdown cadence wrong, frame overshoot corrupts state, Held transition/popup/camera/AV loss… |
| `runControls` (c: held-endpoint interaction/stop) | Interaction | `runControls` in `gui-run-lifecycle-test` | Retained distinct risk: Held AV recalculation, frozen camera reprojection/source hit target, popup placement, or stop-from-held reset/retention wrong. |
| `heldEndpointSceneAndPopup` | Interaction | `heldEndpointSceneAndPopup` in `gui-run-lifecycle-test` | Retained distinct risk: Held endpoint wave geometry/source position/scene rendering, AV recalculation, or frozen source popup placement/dismissal wrong. |
| `newRunFromHeld` (`Drop`,`Slowdown`) | Interaction | `newRunFromHeld` in `gui-run-lifecycle-test` | Retained distinct risk: Restarting from Held fails to reset frame/popup/preview, fires duplicate `runStarted`, or loses camera/AV; held drag should act as outside … |
| `pauseAndResumeControls` (`Drop`,`Slowdown`) | Interaction | `pauseAndResumeControls` in `gui-run-lifecycle-test` | Retained distinct risk: Pause/resume invalidly advances/reset frame, loses camera/projection, leaves popup open/closed wrong, corrupts pause icon/accessibility/ind… |
| `pauseNearEndpointResumeHeld` (L6431), Drop/Slowdown loop | Interaction | `pauseNearEndpointResumeHeld` in `gui-run-lifecycle-test` | Retained distinct risk: Resume from pause near endpoint overshoots/misses exact Held frame 600, leaves timer running, keeps popup open, loses AV, or held render/st… |
| `recalculateAvWhileRunningAndPaused` (L6494), Running edit | Interaction | `recalculateAvWhileRunningAndPaused` in `gui-run-lifecycle-test` | Retained distinct risk: Running AV recalculation fails at the current frame, resets/pauses run, leaves old source drawn, desyncs field/slider, closes/moves popup, … |
| `recalculateAvWhileRunningAndPaused` (L6494), Paused edits + resume/stop | Interaction | `recalculateAvWhileRunningAndPaused` in `gui-run-lifecycle-test` | Retained distinct risk: Paused AV edits mutate simulation frame/phase, move popup, wrong field/slider mapping or source position, stale rendered scene, or Resume/S… |
| `previewHiddenWhileRunningAndPausedAtZero` (L6625), preview gating | GUI | `previewHiddenWhileRunningAndPausedAtZero` in `gui-run-lifecycle-test` | Retained distinct risk: Preview circles leak into Running/Paused zero frame, AV edit emits waves or moves point, popup closes/repositions, or hidden-preview frame … |
| `previewHiddenWhileRunningAndPausedAtZero` (L6625), paused zero-frame UI/session | Interaction | `previewHiddenWhileRunningAndPausedAtZero` in `gui-run-lifecycle-test` | Retained distinct risk: Zero-frame paused AV changes advance frame/emit waves/close popup or lose AV on Stop; Stop fails to restore preview/state. |
| `resolutionPauseAvAndStoppedLifecycle` (L6712), Stopped levels loop | Interaction | `resolutionPauseAvAndStoppedLifecycle` in `gui-run-lifecycle-test` | Retained distinct risk: Stopped preview/AV invalid values accepted, resolution change disturbs preview geometry/render or state, or preview missing. |
| `resolutionPauseAvAndStoppedLifecycle` (L6712), Running→Paused AV/color/reference | Interaction | `resolutionPauseAvAndStoppedLifecycle` in `gui-run-lifecycle-test` | Retained distinct risk: Running/paused AV edits move frame or popup, wrong geometry/point/phase color/impulse routing, preview leaks, pause fails to close popups o… |
| `resolutionPauseAvAndStoppedLifecycle` (L6712), Paused gestures/res/AV | Interaction | `resolutionPauseAvAndStoppedLifecycle` in `gui-run-lifecycle-test` | Retained distinct risk: Camera orbit/zoom mutates simulation frame/phase; paused AV/resolution changes lose AV/frame/phase/color, close/move popup, or fail geometr… |
| `resolutionPauseAvAndStoppedLifecycle` (L6712), Resume/Stop/restart lifecycle | Interaction | `resolutionPauseAvAndStoppedLifecycle` in `gui-run-lifecycle-test` | Retained distinct risk: Stop/restart loses AV/res/color/camera, fails to close popups or reset frame/point, preview does not reappear, or paused image drifts. |
| `resolutionHeldCompositionAndRecalculation` (L7069), pure composition/recalc matrix | Simulation (Qt harness) | `resolutionHeldCompositionAndRecalculation` in `gui-rendering-test` | Retained distinct risk: Held geometry/impulse composition wrong per resolution/mode, AV recalculation alters radii/existence, invalid AV accepted, or resolution ch… |
| `resolutionHeldCompositionAndRecalculation` (L7069), rendered Held parity | GUI | `resolutionHeldCompositionAndRecalculation` in `gui-rendering-test` | Retained distinct risk: Held rendering diverges from reference at any resolution/alternating/complementary mode, preview leaks in Held, or wrong jelenpont color. |
| `resolutionAlternatingCadenceAndRecalculation` (L7194), probe cadence matrix | Simulation (Qt harness) | `resolutionAlternatingCadenceAndRecalculation` in `gui-rendering-test` | Retained distinct risk: Emission cadence/boundary frames wrong, impulse visibility/routing broken at 60/120/180 boundaries, preview state leaks in non-stopped fram… |
| `resolutionAlternatingCadenceAndRecalculation` (L7194), real-view AV/res recalc across states | Interaction | `resolutionAlternatingCadenceAndRecalculation` in `gui-rendering-test` | Retained distinct risk: AV or resolution changes disturb frame/phase/jelenpont/camera, emit wrong held render totals, leak preview, accept invalid AV, or lose stat… |
| `resolutionTimingModesAndLoad` (L7389), real timing/load | GUI | `resolutionTimingModesAndLoad` in `gui-run-lifecycle-test` | Retained distinct risk: Real QChronoTimer scheduling drifts or starves under paint stalls, Slowdown misses/duplicates frames or Drop fails to skip, or first-frame … |
| `resolutionTimingModesAndLoad` (L7389), per-paint emission/render invariants | Simulation (Qt harness) | `resolutionTimingModesAndLoad` in `gui-run-lifecycle-test` | Retained distinct risk: Resolution or emitted shell set drops under load, wave count diverges from frame/level, impulses missing in complementary display, or pause… |
| `alternatingTimingModes` (L7523), FrameSchedule pure | Simulation (Qt harness) | `alternatingTimingModes` in `gui-run-lifecycle-test` | Retained distinct risk: Drop/Slowdown schedule math diverges, Slowdown advances more than one frame per slot, deadline rounding wrong, endpoint overshoots beyond60… |
| `alternatingTimingModes` (L7523), pure geometry/impulses matrix | Simulation (Qt harness) | `alternatingTimingModes` in `gui-run-lifecycle-test` | Retained distinct risk: Geometry or impulse visibility depends on which timing path produced frame, or final-frame visible counts/route wrong at any av/level. |
| `alternatingTimingModes` (L7523), real-clock alternating run per mode | Interaction | `alternatingTimingModes` in `gui-run-lifecycle-test` | Retained distinct risk: Real run fails to cross t=1 alternating boundary correctly, paints backwards/duplicate/leaks preview/color-mismatches, pause/resume freezes… |
| `resolutionFullRunLoadAndHeldLifecycle` (L7715), full-run load/cadence at res10 | GUI | `resolutionFullRunLoadAndHeldLifecycle` in `gui-run-lifecycle-test` | Retained distinct risk: Real-clock full run under load fails to reach Held, Slowdown skips frames or finishes too early, Drop paints stale/intermediate frames afte… |
| `resolutionFullRunLoadAndHeldLifecycle` (L7715), dense/held geometry+impulse accounting | Simulation (Qt harness) | `resolutionFullRunLoadAndHeldLifecycle` in `gui-run-lifecycle-test` | Retained distinct risk: Geometry wave/radius/center or visible impulse totals wrong at high density/held after AV/resolution changes or exit resolutions; invalid w… |
| `resolutionFullRunLoadAndHeldLifecycle` (L7715), Held popup/AV/res and exit lifecycle | Interaction | `resolutionFullRunLoadAndHeldLifecycle` in `gui-run-lifecycle-test` | Retained distinct risk: Held endpoint fails to keep popups anchored/state frozen, AV/res edits reset run or close popups, exit/Play/Stop from Held loses AV/res/cam… |
| `resolutionFullRunLoadAndHeldLifecycle` (L7715), rendered/pixel preview and reference parity | GUI | `resolutionFullRunLoadAndHeldLifecycle` in `gui-run-lifecycle-test` | Retained distinct risk: Rendered held/running/stopped frames diverge from reference, restored preview missing/wrong-color shell or complementary bleed, or pixel pr… |
| `alternatingAvPauseHeldStopAndResolutionInteractions` / deterministic state matrix | GUI (hybrid Simulation/Interaction asse… | `alternatingAvPauseHeldStopAndResolutionInteractions` in `gui-run-lifecycle-test` | Retained distinct risk: Render diverges from equivalent reference after state/AV/resolution change; wrong alternating/complementary impulse subset or totals; stale… |
| `alternatingAvPauseHeldStopAndResolutionInteractions` / resolution popup matrix | GUI | `alternatingAvPauseHeldStopAndResolutionInteractions` in `gui-run-lifecycle-test` | Retained distinct risk: Popup resolution selection loses frame/phase/AV or color/alternation state; popup moves/closes unexpectedly; transform changes; preview/ren… |
| `alternatingHeldLifecycleAndPreview` / stopped preview mode matrix | GUI | `alternatingHeldLifecycleAndPreview` in `gui-run-lifecycle-test` | Retained distinct risk: Stopped preview depends wrongly on impulses/resolution/alternating/complementary mode; AV/preview geometry or rendered shell color stale; i… |
| `alternatingHeldLifecycleAndPreview` / real-clock run, pause, resume, stop, Held | Interaction (real Qt timer/paint/widget… | `alternatingHeldLifecycleAndPreview` in `gui-run-lifecycle-test` | Retained distinct risk: Run/pause/resume/stop/held transition errors; clock timer left active; pause at wrong phase or frame; AV edit resets phase/frame or fails w… |
| `alternatingHeldLifecycleAndPreview` / held popup, camera, restart, final Stop | Interaction | `alternatingHeldLifecycleAndPreview` in `gui-run-lifecycle-test` | Retained distinct risk: Held recalculation/restart drops retained AV/resolution/color/camera transform; popup remains/open leaks into new run; stop fails to restor… |
| `translucentSurfaces` | GUI | `translucentSurfaces` in `gui-rendering-test` | Retained distinct risk: Surface opacity/blending wrong; rim/bright edge or falloff missing; additive compositing coefficient wrong; background/outside shell contam… |
| `surfaceAcrossViewportBoundary` | GUI | `surfaceAcrossViewportBoundary` in `gui-rendering-test` | Retained distinct risk: Shell clipped/dropped at viewport edge or radius crossing boundary; shell texture changes with widget resize; large-radius coverage/fill di… |
| `projectedShells` | GUI | `projectedShells` in `gui-rendering-test` | Retained distinct risk: Projected shell edges missing at small/large radii, disappear after zoom/frame step, or orbit breaks shell edge/shading; wrong fixed-point/… |
| `liveInputAndBackground` | GUI | `liveInputAndBackground` in `gui-input-test` | Retained distinct risk: Background/paint surface wrong or shadows enabled; orbit/wheel fails to repaint live; eye translation instead of orbit; light moves with ca… |
| `fixedPointAcrossZoomAndResize` | Interaction (camera zoom/resize policy;… | `fixedPointAcrossZoomAndResize` in `gui-input-test` | Retained distinct risk: Extreme zoom/clamp loses fixed point or projection/color; asymmetric resize shifts/scale-breaks fixed point; zero/invalid zoom state; rende… |
| `diagonalOrbitIgnoresEventCoalescing` | Interaction | `diagonalOrbitIgnoresEventCoalescing` in `gui-input-test` | Retained distinct risk: Orbit accumulator depends on coalesced/intermediate mouse-move events, so a diagonal drag yields different rotation; event coalescing chang… |
| `orbitThroughVerticalAndRestart` | Interaction | `orbitThroughVerticalAndRestart` in `gui-input-test` | Retained distinct risk: Vertical/diagonal orbit degenerates/gimbal-locks or flips projection; different press position changes rotation result; reversing drag does… |
| `wheelDirectionAndLimits` | Interaction | `wheelDirectionAndLimits` in `gui-input-test` | Retained distinct risk: Wheel sign/direction reversed; horizontal/zero/pixel/angle deltas misapplied; zoom not invertible; clamp not enforced/stuck; projection cor… |
| `resizePreservesScale` | Interaction | `resizePreservesScale` in `gui-input-test` | Retained distinct risk: Resize changes zoom/scale or projection; zero-size widgets still produce a frame instead of `nullopt`; DPR handling breaks projection scale… |
| `previewCircleGeometry` | Simulation (Qt harness) | `previewCircleGeometry` in `gui-rendering-test` | Retained distinct risk: Preview circle radius/count/center formula wrong; AV offsets wrong or sign/origin-axis inverted; circles not hidden outside Stopped/frame 0… |

### Extraction checks added after S0 (all retained)

| Selector | Topic executable | Purpose / distinct risk |
| --- | --- | --- |
| `alternatingAvPauseHeldStopAndResolutionInteractions` | `gui-run-lifecycle-test` | Retained extraction check. |
| `alternatingBoundariesGapsAndMotion` | `gui-rendering-test` | Retained extraction check. |
| `alternatingConfigurationAndIndependence` | `gui-run-lifecycle-test` | Retained extraction check. |
| `alternatingHeldLifecycleAndPreview` | `gui-run-lifecycle-test` | Retained extraction check. |
| `alternatingTimingModes` | `gui-run-lifecycle-test` | Retained extraction check. |
| `cameraEngineParity` | `gui-input-test` | Qt live gesture/wheel/popup path parity with pure Camera under the internal-API exception. |
| `clampPopupKeepsControlsAccessible` | `gui-popup-test` | Retained extraction check. |
| `colorControlKeyboardAndDirtyAv` | `gui-popup-test` | Retained extraction check. |
| `complementaryDisplayRecolor` | `gui-popup-test` | Retained extraction check. |
| `complementaryDisplaySurfaceParity` | `gui-rendering-test` | Retained extraction check. |
| `configIndependenceForColors` | `gui-run-lifecycle-test` | Retained extraction check. |
| `controlsAtMinimumSize` | `gui-run-lifecycle-test` | Retained extraction check. |
| `delayedRendering` | `gui-run-lifecycle-test` | Retained extraction check. |
| `diagonalOrbitIgnoresEventCoalescing` | `gui-input-test` | Retained extraction check. |
| `fixedPointAcrossZoomAndResize` | `gui-input-test` | Retained extraction check. |
| `geometryDesktopHelperForwardsCore` | `gui-rendering-test` | Session geometry adapter parity, invalid resolution fallback and virtual wake boundaries. |
| `heldEndpointColorComposition` | `gui-rendering-test` | Retained extraction check. |
| `heldEndpointSceneAndPopup` | `gui-run-lifecycle-test` | Retained extraction check. |
| `immediateRecolorAcrossStates` | `gui-popup-test` | Retained extraction check. |
| `jelenpontPhaseColorAndBoundary` | `gui-rendering-test` | Retained extraction check. |
| `liveInputAndBackground` | `gui-input-test` | Retained extraction check. |
| `movingWaveForms` | `gui-rendering-test` | Retained extraction check. |
| `newRunFromHeld` | `gui-run-lifecycle-test` | Retained extraction check. |
| `orbitThroughVerticalAndRestart` | `gui-input-test` | Retained extraction check. |
| `paletteDefinition` | `gui-rendering-test` | Retained extraction check. |
| `paletteFallbackAndRetention` | `gui-popup-test` | Retained extraction check. |
| `paletteRenderingAtRest` | `gui-rendering-test` | Retained extraction check. |
| `paletteShellAndChrome` | `gui-rendering-test` | Retained extraction check. |
| `pauseAndResumeControls` | `gui-run-lifecycle-test` | Retained extraction check. |
| `pauseNearEndpointResumeHeld` | `gui-run-lifecycle-test` | Retained extraction check. |
| `phaseImpulseRenderingAndOmission` | `gui-rendering-test` | Retained extraction check. |
| `popupAtMinimumViewSize` | `gui-popup-test` | Retained extraction check. |
| `popupColorControl` | `gui-popup-test` | Retained extraction check. |
| `previewAndGestures` | `gui-input-test` | Retained extraction check. |
| `previewCircleGeometry` | `gui-rendering-test` | Retained extraction check. |
| `previewHiddenWhileRunningAndPausedAtZero` | `gui-run-lifecycle-test` | Retained extraction check. |
| `projectedMotion` | `gui-rendering-test` | Retained extraction check. |
| `projectedShells` | `gui-rendering-test` | Retained extraction check. |
| `recalculateAvWhileRunningAndPaused` | `gui-run-lifecycle-test` | Retained extraction check. |
| `resizeKeepsSourceAndControlsAccessible` | `gui-popup-test` | Retained extraction check. |
| `resizePreservesScale` | `gui-input-test` | Retained extraction check. |
| `resolutionAlternatingCadenceAndRecalculation` | `gui-rendering-test` | Retained extraction check. |
| `resolutionChangeColorComposition` | `gui-rendering-test` | Retained extraction check. |
| `resolutionFormsAppearanceAndPreview` | `gui-rendering-test` | Retained extraction check. |
| `resolutionFullRunLoadAndHeldLifecycle` | `gui-run-lifecycle-test` | Retained extraction check. |
| `resolutionHeldCompositionAndRecalculation` | `gui-rendering-test` | Retained extraction check. |
| `resolutionPauseAvAndStoppedLifecycle` | `gui-run-lifecycle-test` | Retained extraction check. |
| `resolutionPopupCoexistence` | `gui-popup-test` | Retained extraction check. |
| `resolutionPopupColorIndependence` | `gui-popup-test` | Retained extraction check. |
| `resolutionPopupControlsAndMinimumView` | `gui-popup-test` | Retained extraction check. |
| `resolutionPopupKeyboardAndDismissal` | `gui-popup-test` | Retained extraction check. |
| `resolutionPopupLayoutAndAccessibility` | `gui-popup-test` | Retained extraction check. |
| `resolutionPopupRightClickPlacement` | `gui-popup-test` | Retained extraction check. |
| `resolutionPopupSelectionPreservesState` | `gui-popup-test` | Retained extraction check. |
| `resolutionPopupSessionRetentionAndConfig` | `gui-popup-test` | Retained extraction check. |
| `resolutionTimingModesAndLoad` | `gui-run-lifecycle-test` | Retained extraction check. |
| `restartDoesNotPersistAv` | `gui-popup-test` | Retained extraction check. |
| `restartDoesNotPersistColor` | `gui-popup-test` | Retained extraction check. |
| `roleAdapterColorMapping` | `gui-rendering-test` | Production Session role-to-palette mapping and source-phase boundaries. |
| `runControls` | `gui-run-lifecycle-test` | Retained extraction check. |
| `sessionCameraPhasesTest` | `gui-input-test` | Camera/zoom control in every run phase. |
| `sessionCoherentPresentationTest` | `gui-input-test` | One presented FrameView across projection/hit/preview/paint. |
| `sessionCommandPathTest` | `gui-input-test` | Session command path and popup effects. |
| `sessionDesktopDraftInputTest` | `gui-run-lifecycle-test` | Desktop lifecycle draft input before start. |
| `sessionDesktopHeldEndpointTest` | `gui-run-lifecycle-test` | Desktop lifecycle Held endpoint. |
| `sessionDesktopLifecycleTest` | `gui-run-lifecycle-test` | Desktop EmissionClock/SessionDriver lifecycle. |
| `sessionDriverDelayedPaintAndReadErrorTest` | `gui-run-lifecycle-test` | Delayed paint token and read-error path. |
| `sessionDriverHeldEndpointTest` | `gui-run-lifecycle-test` | Held endpoint driver state. |
| `sessionDriverLifecycleTest` | `gui-run-lifecycle-test` | Virtual session-driver lifecycle and edit dispatch. |
| `sessionDriverReentrantCancellationTest` | `gui-run-lifecycle-test` | Reentrant callback cancellation. |
| `sessionDriverStalePaintTokenTest` | `gui-run-lifecycle-test` | Stale paint token rejection. |
| `sessionDriverStaleWakeTokenTest` | `gui-run-lifecycle-test` | Stale wake token rejection. |
| `sessionInputRoutingTest` | `gui-input-test` | Session-backed input routing and hit/overlay consumption. |
| `sessionPopupAccessibilityFocusTest` | `gui-popup-test` | Popup accessibility, focus and announcement behavior. |
| `sessionPopupEffectsCoexistenceTest` | `gui-popup-test` | Popup effects, coexistence and Held endpoint. |
| `sourcePopup` | `gui-popup-test` | Retained extraction check. |
| `startupBesideExecutableConfig` | `gui-run-lifecycle-test` | Config lookup beside the executable and explicit config path. |
| `startupDecoderLegacyParity` | `gui-run-lifecycle-test` | Session startup settings parity with test-local file readers. |
| `startupDecoderProbeWiring` | `gui-run-lifecycle-test` | Two-process chaos-session-probe startup/argument wiring. |
| `stopResetsAndRetainsState` | `gui-run-lifecycle-test` | Retained extraction check. |
| `surfaceAcrossViewportBoundary` | `gui-rendering-test` | Retained extraction check. |
| `translucentSurfaces` | `gui-rendering-test` | Retained extraction check. |
| `wheelDirectionAndLimits` | `gui-input-test` | Retained extraction check. |

### Coverage and timing evidence (REQ-07)

| Comparison | Revision / build | Command / procedure | Executed cases | Skips | Elapsed / notes |
| --- | --- | --- | --- | --- | --- |
| S0 baseline | `f5a920b8a6fffa6357aa8e6876c4c6977bf5eeb6` | serial `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` | 2 desktop suites, 71 testcases/DPR (69 selectors) | 0 | default 225.16 s + DPR2 274.02 s = 499.19 s (host ai-laptop, Debug, Qt 6.12.1). |
| Integrated pre-split | `e77f252af61819f650cd461b1fbce2163a780b78` | serial full desktop gate in G3/T3 rerun | 18/18 registered cases (2 desktop + 16 Qt-free) | 0 recorded | 666.42 s full desktop; 16/16 Qt-free testing-on gate 72.18 s. |
| Optimized dev build | baseline `8958e6eec1cd9496d828afa45524518dea335037` + 4.1 working tree | `./src/compile.sh` then `cmake --build build/space-view --parallel 3` | 25 registrations (8 GUI topic + 1 dispatcher + 16 Qt-free); 4 topic targets + dispatcher + probe built | 0 | incremental compile 3.43 s; clean Qt-free build passed in subagent run; focused per-topic DPR1 runs: rendering 212 ms, input 60 ms, popup 53 ms, run-lifecycle 591 ms; dispatcher compatibility CTest 2.37 s. |
| Optimized Qt-free serial | same | `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` | 16/16 | 0 | 66.17 s (architecture guards 61.54 s). |
| Optimized Qt-free parallel | same | same + `-j 4` | 16/16 identical outcomes | 0 | 62.79 s; all tests ran in isolated build working directories; no Qt-free shared-lock holder; the 9 GUI cases serialize on `desktop-display` (+`clock` for run-lifecycle). |
| Optimized full serial during implementation | 4.1 dev and review states | `ctest --test-dir build/space-view --output-on-failure` | 25/25 twice | No CTest skips reported | 617.50 s dev, 618.69 s review. Run `20261231-181905-099d`, `verify/verify-4.1-dev-1-1-1.stdout.log` and `verify/verify-4.1-review-1-2-1.stdout.log`. |
| Final optimized serial | `7b060a7` | `tests/architecture/verify-full-desktop.sh` | 25/25, including 8 QTest suites | 0 | 633 s (whole seconds in JUnit). |
| Final optimized parallel | `7b060a7` | Separate GUI and Qt-free builds, concurrent CTest processes | 9/9 + 16/16 | 0 | 562.39 s. See [final verification](#final-verification) for scheduling and timing comparisons. |

Coverage change: 7 pure/oracle duplicate baseline selectors removed (geometryDerivation, resolutionCadenceGeometry, frameDeadlines, configuration, previewConfiguration, startupResolutionAndAlternatingConfiguration, complementaryDisplayImpulseRendering) with the passing replacements listed above; all other 62 baseline selectors and 21 extraction selectors retained with names/assertions; 16 Qt-free suites remain registered once per configuration; no production behavior, config bytes, tolerance or scenario limit changed. Fault-injection proof: injected zero-radius frame-60 shell in `src/simulation/internal/geometry.cpp` made `geometry-test` and `geometryDesktopHelperForwardsCore` fail on the same mismatch (`oracle.waves.size 0 vs snapshot 1`, `10 vs 11`), then restored green; parser fallback fault made `startup-test` and `startupDecoderLegacyParity` fail; schedule deadline +1 ns fault made `schedule-test` fail (baseline `frameDeadlines` failed too). Note: the pre-split `geometryDerivation`/`resolutionCadenceGeometry` bodies only exercised the test-local oracle, which is why they were retired in favor of the production `geometry-test`/adapter check rather than used as production fault detectors.

### Final verification

On 2027-01-01 the post-merge audit verified the optimized candidate `7b060a7ec783a20c6aada85128703304c0d1348e`. It supplies the evidence missing from the [2026-12-31 retrospective](../epic-test-optimization-retrospective.md#verdict). The dev-session log below describes the earlier state.

- **Coverage and selection (REQ-01–05).** Reconciled all 125 [S0 inventory rows](../../../../initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-result.md) with the table above, including the GUI owner and delayed-paint risk for `delayedRendering`. All 83 retained and added selectors ran at both DPRs. Rendering, input, popup and lifecycle recorded 22, 14, 23 and 32 passes per DPR respectively, including setup and cleanup. The dispatcher compatibility case and 16 distinct Qt-free registrations also passed.
- **Resource isolation (REQ-06).** After serial verification, two CTest processes ran on `ai-laptop` with separate build and temporary directories. `build/space-view -R '^space-view-' -j1` serialized all display and clock users (11:55:29–12:04:51 UTC, 562.38 s); `build/tools-ON -R '^chaos-' -j3` ran the independent Qt-free group (11:55:29–11:56:59 UTC, 90.21 s). Both used `--no-tests=error --output-on-failure --output-junit`. The 25 case names and outcomes and 182 named QTest passes matched, with no failed, skipped, disabled or blacklisted cases. Total elapsed time fell by about 71 s (11.2%) in this pair of runs. Only the two lifecycle cases held the clock lock; together they took 465.18 s in the concurrent run.
- **Desktop, Tools and shared behavior (INV-1–3).** The [program acceptance record](../../../../../program-chaos-simulation.md#five-module-migration-acceptance) records the clean builds, offscreen and native checks, isolated Tools run, and the same-revision comparison in both timing modes. All 15 native xcb selectors ran sequentially before the parallel comparison. Separate human observations remain **unverified** under the [2026-12-29 owner waiver](../epic-test-optimization.md#notes).

**Comparable serial timings (REQ-07).** The original S0 measurement used Debug. On 2027-01-01 we measured both historical revisions in clean detached worktrees with the final candidate's settings on `ai-laptop`: GNU C++ 13.3, Unix Makefiles, empty `CMAKE_BUILD_TYPE` and `CMAKE_CXX_FLAGS`, bundled Qt 6.12.1. Each build used `./src/compile.sh` and `cmake --build build/space-view --parallel 3`. Serial CTest used `--test-dir build/space-view --output-on-failure --output-junit` with offscreen Qt at default scale and `QT_SCALE_FACTOR=2`. The historical measurements explicitly set `CTEST_PARALLEL_LEVEL=1`. The final column uses CTest wall time and excludes builds. Other test columns sum individual JUnit durations.

| Revision | CTest passed | Skips | Build (s) | Qt-free (s) | DPR 1 (s) | DPR 2 (s) | Dispatcher (s) | Serial wall (s) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| S0 `f5a920b` | 2/2 | 0 | 36.69 | — | 211.89 | 242.22 | — | 454.11 |
| Integrated `e77f252` | 18/18 | 0 | 73.68 | 63.52 | 259.13 | 291.00 | — | 613.66 |
| Optimized `7b060a7` | 25/25 | 0 | ~126 | 81.26 | 259.56 | 287.74 | 4.86 | 633 |

The final build estimate uses the fresh audit build log's creation and last-write timestamps (126.40 s). Other build work overlapped that build. The final serial JUnit reports whole seconds. Timings are single observations, with no speed target.

S0 had 69 GUI selectors per DPR. The integrated version added 21 selectors and 16 Qt-free cases. The optimized version retained all 21 additions and replaced seven baseline duplicates. Matching the executed names confirmed 83 selectors per DPR. The two GUI topic totals together fell by 2.83 s from the integrated run. Overall serial time **increased by about 19 s (3.2%)**: the architecture guard case grew from 58.98 to 76.59 s (131 to 171 fixtures), and the dispatcher added 4.86 s. The separate 11.2% parallel reduction compares two runs of `7b060a7` only.

**Evidence location.** The executed serial verifier produced `build/space-view/Testing/full-desktop-{junit.xml,lasttest.log,revision.txt}` in the `chaos-simulation` worktree. The revision file identifies a clean checkout. The saved LastTest log contains only start and end markers; the JUnit output supplies the per-case statuses, timings and eight QTest totals. The local archive `_bmad-output/test-artifacts/functional-audit-7b060a7.tar.gz` (SHA-256 `4068680c93c209ccdda16ce61603e59486b64c1ed5d90e4badbc140971d9d74d`) preserves those files, `parallel.log`, `gui.xml`, `pure.xml`, `native.log`, `tools-isolation.log`, `cli.log`, `joint-final.log`, fixture sources and scenarios. Raw test artifacts stay outside version control.

The local archive `_bmad-output/test-artifacts/migration-timings-7b060a7.tar.gz` (SHA-256 `22612cc3d0b0e67509cd650e4ebeb9e5e0f8167721eb8af1245174ed503293b4`) contains the historical build and CTest logs, both JUnit reports, full LastTest logs and comparison scripts. CTest truncated S0's embedded stdout at 1024 bytes. The complete `s0-lasttest.log` confirms 71 passes at each DPR, including setup and cleanup, with no failures, skips or blacklisted rows. The pre-split run recorded 92 passes per DPR on the same basis.

### Verification performed (dev session)

- `./src/compile.sh && cmake --build build/space-view --parallel 3` -> pass; all 4 topic targets, dispatcher, probe, Qt-free targets built; gui-popup-test and gui-run-lifecycle-test declare chaos-session-probe build dependencies.
- `ctest --test-dir build/space-view -N` -> 25 tests: 8 GUI topic cases (4 topics x default/DPR2) + 1 dispatcher + 16 Qt-free suites.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -> 16/16 passed (66.17 s); `-j 4` -> 16/16 passed (62.79 s).
- `QT_QPA_PLATFORM=offscreen ./build/space-view/space-view-test -functions` -> 83 selectors; topic counts 20/12/21/30; unknown selector exits 2.
- Focused direct topic runs DPR1: `gui-rendering-test geometryDesktopHelperForwardsCore` (212 ms), `gui-input-test cameraEngineParity` (60 ms), `gui-popup-test sourcePopup` (53 ms), `gui-run-lifecycle-test startupDecoderProbeWiring` (591 ms) -> all passed, 0 skipped.
- Dispatcher compatibility DPR1 and `QT_SCALE_FACTOR=2`: `space-view-test geometryDesktopHelperForwardsCore cameraEngineParity sourcePopup sessionDriverLifecycleTest -platform offscreen` -> all 4 routed/passed at both DPRs (3 cases each incl. init/cleanup).
- `python3 tests/architecture/test_guards.py --root .` (via `chaos-architecture-guards`) -> passed 132/132 fixtures; `python3 tests/architecture/guard.py check --root . --allowlist tests/architecture/allowlist.json` -> OK.
- `git diff --exit-code 8958e6e -- src/config.toml` -> clean (startup bytes unchanged).
- `ctest --test-dir build/space-view -R '^space-view-dispatcher$' --output-on-failure` -> 1/1 passed (2.37 s); checks `-functions` 83 selectors, focused multi-topic DPR1/DPR2, `sourcePopup()` normalization, unknown selector rejection, multi-topic `-o` rejection, single-topic report, and CTest JSON metadata.
- CTest JSON properties inspected: all 9 GUI cases have `RESOURCE_LOCK=desktop-display`; run-lifecycle cases add `clock`; DPR2 topic cases have `QT_SCALE_FACTOR=2`.


### Review patches applied

- Dispatcher: multi-topic `-o`/`-output` now fails cleanly with exit 2 before creating the file (single-topic forwarding preserved); extra Qt/QTest value-taking options accepted; selectors copied from `-functions` with trailing `()` are normalized while preserving `:data` tags.
- CMake: `gui-popup-test` and `gui-run-lifecycle-test` depend on `chaos-session-probe`; new CTest `space-view-dispatcher` runs `src/gui/dispatcher-compat-test.sh` with `desktop-display` lock and validates dispatcher behavior plus CTest JSON metadata (registrations, DPR2 env, resource locks, lock-free non-GUI suites).
- Docs/architecture: `tests/gui/TESTING.md` corrected attribution/QFINDTESTDATA/lock wording; `PROPOSALS.md` updated to the 25-case roster and adds `Other` proposals for stale paths/selectors in Interaction- and Simulation-owned guides; allowlist/inventory/isolation matrix/test guards/trusted scope include the dispatcher script and 9 GUI CTest cases.

### Follow-up review patches applied

- Dispatcher: `optionTakesValue()` now covers the supported Qt/QtTest value-taking options (`-repeat`, `-perfcounter`, `-median`, `-minimumtotal`, `-minimumvalue`, `-style`, `-session`); unsupported `-fontengine`/`-title` were verified rejected by Qt 6.12 test binaries and deliberately not added.
- Dispatcher compatibility script: compares exact per-topic selector rosters (20/12/21/30) against each topic binary; asserts requested focused tests pass while unrequested same-topic tests stay absent, including two-selector same-topic runs and a direct focused topic binary invocation; routes config/probe selectors at both DPRs; adds a synthetic sibling-binary harness for selectorless fan-out, selectorless failure aggregation, selectorless `-o` rejection, child failure/crash exit propagation, value-taking option forwarding and `QT_SCALE_FACTOR=2` child environment; CTest metadata checks the exact nine GUI names, per-case command/working directory, DPR1/DPR2 environments and clock lock only on run-lifecycle.
- Architecture guard: verifies four separate `qt_add_executable` topic targets, their exact source/header lists and the dispatcher's dependencies on all four topic targets.
- Docs: `tests/gui/TESTING.md` canonical desktop roster now names the nine GUI cases including `space-view-dispatcher`.

## Plan Change Log

Empty until review loopback.

## Review Triage Log

### 2026-12-31 — Review pass
- verdicts: 23 findings — high 0, medium 11, low 11, false 1, maybe-false 0
- findings:
  - `[medium]` `[patch]` `-o`/`-output` forwarded to every topic truncates/overwrites reports — fixed: multi-topic output options rejected with exit 2 before spawning; single-topic output verified by dispatcher test.
  - `[medium]` `[patch]` parenthesized selectors from `-functions` matched but forwarded with `()` failing in child — fixed: selector normalization strips the function-name `()` while preserving `:data`.
  - `[medium]` `[patch]` topic targets spawning `chaos-session-probe` lacked build dependencies — fixed: `add_dependencies` added for `gui-popup-test` and `gui-run-lifecycle-test`; focused source deletion/rebuild verified.
  - `[low]` `[patch]` `tests/gui/TESTING.md` wrongly attributed popup checks to `gui-input-test.cpp` — fixed wording.
  - `[low]` `[patch]` `tests/gui/TESTING.md` claimed every topic keeps `QFINDTESTDATA("../config.toml")` — fixed: config lookup documented in run-lifecycle/config topic and probe from `src/gui/`.
  - `[low]` `[patch]` isolation-matrix note claimed all topics share `clock` lock — fixed: all nine GUI cases share `desktop-display`; only run-lifecycle adds `clock`.
  - `[low]` `[patch]` `tests/interaction/TESTING.md:59` still mentioned retired `frameDeadlines` — captured as an `Other` proposal (Interaction-owned guide).
  - `[low]` `[patch]` `tests/simulation/TESTING.md:93` still pointed at deleted `src/gui/space-view-test.cpp` — captured as an `Other` proposal (Simulation-owned guide).
  - `[medium]` `[patch]` dispatcher compatibility had no automated runtime test — fixed: new `space-view-dispatcher` CTest script exercising routing, `-functions`, DPR2, normalized selector, unknown selector, output handling.
  - `[medium]` `[patch]` new guard test did not cover CMake/CTest metadata or selector inventory — fixed: guard asserts dispatcher script/CMake registration/locks/probe deps and dispatcher script asserts 83 selectors and CTest JSON properties.
  - `[medium]` `[patch]` Edge-case duplicate: multi-topic `-o` overwrite — covered by the dispatcher output handling patch.
  - `[medium]` `[patch]` dispatcher lacked behavioral verification — covered by new `space-view-dispatcher` CTest.
  - `[medium]` `[patch]` CTest DPR/lock metadata unverified — covered by CTest JSON assertions in dispatcher test.
  - `[medium]` `[patch]` `-o` in `Other findings` — covered by output handling patch.
  - `[low]` `[patch]` `tests/gui/TESTING.md` popup attribution duplicate — fixed with wording patch.
  - `[low]` `[reject]` Intent alignment: split GUI topics cannot run concurrently and clock lock is only on run-lifecycle — all four topic suites use real QTest waits/QTRY/QChronoTimer paths and are conservatively classified as display/clock-competing; serializing them preserves identical serial/parallel outcomes while the 16 independent Qt-free suites demonstrate parallel execution (66.17 s serial vs 62.79 s `-j 4`, identical outcomes). Not worth relaxing locks and risking timing flake.
  - `[medium]` `[patch]` Intent alignment: dispatcher option forwarding incomplete (`-o`/value-taking options) and `-functions` pseudo-selector duplicates claim — fixed value-taking option list and multi-topic output rejection; verified QTest `-functions` returns 83 unique real selectors (no init/cleanup entries).
  - `[medium]` `[patch]` Intent alignment: guard test only checked source layout — fixed by adding runtime dispatcher/CTest metadata script and expanded guard assertions.
  - `[false]` `[reject]` Intent alignment: shared helper header not scoped to consumers — header lives in anonymous namespace under test source policy, is included only by the four GUI topic TUs (the declared consumers), has no production include, no test bodies and no internal Interaction headers; no production or test defect occurs.
  - `[low]` `[patch]` Intent alignment: `tests/simulation/TESTING.md` stale path — captured in `PROPOSALS.md` `Other proposals` for the Simulation-owned guide.
  - `[low]` `[patch]` Repo rules: `tests/gui/TESTING.md:63` popup ownership mismatch — fixed wording.
  - `[low]` `[patch]` Repo rules: Simulation guide stale path not captured in proposals — added `PROPOSALS.md` entry.
  - `[low]` `[patch]` Repo rules: isolation-matrix note clock-lock claim — fixed note.

### 2026-12-31 — Follow-up review pass
- verdicts: 20 findings — high 0, medium 9, low 10, false 1, maybe-false 0
- findings:
  - `[medium]` `[patch]` Blind Hunter: dispatcher option list misses supported Qt/QtTest value-taking options (`-style`, `-session`, and test options such as `-repeat`) — fixed: added supported options to `optionTakesValue()`; verified `-fontengine`/`-title` are rejected by Qt 6.12 test binaries and kept out; synthetic harness asserts forwarding.
  - `[low]` `[reject]` Blind Hunter: `runTopic()` waits without a timeout — rejected: direct topic executions already run unbounded for long endpoint selectors (20 s+) and full suites (minutes); adding a hard timeout/kill branch is complexity not warranted by a demonstrated hung-run failure and CTest can impose external timeouts.
  - `[medium]` `[patch]` Blind Hunter: selectorless dispatcher branch and selectorless `-o` rejection untested — fixed: synthetic sibling harness runs all four topics in selectorless mode, verifies failure aggregation, and asserts selectorless `-o` exits non-zero before spawning or creating output.
  - `[medium]` `[patch]` Blind Hunter: dispatcher never checked for nonzero child exit propagation — fixed: synthetic `fakeFail`/`fakeCrash` children verify non-zero dispatcher exits.
  - `[medium]` `[patch]` Blind Hunter: selector checks use aggregate count and spot checks only, with no per-topic roster — fixed: script now diffs exact sorted selector lists for each topic (20/12/21/30) against the topic binaries.
  - `[low]` `[patch]` Blind Hunter: metadata does not assert non-lifecycle topics lack `clock` lock — fixed: per-case metadata check asserts `clock` only on run-lifecycle cases.
  - `[low]` `[patch]` Blind Hunter: metadata does not assert default cases lack DPR2 environment — fixed: checks default cases have no `QT_SCALE_FACTOR` and `-dpr2` cases have `QT_SCALE_FACTOR=2`.
  - `[low]` `[patch]` Blind Hunter: DPR2 focused run only checks suite start lines, not propagated DPR environment — fixed: synthetic child logs `QT_SCALE_FACTOR=2` received from the dispatcher.
  - `[low]` `[patch]` Blind Hunter: metadata check skips exact `space-view` name and does not verify event commands/working directories — fixed: exact nine-GUI-case set rejects leftovers, and per-case command, arguments and working directory are asserted.
  - `[low]` `[patch]` Blind Hunter: guard does not check four separate `qt_add_executable` topic targets or dispatcher dependencies — fixed: `test_live_split_gui_suites` now parses four separate topic target blocks, exact sources and `space-view-test` dependencies.
  - `[low]` `[patch]` Blind Hunter: canonical desktop run description lists 24 cases and omits dispatcher — fixed: `tests/gui/TESTING.md` names the nine GUI cases including `space-view-dispatcher`.
  - `[medium]` `[patch]` Edge Case Hunter: `optionTakesValue()` misses `-repeat`, `-perfcounter`, `-median`, `-minimumtotal`, `-minimumvalue`, `-style`, `-session` — fixed: added all supported options and covered forwarding in the synthetic harness.
  - `[medium]` `[patch]` Verification Gap: focused selector filtering is not verified against running unrequested cases — fixed: assertions require requested PASS lines, reject unrequested popup/run-lifecycle cases, verify a two-selector same-topic run and a direct focused topic binary run.
  - `[medium]` `[patch]` Verification Gap: child failure/crash exit status is not observed — fixed: synthetic failing and crashing topic binaries verify the dispatcher returns non-zero.
  - `[medium]` `[patch]` Verification Gap: selectorless all-topics branch has no test — fixed: synthetic sibling binaries verify four-topic fan-out, failure aggregation and selectorless `-o` rejection.
  - `[medium]` `[patch]` Intent Alignment: traceability/selector verification is prose plus aggregate count/spot checks only — fixed: exact per-topic selector rosters (20/12/21/30) are asserted; timing/full-gate evidence remains documented and orchestration-owned per the persistent build-auto rule.
  - `[low]` `[reject]` Intent Alignment: all GUI suites serialize on `desktop-display` so independent GUI topics do not run concurrently — carried: prior pass rejected (verdict low, route reject); GUI topics are conservatively display/clock-competing and the 16 lock-free Qt-free suites demonstrate parallel execution with identical outcomes; not worth risk of timing flake.
  - `[false]` `[reject]` Intent Alignment: retired `geometryDerivation`/`resolutionCadenceGeometry` lack same-production-fault proof — refuted: baseline bodies call only the test-local `simulationGeometry` oracle (`space-view-test.cpp:66-102, 1239-1432`), never production code; the intent explicitly permits retiring pure rule/oracle self-checks with passing Qt-free replacements, and the production fault proof is recorded against `geometry-test` and `geometryDesktopHelperForwardsCore`; no production coverage is lost.
  - `[low]` `[patch]` Intent Alignment: config lookup, probe and direct focused topic invocation are not exercised by the dispatcher compatibility test — fixed: focused DPR run now includes `startupBesideExecutableConfig` and `startupDecoderProbeWiring`, asserts their PASS lines, and checks a direct focused `gui-popup-test` run.
  - `[low]` `[reject]` Intent Alignment: non-GUI lock assertion could block a future unrelated locked suite — rejected: the current roster has only the 16 intentionally lock-free Qt-free suites and the assertion enforces REQ-06; no current bad outcome exists and a future legitimately locked suite can update this explicit roster check.

## Design Notes

- Keep tests under `src/gui/` so `QFINDTESTDATA("../config.toml")` and `QCoreApplication::applicationDirPath()` probe paths and existing include roots remain valid; `space-view-test` becomes a small dispatcher so existing `./build/space-view/space-view-test <function> -platform offscreen` commands remain compatible.
- Shared test support goes in a header included by each topic TU (anonymous namespace gives per-TU internal linkage; no test bodies). Internal Interaction headers are allowed only in `gui-input-test.cpp` for `cameraEngineParity`.
- Topic binaries: `gui-rendering-test`, `gui-input-test`, `gui-popup-test`, `gui-run-lifecycle-test`. Dispatcher lists functions by querying sibling topic binaries with `-functions` (offscreen env for query) and groups args; CTest registers each topic directly.
- Resource locks: all desktop topic cases share `desktop-display` (UI/QPA), run-lifecycle adds `clock`; Qt-free suites stay lock-free for parallel execution. No shared writable fixture exists in the suite.

## Verification

**Commands:**
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: all targets build, including 4 topic executables, dispatcher, probe, Qt-free tests.
- `ctest --test-dir build/space-view -N` -- expected: 25 registrations: 8 GUI topic cases (4 topics x DPR1/DPR2) + 1 dispatcher compatibility case + 16 Qt-free suites, probe targets present.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: 16/16 Qt-free pass.
- `QT_QPA_PLATFORM=offscreen ./build/space-view/space-view-test -functions` and focused `space-view-test geometryDesktopHelperForwardsCore cameraEngineParity sourcePopup sessionDriverLifecycleTest -platform offscreen` -- expected: selector compatibility, one case per topic runs; focus selectors pass at DPR1 and `QT_SCALE_FACTOR=2`.
- `QT_QPA_PLATFORM=offscreen ./build/space-view/gui-{rendering,input,popup,run-lifecycle}-test -functions` + one focused case per topic binary -- expected: independent suites/selectors.
- `python3 tests/architecture/test_guards.py --root .` and `tests/architecture/run-local-verification.sh <scope>` -- expected: guards pass, scope clean.
- `git diff --exit-code 8958e6e -- src/config.toml` -- expected: clean.
- Full serial `ctest --test-dir build/space-view --output-on-failure` and parallel isolated comparison -- orchestration-owned verify (dev session does not run full desktop suite).

**Manual checks:**
- Inspect each topic source/CMake/CTest roster, traceability table, PROPOSALS entries, and resource-lock assignment; confirm no `#include` of test bodies or aggregate QTEST_MAIN.
- Fault-injection in isolated checkout: inject zero-radius frame-60 shell / parser/timer fault, compare original vs replacement failures, restore and rerun green.

## Auto Run Result

- Status: built
- Summary: Split the 10,878-line desktop Qt monolith into four separately compiled topic executables (`gui-rendering-test`, `gui-input-test`, `gui-popup-test`, `gui-run-lifecycle-test`) with shared test-only `gui-test-support.h`, a thin `space-view-test` dispatcher preserving focused selectors, 9 GUI CTest registrations (both DPRs for topics + dispatcher compat) with shared-resource locks, retirement of 7 proven pure/oracle duplicates, full S0-to-successor traceability, architecture/doc updates and proposals. The follow-up thorough review pass closed dispatcher option parsing, exhaustive per-topic selector-roster checks, selectorless/child-failure/DPR-environment/filtering compatibility coverage, metadata/guard fidelity and the canonical desktop roster documentation.
- Files changed: `src/gui/CMakeLists.txt`, deleted `src/gui/space-view-test.cpp`, new `src/gui/gui-test-support.h`, `src/gui/gui-rendering-test.cpp`, `src/gui/gui-input-test.cpp`, `src/gui/gui-popup-test.cpp`, `src/gui/gui-run-lifecycle-test.cpp`, `src/gui/space-view-test-dispatch.cpp`, `src/gui/dispatcher-compat-test.sh`; updated `tests/architecture/{allowlist.json,inventory.md,isolation-matrix.json,test_guards.py}`, new `tests/architecture/scopes/4-1-optimize-cross-module-test-coverage-and-execution.json`; updated `tests/gui/TESTING.md` and `PROPOSALS.md`; parent-owned story result/plan.
- Review findings breakdown: First pass 0 high, 11 medium, 11 low, 1 false (22 patched findings, 1 low rejected, 1 false rejected). Follow-up pass 20 findings — high 0, medium 9, low 10, false 1, maybe-false 0: 16 patched, 4 rejected (1 low carried from prior pass, 1 false, 2 low rejected); 0 deferred. Follow-up review recommendation: false — this follow-up pass patched no high findings, so the work has converged. See `## Review Triage Log` for every row.
- Verification performed: Follow-up changes rebuilt with `./src/compile.sh && cmake --build build/space-view --parallel 3` (pass, all targets); `ctest --test-dir build/space-view -N` -> 25 registrations; `ctest --test-dir build/space-view -R '^space-view-dispatcher$' --output-on-failure` -> 1/1 pass (5.09 s) covering exact per-topic rosters, focused filtering/config/probe routing, direct topic focus, selectorless fan-out/failure aggregation/`-o` rejection via synthetic children, child fail/crash exit propagation, option forwarding, DPR2 child env, exact registration/command/working-dir/DPR/clock metadata; `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -> 16/16 pass (66.48 s; architecture guards 61.64 s); `tests/architecture/run-local-verification.sh tests/architecture/scopes/4-1-optimize-cross-module-test-coverage-and-execution.json` -> guards OK, 132/132 fixtures, scope OK; `space-view-test -functions` -> 83 selectors; focused multi-topic command -> exit 0, 14 PASS lines; unknown selector -> exit 2; `git diff --exit-code 8958e6e -- src/config.toml` -> clean. Earlier pass evidence remains recorded above (Qt-free serial/-j4, focused topic runs, fault injections). Full desktop suite (`ctest --test-dir build/space-view --output-on-failure`) and final joint/native proof are orchestration-owned per the persistent build-auto rule and were not run by this dev session.
- Residual risks: full desktop 25-case serial wall time and parallel GUI comparison are not measured by the dev session (orchestrator verify owns the single full desktop gate); native human observations remain waived/unverified per recorded owner waiver; fault-injection proof for `geometryDerivation`/`resolutionCadenceGeometry` showed those pre-split selectors exercised only the test-local oracle, so production coverage replacement is `geometry-test`/`geometryDesktopHelperForwardsCore`.

## Post-merge proposal carry-over (2026-12-31)

`PROPOSALS.md` was retired on `main` at `2215a37`; root-doc proposals are recorded in the story result for `main` adjudication. The four pending 4.1 proposals from `PROPOSALS.md` (feature branch commit `9d49c2f`) are carried here unchanged:

- **AGENTS.md** — In `## Where things live` / `## Running and verifying`, replace the single desktop Qt executable wording with the split roster: four separately compiled QTest executables `gui-rendering-test`, `gui-input-test`, `gui-popup-test` and `gui-run-lifecycle-test` built from `src/gui/gui-{rendering,input,popup,run-lifecycle}-test.cpp` plus shared test-only `src/gui/gui-test-support.h`; the `space-view-test` target is a thin selector dispatcher that preserves `./build/space-view/space-view-test <function> -platform offscreen`, `-functions`, `QT_SCALE_FACTOR=2` and config/probe behavior; CTest registers `space-view-{rendering,input,popup,run-lifecycle}{,-dpr2}` (8 topic cases) plus `space-view-dispatcher` (1 dispatcher compatibility case) with `desktop-display` locks and an added `clock` lock on run-lifecycle only, so the full desktop suite has 25 registrations (8 topic + 1 dispatcher + 16 Qt-free) instead of 18, and `ctest --test-dir build/space-view -R '^chaos-'` remains 16/16. Evidence: story plan 4.1; focused DPR1/DPR2 selector, topic `-functions` and selector-preservation checks; `tests/gui/TESTING.md`. Do not state a new full-suite runtime until the orchestrator verify measures it.
- **TESTING.md** — Update the desktop GUI roster and commands in `## Build options`, `## Suites and commands`, `## Test file layout`, `## Ownership and hotspot map` and `## Conventions`: replace `space-view-test` as the registered desktop QTest executable (`space-view`/`space-view-dpr2`) with four topic executables and eight topic CTest cases `space-view-{rendering,input,popup,run-lifecycle}{,-dpr2}` at both DPRs plus `space-view-dispatcher`; all nine GUI cases lock `desktop-display` and only run-lifecycle adds `clock`; retain `space-view-test` only as the compatibility dispatcher over `gui-{rendering,input,popup,run-lifecycle}-test`; document shared test-only `src/gui/gui-test-support.h` (anonymous-namespace helpers, no test bodies, no internal Interaction headers), `src/gui/gui-rendering-test.cpp`, `src/gui/gui-input-test.cpp` (only internal camera/input include and `cameraEngineParity`), `src/gui/gui-popup-test.cpp`, `src/gui/gui-run-lifecycle-test.cpp`, `src/gui/space-view-test-dispatch.cpp` and `src/gui/dispatcher-compat-test.sh`; update the GUI guide file list and ownership row from `src/gui/space-view-test.cpp` to the four topic sources; record the seven retired duplicate selectors (`geometryDerivation`, `resolutionCadenceGeometry`, `frameDeadlines`, `configuration`, `previewConfiguration`, `startupResolutionAndAlternatingConfiguration`, `complementaryDisplayImpulseRendering`) with their passing Qt-free/retained replacements (`geometry-test`, `schedule-test` plus retained real-timer checks, `startup-test`, `roles-test`, `geometryDesktopHelperForwardsCore`, `phaseImpulseRenderingAndOmission`); keep the 16 Qt-free registrations once per configuration and the full desktop suite (now 25 registrations: 8 topic + 1 dispatcher + 16 Qt-free) orchestrator-owned on the final state. Evidence: story 4.1 plan; `src/gui/CMakeLists.txt`; `tests/architecture/isolation-matrix.json` GUI row; `tests/gui/TESTING.md`.
- **tests/simulation/TESTING.md** — Stale line 93: `Retained Qt legacy adapter/render checks (geometryDesktopHelperForwardsCore, roleAdapterColorMapping, startupDecoderLegacyParity, startupDecoderProbeWiring) stay in src/gui/space-view-test.cpp under the GUI guide.` Update to: `Retained Qt legacy adapter/render checks geometryDesktopHelperForwardsCore and roleAdapterColorMapping live in src/gui/gui-rendering-test.cpp (gui-rendering-test); startupDecoderLegacyParity and startupDecoderProbeWiring live in src/gui/gui-run-lifecycle-test.cpp (gui-run-lifecycle-test), under the GUI guide; src/gui/space-view-test.cpp is retired and space-view-test is only the compatibility dispatcher.` Evidence: story 4.1 split; `tests/gui/TESTING.md`.
- **tests/interaction/TESTING.md** — Stale Qt-residual references: line 51 `space-view-test` popup checks -> `gui-popup-test` and `gui-run-lifecycle-test` topic checks (with `space-view-test` only as compatibility dispatcher); line 59 `Real timer deadlines and delayed rendering remain in space-view-test (frameDeadlines, delayedRendering, timing-mode checks)` -> `Pure schedule deadlines are owned by schedule-test (chaos-simulation-schedule); retained real timer deadlines and delayed rendering remain in gui-run-lifecycle-test (delayedRendering, timing-mode checks), with frameDeadlines retired`; lines 61-64 `space-view-test` -> split topic executables (`gui-run-lifecycle-test` for timers/lifecycle/startup, `gui-input-test` for live gestures and `cameraEngineParity`, `gui-popup-test` for popups, dispatcher only for selector compatibility); line 71 `space-view-test` -> the split desktop topic suites under the GUI guide. Evidence: story 4.1 split and retired-selector replacements; `tests/gui/TESTING.md`.
