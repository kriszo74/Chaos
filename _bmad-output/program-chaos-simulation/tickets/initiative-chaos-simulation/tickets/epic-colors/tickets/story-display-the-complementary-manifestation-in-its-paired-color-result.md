---
title: 'Display the complementary manifestation in its paired color'
type: feature
ticket: '3'
created: '2026-12-25'
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
status: done
baseline_revision: 'db4aa90a790fb668c9564df324e985323548e601'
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

**Traces:** REQ-12, REQ-14, REQ-31, REQ-35.

**Problem:** With alternating existence enabled, complementary display is not implemented: no `complementary_display` config key exists and complementary impulse spheres are always omitted, so complementary waves never render in the paired complementary color beside visible waves.

**Approach:** Add the independent startup `complementary_display` setting (shipped default false) and, when alternating existence and complementary display are both enabled, render every visible and complementary impulse sphere at the current resolution level with each shared boundary sphere once in its starting-impulse category color; keep the existing visible-only subset and chosen shared-boundary color when complementary display is disabled, with identical shell geometry, opacity and diffuse lighting so color is the only distinction.

## Boundaries & Constraints

**Always:** `INV-1`–`INV-5` remain binding. Complementary impulse spheres keep the inherited thin, 20%-opaque translucent shell surface, centers, radii, expansion, N+1 geometry at current resolution and per-shell-center diffuse lighting, distinguished only by the paired complementary color. Shared integer impulse-boundary spheres render once in the category color of the impulse starting there when complementary display is enabled. Colors come only from the fixed palette pair; schedule, cadence, impulse boundaries, preview circles, background, fixed light and interface chrome stay unchanged.

**Never:** Add viewer-facing alternating/complementary-display controls, custom colors, color config keys or persistence, outline/pattern/glow/size/opacity/lighting distinctions, resolution-popup UI (ticket 5.4), or change config validation of any other key.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-12, REQ-14 | Complementary display enabled | Alternating enabled + complementary display enabled, N = 1/2/5/10, held `t = 10` | All `10N` positive-radius spheres render: `5N` visible-category chosen + `5N` complementary-category paired complementary, shared boundaries once. | — |
| REQ-35 | Shared boundary precedence | Boundary emission at integer `e = a` with both modes enabled | Shared boundary renders once in the color of impulse `[a, a+1]` starting there: even `a` chosen, odd `a` paired complementary; interiors use own impulse color. | — |
| REQ-31 | Appearance parity | Complementary spheres vs visible spheres, same state | Same centers, radii, expansion, 20%-opaque thin translucent shell and diffuse shading; only paired complementary color differs. | — |
| REQ-12, REQ-14 | Display disabled / alternating disabled | Alternating enabled + complementary display disabled; or alternating disabled with display on | Disabled display: `5(N+1)` visible spheres chosen, complementary interiors omitted, shared boundaries chosen. Alternating disabled: all `10N` chosen, no complementary category. | — |
| REQ-14 | Config validation | `complementary_display` true/false, missing, invalid, duplicate, or other invalid keys | Valid `true` enables only with alternating enabled; else false. Missing/invalid/duplicate falls back false independently of other keys; shipped value false. | Invalid value only disables complementary display. |
| REQ-12, REQ-35 | Immediate recolor | Palette selection while complementary display enabled, any run state | Visible spheres recolor chosen, complementary spheres paired complementary, shared boundaries by starting impulse; rendered membership and state unchanged. | — |

</intent-contract>

## Code Map

- `src/config.toml` — add shipped `complementary_display = false` with comment beside the alternating keys.
- `src/emission.h`, `src/emission.cpp` — `readComplementaryDisplay(path)` independent line parser: key `complementary_display` (plain/quoted), accepted only exact `true`, missing/invalid/duplicate/missing-file => false. `impulseRendering(wave, alternatingEnabled, chosenColorIndex, complementaryDisplayEnabled)` gains the flag: when both flags are true render every wave and color by impulse `wave.emission / level` parity (even chosen, odd paired complementary; integer boundary belongs to starting impulse); otherwise preserve current visible-subset/chosen behavior. Also `readAlternatingSettings` must keep ignoring `complementary_display`.
- `src/space-view.h`, `src/space-view.cpp` — add `bool complementaryDisplayEnabled_ = false` with getter/setter; forward to `impulseRendering` in `paintEvent`; `SpaceView::frame()`/`paintEvent` geometry unchanged; shell shading cache already keys color+light.
- `src/main.cpp` — load `readComplementaryDisplay(CHAOS_CONFIG_PATH)` and apply via setter before show, alongside resolution/alternating.
- `src/space-view-test.cpp` — extend `startupResolutionAndAlternatingConfiguration` for complementary parser validation/independence; update existing `impulseRendering` calls with false; add tests for complementary enabled rendering counts/colors at N = 1/2/5/10 held endpoint, shared-boundary precedence, color-only shell parity, disabled omission and alternating-disabled behavior, immediate recolor while enabled.

## Tasks & Acceptance

**Execution:**
- [x] `src/config.toml` — ship `complementary_display = false` — record disabled startup default.
- [x] `src/emission.h`, `src/emission.cpp` — add complementary-display routing/coloring to `impulseRendering` and independent `readComplementaryDisplay` parser — deliver pure category rule and fallback.
- [x] `src/space-view.h`, `src/space-view.cpp` — session complementary-display state/getter/setter and renderer wiring — apply complementary spheres when enabled.
- [x] `src/main.cpp` — read startup setting and apply to view — wire config to runtime.
- [x] `src/space-view-test.cpp` — config and rendered-surface tests for the matrix rows and unchanged disabled behavior — prove requirements at pixels and counts.

**Acceptance Criteria:**
- REQ-12: WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render every interior sphere of each complementary impulse in the paired complementary color.
- REQ-14: WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render the spheres of both visible and complementary impulses at the current resolution level, with each shared impulse boundary sphere rendered once.
- REQ-31: The simulation shall render complementary impulse spheres with the same thin, 20%-opaque translucent shell surface, geometry, expansion and diffuse lighting as visible impulse spheres, using only the paired complementary color as the distinction with no outline-only or other non-color appearance difference.
- REQ-35: WHILE alternating existence and complementary display are enabled, the simulation shall color each shared impulse boundary sphere once in the category color of the impulse that starts at that boundary and each interior impulse sphere in its own impulse's category color.

## Implementation Notes

- Implemented on full route by a fresh subagent; diff reviewed and verification rerun by the orchestrator. Files: `src/config.toml`, `src/emission.h`, `src/emission.cpp`, `src/space-view.h`, `src/space-view.cpp`, `src/main.cpp`, `src/space-view-test.cpp`.
- `readComplementaryDisplay` parses only exact `true` (plain/quoted key), falling back false on missing/invalid/duplicate/missing file; `readAlternatingSettings` still ignores the key. `impulseRendering(..., complementaryDisplayEnabled)` renders all positive-radius spheres when alternating and complementary display are both enabled, coloring by impulse `emission / resolution` parity (even chosen, odd paired complementary); otherwise preserves the existing visible subset/chosen behavior.
- `SpaceView` owns `complementaryDisplayEnabled_` (default false) with getter/setter, passes it to `impulseRendering`, and `main` loads it from config at startup. Shading cache continues keying on light and color.
- Matrix audit: `startupResolutionAndAlternatingConfiguration` covers the config-validation row; `complementaryDisplayImpulseRendering` covers enabled/disabled/alternating-disabled counts and shared-boundary precedence at N = 1/2/5/10; `complementaryDisplaySurfaceParity` covers color-only shell parity, omitted interiors and held-endpoint change; `complementaryDisplayRecolor` covers immediate recolor and unchanged state across stopped/running/paused/held. All listed tests ran in both CTest suites.
- Verification: `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, and `ctest --test-dir build/space-view --output-on-failure` passed (2/2 tests, 164.64 s).

## Plan Change Log

## Review Triage Log

### 2026-12-25 — Review pass
- verdicts: 0 findings — high 0, medium 0, low 0, false 0, maybe-false 0
- findings: none

## Design Notes

- Impulse category for any emission `k` at resolution `N` is `floor(k / N)` (integer division): interior spheres belong to their impulse and a shared integer boundary sphere at `k = aN` maps to the impulse starting at `a`. With both modes enabled, even impulse => chosen, odd => paired complementary; this single rule also fixes shared-boundary precedence.
- Keep `impulseRendering` the one routing/color point consumed by renderer and tests. Preserve default behavior when the new flag is false so baseline and existing tests stay green.
- Parser mirrors `readAlternatingSettings` independent-line handling (comments trimmed, key quoted or bare, duplicate/invalid => false) so other keys never affect it.

## Verification

**Commands:**
- `./src/compile.sh` — configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — app and tests build cleanly.
- `ctest --test-dir build/space-view --output-on-failure` — default and DPR 2 offscreen suites pass.

## Auto Run Result

Status: built

### Summary
Implemented complementary manifestation display for ticket 5.3: the startup `complementary_display` setting now renders visible and complementary impulse spheres together when alternating existence is enabled, with shared boundary spheres rendered once in the starting-impulse category color and color as the only distinction. When complementary display is disabled the existing visible-only subset in the chosen color is preserved.

### Files Changed
- `src/config.toml` — shipped `complementary_display = false` with explanatory comment.
- `src/emission.h`, `src/emission.cpp` — added `readComplementaryDisplay` independent parser and extended `impulseRendering` with complementary-display routing and starting-impulse category coloring.
- `src/space-view.h`, `src/space-view.cpp` — added session complementary-display state, getter/setter and renderer wiring.
- `src/main.cpp` — load and apply complementary display startup setting.
- `src/space-view-test.cpp` — extended config tests and added complementary rendering, color-only surface parity, shared-boundary precedence and immediate recolor tests.

### Review Findings Breakdown
- Patches applied: 0.
- Deferred: 0.
- Rejected: 0.
- Follow-up review recommendation: false — no findings.

### Verification Performed
- `./src/compile.sh` — passed.
- `cmake --build build/space-view --parallel 3` — passed.
- `ctest --test-dir build/space-view --output-on-failure` — passed 2/2 (default and DPR 2 offscreen suites, 164.64 s).

### Residual Risks
- None identified beyond the plan's medium risk. Repository changes remain uncommitted for user review per `AGENTS.md`.
