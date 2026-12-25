---
title: 'Compose colors with impulse counts, resolution cadence and config'
type: feature
ticket: '4'
created: '2026-12-25'
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
status: done
baseline_revision: '1428db73cc365eac0b136beeccaf250523fea2d0'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
warnings: []
deferred: []
---

<intent-contract>

## Intent

**Traces:** REQ-30, REQ-32, REQ-33, REQ-34, REQ-37.

**Problem:** Colors, complementary rendering, resolution cadence and alternating/config settings exist from tickets 5.1–5.3, but composition lacks direct coverage: resolution changes preserving phase/time/boundaries/colors, held endpoint counts/colors at N = 1/2/5/10, and config independence with no color key.

**Approach:** Keep existing `impulseRendering` and `SpaceView` state; add composition tests at the public app seam and geometry/rule seam for N = 1/2/5/10, all alternating/complementary combinations, resolution changes in every run state, and config independence. Change production code only if a test exposes a real mismatch.

## Boundaries & Constraints

**Always:** `INV-1`–`INV-5` remain binding. Colors are presentation-only: resolution changes preserve run phase, simulation time, alternating emission phase, integer impulse boundaries, chosen/paired colors, shared-boundary roles and jelenpont current-phase color. Rendered spheres follow the starting-impulse rule; held counts are `10N` chosen (alternating disabled), `10N` = `5N` chosen + `5N` paired complementary with shared boundaries once (both enabled), or `5(N+1)` visible-impulse chosen (15/30/55 at N = 2/5/10, 10 at N = 1; complementary display disabled). No `src/config.toml` color key; every existing key validates independently.

**Never:** Add a color config key or persistence; add a viewer-facing resolution popup or alternating/complementary-display control (epic-resolution-increase and epic-alternating-existence own those); change CAP-9 cadence/geometry, CAP-8 schedule/routing, palette values, shell appearance, popup behavior or click targets; weaken existing tests.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-30 | Rendered-set rule at current N | N = 1/2/5/10, display on/off | Correct category color per sphere; shared boundaries once by starting-impulse rule; omitted interiors stay omitted | — |
| REQ-32 | Resolution-independent colors | Same pair/phase across N changes | Chosen/paired colors, phase color and boundary roles unchanged | — |
| REQ-33 | Resolution change recolor | Change N in stopped/running/paused/held | Rendered set colored at new N; frame/phase/boundaries/colors unchanged; no emission while held | — |
| REQ-34 | Config independence | Shipped config; unrelated keys incl. color-like key | No color key; colors independent of every reader/key; fallbacks independent | Invalid keys affect only own reader |
| REQ-37 | Held counts/colors | Held `t = 10`, N = 1/2/5/10, mode combos | `10N` chosen; `10N` = `5N` + `5N` by starting-impulse rule; `5(N+1)` chosen | — |

</intent-contract>

## Code Map

- `src/emission.h`, `src/emission.cpp` — `simulationGeometry(frame, av, resolution)` yields `10N` positive-radius spheres at `t = 10`; `impulseRendering(wave, alternating, chosenIndex, complementaryDisplayEnabled)` is the single routing/color rule (`impulse = wave.emission / level`; shared boundary `wave.emission % level == 0`). `readResolution`, `readAlternatingSettings`, `readComplementaryDisplay`, `readFrameHandling`, `readPreviewCount` parse keys independently; no color reader.
- `src/space-view.h`, `src/space-view.cpp` — `SpaceView::setResolution` accepts 1/2/5/10 and updates render state; `setChosenColorIndex`, `chosenColor`, `complementaryColor`, `jelenpontColor` (frame parity), `setAlternatingEnabled`, `setComplementaryDisplayEnabled`, `paintEvent` consume `impulseRendering`. Preview circles are resolution-independent. Do not change popup/click behavior.
- `src/colors.h`, `src/colors.cpp` — fixed palette pair accessors; no change expected.
- `src/config.toml` — only `frame_handling`, `preview_count`, `resolution`, alternating keys and `complementary_display`; no color key.
- `src/space-view-test.cpp` — existing suite/helpers (`projectLogical`, `colorAtLogical`, `colorDistance`, `compositeOver`, `strongestPixelNear`, `colorSwatch`) and tests (`resolutionCadenceGeometry`, `jelenpontPhaseColorAndBoundary`, `complementaryDisplayImpulseRendering`, `complementaryDisplaySurfaceParity`, `startupResolutionAndAlternatingConfiguration`, `immediateRecolorAcrossStates`) cover parts; add focused composition tests without duplicating them. Read shipped `src/config.toml` via source-relative path (e.g. `QFINDTESTDATA`).

## Tasks & Acceptance

**Execution:**
- [x] `src/space-view-test.cpp` — add held-endpoint composition test at N = 1/2/5/10 for alternating disabled, both enabled, and display disabled: exact counts (`10N`, `5N + 5N`, `5(N+1)` = 15/30/55/10), per-sphere categories and shared-boundary precedence, plus representative public-surface pixels — proves REQ-30, REQ-37.
- [x] `src/space-view-test.cpp` — add resolution-change color test across N = 1/2/5/10 in stopped/running/paused/held (incl. `t = 10`): verify immediate recomputed colors, unchanged pair/phase color/frame/time/phase/emission phase/integer boundaries, no held emission — proves REQ-32, REQ-33.
- [x] `src/space-view-test.cpp` — add config-independence test reading shipped `src/config.toml` (no color key; exact key set) and unrelated valid/invalid keys plus a color-like key; verify session color/phase roles unaffected and fresh-view Turquoise/Coral defaults — proves REQ-34.
- [x] `src/space-view.cpp`, `src/emission.cpp` — inspect only; minimal fix only if a test exposes a real mismatch — preserves existing contracts.

**Acceptance Criteria:**
- REQ-30: WHEN impulse spheres render at the current resolution level, the simulation shall color exactly the rendered set: visible spheres in the chosen color, complementary interiors in the paired complementary color, and each shared boundary once in the starting-impulse color with complementary display enabled or in the chosen color as an adjacent visible boundary with it disabled.
- REQ-32: The simulation shall keep the chosen color, paired complementary color, jelenpont current-phase color and shared-boundary category roles independent of resolution level and unchanged across resolution changes.
- REQ-33: WHEN the global resolution level changes, the simulation shall immediately color the recomputed routing-eligible rendered impulse sphere set at the new level without changing run phase, simulation time, alternating emission phase, integer impulse boundaries, or the chosen and paired colors, including while held at `t = 10` without new emission.
- REQ-34: The simulation shall keep colors independent of `src/config.toml`, adding no color configuration key and depending on none of `frame_handling`, `preview_count`, resolution, alternating-existence enabled setting, phase duration settings, or complementary-display settings.
- REQ-37: WHILE held at the `t = 10` endpoint, the simulation shall render and color all `10N` positive-radius spheres in the chosen color when alternating existence is disabled, all `10N` as `5N` visible-category chosen and `5N` complementary-category paired complementary with each shared boundary once by starting-impulse color when alternating existence and complementary display are enabled, or the `5(N+1)` positive-radius spheres of the five visible impulses in the chosen color (15 at N = 2, 30 at N = 5, 55 at N = 10, 10 at baseline N = 1) when alternating existence is enabled and complementary display is disabled.

## Implementation Notes

- Implemented on full route by a fresh subagent; diff reviewed and verification rerun by the orchestrator. Only `src/space-view-test.cpp` changed (+548 lines); production code (`src/emission.*`, `src/space-view.*`, `src/colors.*`, `src/config.toml`) needed no behavior change because existing `impulseRendering` and session state already satisfy the composition rules.
- Added `shellColorMatches` helper and `configIndependenceForColors`, `heldEndpointColorComposition`, `resolutionChangeColorComposition` tests covering the full matrix: shipped config exact key set with no color key, independent readers with color-like/unrelated valid and invalid keys, held counts/colors at N = 1/2/5/10 across mode combinations, and resolution changes across stopped/running/paused/held preserving phase/time/boundaries/colors with no emission while held.
- Verification: `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, the three new tests at DPR 1 and DPR 2 (both 5/5 passed), and `ctest --test-dir build/space-view --output-on-failure` (2/2 suites passed: 86.55 s and 94.97 s).
- Review patch added read-only `SpaceView::phase()` in `src/space-view.h` and phase assertions before and after each resolution change in `resolutionChangeColorComposition`; files changed are now `src/space-view.h` (+1 line) and `src/space-view-test.cpp` (+551 lines). Re-verification passed: three new tests 5/5 at DPR 1 and DPR 2, full ctest 2/2 (86.58 s, 95.88 s).

## Plan Change Log

## Review Triage Log

### 2026-12-25 — Review pass
- verdicts: 1 findings — high 0, medium 0, low 1, false 0, maybe-false 0
- findings:
  - `[low]` `[patch]` `resolutionChangeColorComposition` did not prove resolution changes leave the run phase unchanged because `SpaceView::phase_` was private and the test only observed frame/colors/preview — added read-only `SpaceView::phase()` getter in `src/space-view.h` and asserted `view.phase() == state.phase` before and after each resolution change in `src/space-view-test.cpp`; re-verified build, the three new tests at DPR 1 and DPR 2, and full ctest.

## Design Notes

- Keep `impulseRendering` as the single routing/color rule; compose tests over `simulationGeometry(frame, av, N)` at N = 1/2/5/10 instead of reimplementing per-N rules. Reuse `jelenpontColor()` for phase color and frame-based integer boundary checks.
- For app-seam pixels, compare against freshly configured `SpaceView` reference renders and sample unambiguous projected sphere edges (as in `complementaryDisplaySurfaceParity`); exact per-sphere counts/categories belong on the shared rule, with representative rendered-surface checks proving the renderer consumes it.
- Config independence is structural: test the shipped file and all readers with unrelated valid/invalid keys (including a color-like key), verify session color/phase roles are unaffected while a fresh view resets to Turquoise/Coral.

## Verification

**Commands:**
- `./src/compile.sh` — expected: configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: app and tests build cleanly.
- `./build/space-view/space-view-test <new-test-functions> -platform offscreen` — expected: new tests pass; prefix `QT_SCALE_FACTOR=2` for DPR 2.
- `ctest --test-dir build/space-view --output-on-failure` — expected: default and DPR 2 offscreen suites both pass.

## Auto Run Result

Status: built

### Summary
Implemented ticket 5.4 coverage for color composition with impulse counts, resolution cadence and config: held `t = 10` rendered counts/colors at N = 1/2/5/10 across all alternating/complementary-display combinations, immediate recoloring on resolution changes with preserved phase/time/boundaries/colors (including held without new emission), and shipped-config independence with no color key. Added a read-only `SpaceView::phase()` getter to observe run phase in the resolution-change test.

### Files Changed
- `src/space-view-test.cpp` — added `shellColorMatches`, `configIndependenceForColors`, `heldEndpointColorComposition`, and `resolutionChangeColorComposition`.
- `src/space-view.h` — added read-only `RunPhase phase() const` getter.

### Review Findings Breakdown
- Patches applied: 1 (low 1).
- Deferred: 0.
- Rejected: 0.
- Follow-up review recommendation: false — the single patched finding was low severity and re-verified.

### Verification Performed
- `./src/compile.sh` — passed.
- `cmake --build build/space-view --parallel 3` — passed.
- `./build/space-view/space-view-test configIndependenceForColors heldEndpointColorComposition resolutionChangeColorComposition -platform offscreen` — passed 5/5.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test configIndependenceForColors heldEndpointColorComposition resolutionChangeColorComposition -platform offscreen` — passed 5/5.
- `ctest --test-dir build/space-view --output-on-failure` — passed 2/2 (default 86.58 s, DPR 2 95.88 s).

### Residual Risks
- None identified beyond the plan's medium risk. Repository changes remain uncommitted for user review per `AGENTS.md`.
