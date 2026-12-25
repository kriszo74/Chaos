---
title: 'Choose a palette color and see it at rest'
type: feature
ticket: '1'
created: '2026-12-25'
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
status: done
baseline_revision: '9500f0e5b327d30f3151eb3943c7ffb2b408aa39'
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
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, REQ-16, REQ-17, REQ-18, REQ-19, REQ-20, REQ-21, REQ-26, REQ-27.

**Problem:** The jelenpont, léthullám shells and preview circles are fixed turquoise and the source-preview popup has no color control; the viewer cannot choose a palette color and see it at rest.

**Approach:** Add the fixed 10-color, five-reciprocal-pair palette and session-only chosen/complementary color state owned by `SpaceView`, extend the source-preview popup to 244 × 184 px with the 2 × 5 palette control and pair preview, and render the jelenpont, shells and 65%-opaque preview circles in the chosen color while preserving existing popup, AV, lighting, background and chrome behavior.

## Boundaries & Constraints

**Always:** INV-1–INV-5 remain binding. Keep the solid 6-physical-pixel jelenpont, thin 20%-opaque translucent shells with diffuse lighting, orthographic view, fixed light, `#03050C` background, interface tokens and all existing popup open/close/placement/Escape/outside-click/new-run/AV behavior. Colors are presentation-only session state, never persisted.

**Never:** Implement alternating-existence phase coloring, complementary impulse display, resolution levels/popup, custom color entries/pickers, color persistence/presets, or any `src/config.toml` color key (later stories 2–4 own those). Do not recolor background, light, control bar, popup chrome, slider fill/handle or focus accents.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-01, REQ-02 | Palette table | Startup/popup | Exactly 10 fixed named colors in 5 reciprocal pairs with approved hex values; no custom entry; pairs distinct, hue-opposite and visible on `#03050C`. | No custom value accepted. |
| REQ-07, REQ-26 | Default/fallback | Fresh session or invalid/missing selection | Chosen Turquoise `#40E0D0`, complementary Coral `#FF5263`. | Invalid selection falls back to default pair. |
| REQ-03, REQ-04, REQ-05 | Color control | Open popup | Popup shows color section, pair preview and 10 swatches with current chosen checked; choosing a swatch selects it and derives its partner. | No empty/unselected state. |
| REQ-06 | Popup preservation | Swatch click/keys while AV field dirty | Color applies immediately; popup stays open/fixed; dirty AV edit discarded; Escape/outside click/new run/AV behavior unchanged. | Invalid AV behavior unchanged. |
| REQ-08, REQ-09 | Session state | Restart vs Stop/pause/resume/held/new run | Restart resets to default pair; all in-session state changes retain chosen/complementary pair. | Never persisted. |
| REQ-16 | Preview circles | Visible at stopped t = 0 | Drawn in chosen color at 65% opacity; no complementary color. | Hidden outside stopped t = 0. |
| REQ-17, REQ-18 | Colored elements | Any color selection | Only jelenpont, emitted shells and preview circles adopt palette color; background, light, control bar and interface colors stay unchanged. | — |
| REQ-19, REQ-20, REQ-21 | Appearance/lighting | Any palette color, zoom/DPR | Jelenpont solid 6 physical px in current color; shells 20%-opaque thin surfaces in rendered color with diffuse light from fixed light, no specular/shadows/rim. | — |
| REQ-27 | Background visibility | Every chosen/complementary color | Point and shells remain distinguishable from `#03050C`. | — |

</intent-contract>

## Code Map

- `src/colors.h`, `src/colors.cpp` — new single palette definition: 10 entries ordered top row 0–4 (Turquoise, Sky blue, Azure, Violet, Rose), bottom row 5–9 (Coral, Orange, Amber, Lime, Mint); exact names and hex; reciprocal partner `(index + 5) % 10`; default index 0; invalid-index normalization.
- `src/space-view.h`, `src/space-view.cpp` — `SpaceView` owns session `int chosenColorIndex_ = 0` with getters for chosen/complementary colors and a selection setter normalizing invalid indices; `minimumPreviewViewSize()` becomes 260 × 432; `SourcePopup` rebuilds to fixed 244 × 184 px with color label row, decorative pair preview, 2 × 5 swatch grid and unchanged AV row; `paintEvent` colors shells, preview circles at alpha 166 and point with chosen color; `ShellShading` cache key includes shell color and light; `clampPopup`/event filter lifetime logic stays.
- `src/main.cpp` — extend `CHAOS_SESSION_PROBE` with optional color set/report flags while preserving existing `av=` output.
- `src/space-view-test.cpp` — update old 272 × 264 / 256 × 100 expectations; add palette, popup color-control, accessibility/keyboard, default/fallback, rendering at rest, retention/restart and unchanged-chrome tests.
- `CMakeLists.txt` — register `src/colors.cpp`/`src/colors.h` in `space-view`.

## Tasks & Acceptance

**Execution:**
- [x] `src/colors.h`, `src/colors.cpp`, `CMakeLists.txt` — add the fixed palette table, reciprocal pairing and invalid-index fallback; register sources.
- [x] `src/space-view.h`, `src/space-view.cpp` — add session color state and getters/setter; rebuild `SourcePopup` to 244 × 184 px with "Szín" label, 30 × 14 pair preview, 2 × 5 28 × 28 swatches (4 px gaps, columns x = 44/76/108/140/172; rows y = 64/96), selected check badge + white inset outline, hover outline, turquoise focus ring, pointing hand, accessible names/descriptions/checked state and roving arrow/Home/End/Space/Enter navigation; sync on open/selection/AV changes; apply chosen color to shell shading (cache includes color), preview circles (65% opacity) and jelenpont; set minimum view 260 × 432.
- [x] `src/main.cpp` — add `--session-probe-set-color=<index>` and `--session-probe-color` so a test can verify selection in one process and default reset in a fresh process.
- [x] `src/space-view-test.cpp` — update size expectations and add tests exercising palette values/pairs/contrast, popup geometry/accessibility/keyboard/dirty-AV/preserved lifetime, all 10 colors recolor point at 6 px across zoom/DPR, preview at 65% opacity, shell 20% opacity/diffuse falloff, unchanged background/light/chrome, fallback and retention/reset; keep existing suite green.

**Acceptance Criteria:**
- REQ-01: The simulation shall offer only the fixed 10-color palette in five reciprocal pairs with the approved names and hex values and no custom color values.
- REQ-02: Each palette color shall pair reciprocally with its partner, and every color and pair shall be distinct, approximately opposite in hue family, and visible against `#03050C` for solid point size and 20%-opaque diffuse shells.
- REQ-03: Selecting either member of a palette pair shall make it the chosen color and derive the reciprocal partner as paired complementary color.
- REQ-04: The source-preview popup shall contain the color control for the jelenpont's chosen palette color.
- REQ-05: When the source-preview popup opens, it shall display the currently selected palette color in the color control.
- REQ-06: The color control shall not change the source-preview popup's open, close, placement, Escape, outside-click, new-run or AV control behavior.
- REQ-07: Each application session shall start with Turquoise `#40E0D0` chosen and Coral `#FF5263` paired complementary.
- REQ-08: The chosen color shall not persist across application restarts.
- REQ-09: The chosen color shall be retained across Stop, pause, resume, the held `t = 10` endpoint, new runs and resolution changes within the session.
- REQ-16: While preview circles are visible at stopped `t = 0`, they shall be drawn in the chosen color at 65% opacity, excluding the paired complementary color.
- REQ-17: Only the jelenpont, its emitted léthullám impulse spheres and its preview circles shall use palette colors.
- REQ-18: The view background, fixed scene light and existing interface colors shall remain unchanged when colors change.
- REQ-19: The jelenpont shall render as the inherited solid 6-physical-pixel sphere in its current color regardless of zoom.
- REQ-20: Every rendered emitted shell shall render as the inherited thin 20%-opaque translucent spherical surface in its rendered color.
- REQ-21: Diffuse lighting from the fixed scene light shall apply to the jelenpont and each rendered shell in its rendered color, without specular highlights, cast shadows or artificial rim lighting.
- REQ-26: If no valid palette color is selected, the simulation shall use Turquoise `#40E0D0` and Coral `#FF5263`.
- REQ-27: The jelenpont and its emitted shells shall remain distinguishable from the `#03050C` view background for every palette color and paired complementary color.

## Implementation Notes

- Implemented on full route by a fresh subagent; diff reviewed and verification rerun by the orchestrator. Files: `src/colors.h`, `src/colors.cpp`, `src/space-view.h`, `src/space-view.cpp`, `src/main.cpp`, `src/space-view-test.cpp`, `CMakeLists.txt`.
- Palette table is `Colors::palette()` with top-row indices 0–4 and bottom-row indices 5–9; `complementaryIndex` is `(normalizeIndex + 5) % 10`. `SpaceView::chosenColorIndex_` defaults to 0 and normalizes invalid indices to 0. At-rest rendering applies the chosen color to shells, 65%-alpha preview circles (alpha 166) and the jelenpont; shell shading cache includes color. Alternating/complementary phase coloring and resolution behavior remain out of scope for later stories.
- Popup is 244 × 184 px with 2 × 5 swatches at 28 × 28 and 4 px gaps, selected check badge/inset outline, hover outline, turquoise focus ring, accessible names/descriptions and roving arrow/Home/End/Space/Enter selection; existing Escape/outside-click/new-run/AV behavior is preserved. Minimum view is 260 × 432 px.
- Matrix audit: `paletteDefinition` covers REQ-01/02/07/26 table, pairing, contrast and invalid fallback; `popupColorControl` and `colorControlKeyboardAndDirtyAv` cover REQ-03/04/05/06 and REQ-26; `restartDoesNotPersistColor` covers REQ-08 across processes; `paletteFallbackAndRetention` covers REQ-07/09/26 retention across phase transitions and fresh sessions; `paletteRenderingAtRest` covers REQ-16/17/19/27 preview opacity, point size, state invariance and visibility; `paletteShellAndChrome` covers REQ-17/18/20/21 shell compositing/falloff, light/background/chrome unchanged; existing `translucentSurfaces`, `liveInputAndBackground`, `fixedPointAcrossZoomAndResize` and popup/lifecycle tests still pass. All listed tests ran in both CTest suites.
- Verification: `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, and `ctest --test-dir build/space-view --output-on-failure` all passed at default and DPR 2 (2/2 tests, 154.25 s).

## Plan Change Log

## Review Triage Log

### 2026-12-25 — Review pass
- verdicts: 3 findings — high 0, medium 2, low 1, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` Accessible palette group `color-palette` was an empty sibling and swatches were direct popup children, so the "Color" group was not linked to the swatches in the accessibility tree — fixed by making all 10 swatches children of `paletteGroup_` at unchanged popup coordinates, updating focus-ring mapping and tests; rerun both CTest suites passed.
  - `[medium]` `[patch]` Color selection emitted no accessibility announcement of the chosen and paired complementary names — fixed by sending `QAccessibleAnnouncementEvent` ("Current color pair: X and Y") from `SpaceView::setChosenColorIndex` only when the selected index actually changes; no announcement on popup open/sync; rerun both CTest suites passed.
  - `[low]` `[patch]` Decorative `PairPreview` child widget was exposed as an unnamed accessible client — fixed by removing the child widget and painting both chips directly in `SourcePopup::paintEvent`, with tests sampling popup pixels; rerun both CTest suites passed.

### 2026-12-25 — Follow-up review pass
- verdicts: 3 findings — high 0, medium 2, low 1, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` Left-button presses and drags on non-interactive popup surfaces (color label, pair-preview chips, palette gaps, panel background) propagated to `SpaceView::mousePressEvent` and orbited the camera — fixed by overriding `SourcePopup::mousePressEvent` to accept events; rerun both CTest suites passed.
  - `[medium]` `[patch]` `PaletteSwatch` cleared its keyboard focus ring on `ActiveWindowFocusReason` and ignored the matching focus-in reason, so the ring vanished after alt-tab while focus stayed on the swatch — fixed by skipping the clear for `ActiveWindowFocusReason`; rerun both CTest suites passed.
  - `[low]` `[patch]` Pair-preview chips painted at y = 46..60 instead of the centered y = 45..59 within the 16 px color label row — fixed by moving both chip rects up 1 px to y = 45.5; rerun both CTest suites passed.

## Design Notes

- One palette table in `colors` is the only source of names/hex/pairing; swatch order and pair columns are derived, not duplicated. Pair preview chips show chosen then complementary.
- `SpaceView` is the single session color owner; the popup renders from it and sends selection requests, matching the existing AV pattern. Color state is not read from or written to config and is untouched by `EmissionClock` phase transitions.
- The existing global event filter already consumes Escape and scopes outside clicks to the popup ancestor, so swatches inside the popup never close it; `FocusOut` on the AV field already discards dirty edits when a swatch takes focus.
- Preview visibility/geometry and lighting math stay unchanged; only the color inputs change. Shell shading cache invalidates on color or light change; default Turquoise keeps existing test pixels identical.

## Verification

**Commands:**
- `./src/compile.sh` — configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — app and tests build cleanly.
- `ctest --test-dir build/space-view --output-on-failure` — default and DPR 2 offscreen suites pass, including new palette/color tests.
- `./src/run.sh -platform offscreen` — smoke launch; inspect popup and at-rest palette colors via test captures if desired.

**Manual checks (if no CLI):**
- Open popup, verify 10 swatches in five pair columns, selected Turquoise checked with pair preview Turquoise/Coral, click every swatch and confirm immediate point/preview recolor, fixed popup, unchanged AV/chrome, and reset after restart.

## Auto Run Result

Status: built

### Summary
Follow-up review pass completed on the built ticket 5.1 implementation. Three findings (medium 2, low 1) were patched: the source-preview popup now consumes mouse presses on non-interactive surfaces so clicking or dragging inside it cannot orbit the camera; `PaletteSwatch` keeps its keyboard focus ring across window deactivation/reactivation; and the pair-preview chips are vertically centered in the color label row (y = 45..59). Repository changes remain uncommitted for user review per `AGENTS.md`.

### Files Changed
- `src/colors.h`, `src/colors.cpp` — fixed 10-color, five-pair palette table with reciprocal pairing and invalid-index normalization.
- `src/space-view.h`, `src/space-view.cpp` — session color state, 244 × 184 px popup with palette/pair preview, accessible swatch control, chosen-color rendering for point/shells/preview circles, popup mouse-press consumption, focus-ring persistence across window activation, and centered pair-preview chips.
- `src/main.cpp` — optional session-probe color set/report flags preserving `av=` output.
- `src/space-view-test.cpp` — palette, popup, keyboard/accessibility, rendering, retention and restart tests with updated geometry expectations.
- `CMakeLists.txt` — registered `src/colors.cpp`/`src/colors.h` in the `space-view` target.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-colors/tickets/story-choose-a-palette-color-and-see-it-at-rest-result.md` — plan, review triage log and run result.

### Review Findings Breakdown
- Patches applied: 3 (medium 2, low 1).
- Deferred: 0.
- Rejected: 0.
- Follow-up review recommendation: false (follow-up pass; no `high` finding patched; no unverified risk named).

### Verification Performed
- `./src/compile.sh` — passed.
- `cmake --build build/space-view --parallel 3` — passed.
- `ctest --test-dir build/space-view --output-on-failure` — passed 2/2 (default and DPR 2 offscreen suites, 152.56 s).
- `./src/run.sh -platform offscreen` — smoke launch ran until the 2 s timeout (exit 124), confirming startup with no crash.

### Residual Risks
- None identified beyond the plan's recorded medium risk; native GUI/popup visual inspection was not run separately from the offscreen automated tests.

