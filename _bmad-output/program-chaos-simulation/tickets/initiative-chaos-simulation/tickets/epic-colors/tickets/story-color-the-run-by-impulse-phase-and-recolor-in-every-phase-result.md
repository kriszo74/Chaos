---
title: 'Color the run by impulse phase and recolor in every phase'
type: feature
ticket: '2'
created: '2026-12-25'
status: done
baseline_revision: 'c9487a147e6c7b1fd474d88675a4c1871f68dfa6'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
warnings: [oversized]
deferred: []
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-10, REQ-11, REQ-13, REQ-15, REQ-22, REQ-23, REQ-24, REQ-25, REQ-28, REQ-29, REQ-36; INV-1, INV-2, INV-3, INV-4, INV-5.

**Problem:** The chosen palette color is currently applied identically to the jelenpont and every shell regardless of emission-impulse phase, and the engine still emits only one shell per simulation time unit with no alternating phase or resolution cadence to color.

**Approach:** Add resolution-level geometry (N emissions per unit, N+1 spheres per thickness-1 impulse at `a + j/N`) and startup parsing for resolution and fixed 1/1 alternating-existence settings; derive the current impulse phase from simulation time, color the jelenpont chosen during visible impulses/alternating-disabled and paired complementary during complementary impulses when alternating is enabled, and render the complementary-display-disabled subset (all N+1 spheres of visible impulses in chosen color, complementary interiors omitted, shared boundaries chosen). Palette selection recolors immediately in every state without changing simulation state or preview visibility.

## Boundaries & Constraints

**Always:** `INV-1`–`INV-5` remain binding: orthographic shadowless view, moving first point, distance-as-delay, fixed held `t = 10` endpoint, viewer camera/zoom control. Color selection changes no simulation time, resolution, run phase, alternating phase, impulse boundaries, AV, positions, centers, radii, camera, zoom or preview visibility. Jelenpont stays the solid 6-physical-pixel sphere, visible and clickable in every phase. Shells stay thin 20%-opaque translucent lit surfaces; background, fixed light and chrome stay unchanged; colors stay session-only.

**Never:** Do not implement complementary-display-enabled rendering or its config key (ticket 5.3), the right-click resolution popup/selection or resolution-change interaction tests (ticket 5.4 / resolution epic), custom colors or palette editing, color persistence or a color config key, phase labels/badges/animations, or changes to popup layout, preview geometry/visibility, lighting model, shell opacity or background.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-10, REQ-28 | Phase color | Alternating enabled; run/step across integer boundary; also alternating disabled | Jelenpont = chosen on even impulse `floor(t)` (start boundary belongs to impulse starting there), paired complement on odd impulse only when alternating enabled; crisp switch, always visible. | Alternating disabled always chosen. |
| REQ-11, REQ-16 | Visible shells | Alternating enabled, complementary display disabled, N = 1/2/5/10 | All `N+1` spheres of each visible impulse render chosen; shared boundaries at complement edges render chosen as visible-impulse boundaries; gaps only at complementary interiors. | — |
| REQ-13 | No complementary color | Alternating enabled, complementary display disabled, complementary phase/interior | No complementary interior sphere and no paired-color boundary renders; jelenpont still paired complement in complementary phase. | — |
| REQ-15 | Jelenpont clickable | Complementary phase, complementary display disabled | Solid 6 px jelenpont remains visible, hit-tested and opens/keeps popup. | — |
| REQ-22, REQ-23 | Immediate recolor | Palette swatch selected stopped/running/paused/held | Jelenpont phase color, rendered shells and preview recolored immediately; frame/time/resolution/phase/AV/geometry/camera/zoom/preview visibility unchanged. | Already-selected color is a no-op. |
| REQ-24, REQ-25 | All-phase selection | Select color at stopped `t=0`, running, paused, held `t=10` | All phases apply new pair according to frozen/current phase; preview remains hidden while running/paused/held and visible only stopped `t=0`. | — |
| REQ-29, REQ-36 | Resolution cadence & disabled alternation | N = 2,5,10 and baseline fallback 1; alternating disabled | Geometry `N+1` spheres at `a+j/N`; all `10N` positive-radius spheres at `t=10` (shared boundaries once) render chosen when alternating disabled. | Missing/invalid config falls back independent per key (resolution→1, alternating disabled). |

</intent-contract>

## Code Map

- `src/emission.h`, `src/emission.cpp` — `simulationGeometry(frame, av)` currently emits integer-time shells only; add a resolution parameter (default 1 preserves existing callers) emitting `k/N` spheres with `WaveGeometry` carrying emission index/resolution/emission time; add `readResolution(path)` (offered 2/5/10, missing/invalid baseline 1) and `readAlternatingSettings(path)` (enabled only if valid true and both durations exactly 1; missing/invalid disables). Reuse existing independent line-parser pattern.
- `src/space-view.h`, `src/space-view.cpp` — add session resolution/alternating setters+getters (defaults baseline 1/false so direct constructors in existing tests stay baseline), `jelenpontColor()` from bounded frame time `floor(t)` parity, phase-based shell filter/color for rendering, and pass resolution to all geometry calls in `frame()`, `paintEvent()`; include shell color in shading cache key and use jelenpont phase color for point radial gradient. Keep `setChosenColorIndex` state-free and popup behavior/preview visibility intact.
- `src/main.cpp` — load resolution and alternating settings at startup via the new readers and apply they to `SpaceView` before showing; keep session probe output/behavior compatible.
- `src/config.toml` — ship `resolution = 2`, `alternating_existence = true`, `visible_phase_duration = 1`, `imperceptible_phase_duration = 1`; no color key and no complementary-display key (ticket 5.3).
- `src/space-view-test.cpp` — add coverage for geometry at N = 1/2/5/10 (`5(N+1)` vs `10N` counts, shared boundaries, held endpoint), config validation/fallbacks, jelenpont phase colors and boundary switch, rendered phase subset/colors and absent complementary-color boundaries, immediate recolor with unchanged state across stopped/running/paused/held, jelenpont hit target in complementary phase, and preview visibility unchanged; keep existing baseline tests green.

## Tasks & Acceptance

**Execution:**
- [x] `src/emission.h`, `src/emission.cpp` — extend geometry to resolution N with shared-boundary emission times `k/N`, add resolution/alternating startup parsers with independent fallbacks — provide pure cadence/phase inputs without changing baseline `N=1` behavior.
- [x] `src/space-view.h`, `src/space-view.cpp` — own session resolution/alternating settings, derive current phase color, filter/color rendered shells and jelenpont by phase/category, cache shading by color, wire geometry resolution — deliver visible phase behavior and immediate recoloring while preserving state.
- [x] `src/main.cpp`, `src/config.toml` — load and ship resolution/alternating startup defaults — make the shipped app start at N = 2 with alternating enabled.
- [x] `src/space-view-test.cpp` — add regression tests for the matrix rows and resolution/phase edge cases; update existing expectations only where behavior intentionally changes — prove requirements at the rendered surface.

**Acceptance Criteria:**
- REQ-10: The simulation displays the jelenpont in the chosen color during visible impulses or when alternating existence is disabled, and in the paired complementary color during complementary impulses when alternating existence is enabled.
- REQ-11: While alternating existence is enabled and complementary display is disabled, all N+1 spheres of each visible impulse render in the chosen color at the current resolution level.
- REQ-13: While alternating existence is enabled and complementary display is disabled, no complementary impulse interior sphere and no shared boundary sphere renders in the paired complementary color.
- REQ-15: The jelenpont remains visible and clickable in every impulse phase, including complementary phases with complementary display disabled.
- REQ-22: Selecting a palette color immediately applies the chosen and paired complementary colors to the jelenpont, every rendered impulse sphere by category/boundary rule, and visible preview circles.
- REQ-23: A palette selection leaves simulation time, resolution level, run phase, alternating emission phase, impulse boundaries, AV, positions, centers, radii, camera and zoom unchanged.
- REQ-24: Color selections apply at stopped `t = 0`, running, paused, and held at the `t = 10` endpoint.
- REQ-25: Color selections never make preview circles visible while running, paused, or held at the `t = 10` endpoint.
- REQ-28: When an alternating impulse boundary starts a new emission phase, the jelenpont updates to the color of the impulse starting at that boundary without altering schedule, boundaries, geometry, cadence or pairing.
- REQ-29: The phase-linked jelenpont and impulse-sphere colors apply to every emitted sphere at the resolution cadence (offered N = 2/5/10, shipped default 2, baseline 1 fallback, `N+1` spheres at `a + j/N`) without changing cadence or representation.
- REQ-36: While alternating existence is disabled, every emitted positive-radius sphere (all `10N` at the held `t = 10` endpoint) renders in the chosen color.

## Implementation Notes

- Implemented on full route by a fresh subagent; diff reviewed and verification rerun by the orchestrator. Files: `src/emission.h`, `src/emission.cpp`, `src/space-view.h`, `src/space-view.cpp`, `src/main.cpp`, `src/config.toml`, `src/space-view-test.cpp`.
- `simulationGeometry(frame, av, resolution)` defaults to resolution 1 preserving baseline callers; for resolution N it emits positive-radius spheres at `k/N` with `WaveGeometry` emission index, resolution and emission time. `readResolution` accepts only 2/5/10 with baseline 1 fallback; `readAlternatingSettings` enables only when `alternating_existence = true` and both phase durations are exactly 1, each independently validated.
- Shared `impulseRendering(wave, alternatingEnabled, chosenColorIndex)` owns the renderer routing/color rule: with alternating enabled and complementary display disabled, visible impulses render all N+1 spheres and shared boundaries render chosen, while complementary interiors omit. `SpaceView::paintEvent` and tests both consume it.
- `SpaceView::jelenpontColor()` uses clamped `floor(t)` parity (even visible/chosen, odd complementary/paired when alternating enabled; chosen always when disabled), updated at integer boundaries with crisp phase switch. Shading cache keys light and color; point gradient uses phase color; existing popup/preview behavior unchanged.
- Matrix audit: `resolutionCadenceGeometry` covers REQ-11/13/29/36 geometry and rendered-set/counts via shared helper; `startupResolutionAndAlternatingConfiguration` covers independent config/fallbacks; `jelenpontPhaseColorAndBoundary` covers REQ-10/15/28 boundary switches and clickability; `phaseImpulseRenderingAndOmission` covers rendered pixels and omitted complementary interiors; `immediateRecolorAcrossStates` covers REQ-22/23/24/25 across stopped/running/paused/held with unchanged state and preview/recolor shells. All listed tests ran in both CTest suites.
- Verification: `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, and `ctest --test-dir build/space-view --output-on-failure` all passed at default and DPR 2 (2/2 tests).

## Plan Change Log

## Review Triage Log

### 2026-12-25 — Review pass
- verdicts: 2 findings — high 0, medium 2, low 0, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` `phaseImpulseRenderingAndOmission` and `resolutionCadenceGeometry` did not verify exact rendered shell counts `5(N+1)` vs `10N` at the held endpoint (or `10N` when alternating disabled), so over/under-filtering could pass — fixed by adding shared `impulseRendering` routing/color helper used by renderer and tests and exact rendered-set/count assertions at N = 1/2/5/10; rerun both CTest suites passed.
  - `[medium]` `[patch]` `immediateRecolorAcrossStates` grabbed popup-visible images, sampled only the jelenpont, and used a weak held channel check so shell recoloring/unmodified rendered set was unproven — fixed by popup-free scene/reference comparisons and rendered shell pixel sampling with rendered-set/count preservation across stopped/running/paused/held; rerun both CTest suites passed.

### 2026-12-25 — Review pass (follow-up)
- verdicts: 0 findings — high 0, medium 0, low 0, false 0, maybe-false 0
- findings: none

## Design Notes

- Keep `SimulationGeometry`/`WaveGeometry` backward-compatible: for N = 1 existing fields remain integer emission times matching all prior tests; for N > 1 `emission` is the emission index `k`, `resolution = N`, and emission time is `k/N` (exact integer parity test `k/N` for impulse boundary/phase).
- Current impulse at displayed time `t = frame/60` (clamped [0, 10]) is `a = floor(t)`; even `a` = visible, odd `a` = complementary. Integer boundary belongs to impulse starting there, so frame 600 (`t=10`, `a=10`) is visible/chosen.
- With alternating enabled and complementary display disabled, a sphere `k` renders iff its impulse `floor(k/N)` is even, or `k % N == 0` shared boundary (rendered chosen as adjacent visible boundary). All rendered spheres use chosen color in this mode; complementary interiors are omitted. With alternating disabled every emitted sphere renders chosen.
- Do not duplicate palette/pair logic from `Colors`; phase color and category only select index 0 (chosen) or complementary index via `Colors::complementaryColor`.
- Preserve `SpaceView` default resolution 1 / alternating disabled so existing unit tests constructing views directly stay baseline; `main` applies shipped config values. New tests explicitly set resolution/alternating.

## Verification

**Commands:**
- `./src/compile.sh` — configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — app and test targets compile cleanly.
- `ctest --test-dir build/space-view --output-on-failure` — default and DPR 2 offscreen suites pass, including new phase/resolution/color tests.

## Auto Run Result

Status: built

Summary: Follow-up review pass on the implemented impulse-phase color and all-state recoloring change. The quick review lens inspected the complete diff since `baseline_revision` against the plan, context, and repository rules and found no unmet requirements, broken rules, or bugs.

Files changed:
- `src/emission.h`, `src/emission.cpp` — added resolution-parameterized geometry, impulse routing/color helper, and resolution/alternating config parsers.
- `src/space-view.h`, `src/space-view.cpp` — added session resolution/alternating state, phase-linked jelenpont color, impulse filtering/coloring, and color-aware shading cache.
- `src/main.cpp` — loads resolution and alternating settings from config at startup.
- `src/config.toml` — ships `resolution = 2` and fixed 1/1 alternating-existence defaults with no color key.
- `src/space-view-test.cpp` — added resolution cadence, startup config, phase color/boundary, rendered-set, and all-state recolor coverage.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-colors/tickets/story-color-the-run-by-impulse-phase-and-recolor-in-every-phase-result.md` — plan and review record.

Review findings breakdown: This follow-up pass reported 0 findings (high 0, medium 0, low 0, false 0, maybe-false 0); no patches applied, no items deferred, no rejected findings. The previous pass's two medium findings were patched and rerun as recorded in the Review Triage Log.

Follow-up review recommendation: false — follow-up pass with no patched high findings; work has converged.

Verification performed: Follow-up quick review by inspection only; no code changes this pass. No build or test commands were rerun for this review-only pass. The implementation pass recorded passing `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, and `ctest --test-dir build/space-view --output-on-failure` for the default and DPR 2 offscreen suites.

Residual risks: None identified by the review pass; repository working tree remains uncommitted per project policy (no git write operations performed).

