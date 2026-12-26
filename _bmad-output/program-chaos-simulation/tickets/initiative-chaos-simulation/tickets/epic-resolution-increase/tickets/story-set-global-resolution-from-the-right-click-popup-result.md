---
title: 'Set global resolution from the right-click popup'
type: feature
ticket: 2
created: '2026-12-26'
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
status: done
baseline_revision: '89e9d53d2ae82fe430c01db07f9cb3dd92ad0ce6'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
warnings: [oversized]
deferred: []
---

<intent-contract>

## Intent

**Traces:** REQ-35, REQ-36, REQ-37, REQ-38, REQ-39, REQ-40, REQ-41, REQ-42, REQ-43, REQ-47

**Problem:** Global resolution geometry, startup config and color/alternating composition exist, but the space view has no right-click resolution popup and its input arbitration handles only the source-preview popup, so the viewer cannot change the global resolution at runtime.

**Approach:** Add a separate fixed 244 × 136 px resolution popup hosted by `SpaceView`, opened by right-clicking the viewport and bound to the existing session resolution and recompute/repaint path (`setResolution` → `simulationGeometry`/`impulseRendering`), plus dual-popup click, z-order, focus, Escape and placement handling and focused Qt coverage.

## Boundaries & Constraints

**Always:** INV-1, INV-2, INV-3, INV-4, INV-5; resolution changes preserve simulation time, run phase, alternating emission phase, integer impulse boundaries, AV, camera, zoom, preview state and CAP-10 colors including jelenpont phase color; the offered levels are exactly 2, 5, 10 with baseline 1 read-only fallback; resolution popup uses interface tokens only, never palette colors.

**Never:** per-source resolution, config writes, automatic/adaptive density reduction, changing shell/color geometry formulas or emission rules, changing source-preview popup layout/value behavior or its fixed-position rule, adding sliders/fields/Apply buttons/baseline option, or swallowing outside-click/run-control actions.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-35 | Right-click opens popup | Right-click in viewport in any phase, including source hit target | Popup opens at pointer anchor; no orbit, camera/time/phase/state change | Right-click on popup/control bar ignored |
| REQ-36 | Global for all sources | Select level in popup | One `SpaceView::resolution()` changes for all shells/source; no per-source control | None |
| REQ-37 | Levels and current readout | Popup open at N = 2/5/10 or baseline 1 | Segments 2/5/10 shown, current readout shows `2`/`5`/`10` or `1 (alapértelmezés)`; baseline not selectable | No baseline segment exists |
| REQ-38 | Immediate application | Select 2/5/10 while stopped/running/paused/held | `setResolution` applies immediately; scene/shell sets recompute at unchanged frame with new N+1 representation; routing subset updates | Selecting current level is a no-op |
| REQ-39 | Preserves phases/boundaries | Resolution change in each phase/alternating phase | Frame, phase, alternating phase, colors, AV, camera, zoom, preview visibility unchanged; held stays held at t=10; stopped adds no shells | None |
| REQ-40 | Session retention | Change N, then Stop/pause/held/new run/close-reopen | N retained as session state until another selection or app restart | None |
| REQ-41 | Next start reads config | Runtime selection with config file present | `src/config.toml` bytes unchanged; fresh view/start still reads configured value | File never written |
| REQ-42 | Popup independence | Open/use/close either popup with other open | Other popup position/state/values unchanged; clicks inside one not outside click for other; z-order raise works | Escape closes only active/last-interacted popup |
| REQ-43 | Dismissal | Close ×, Escape, outside click, control bar, new run/Stop | Popup closes; resolution and all state retained | None |
| REQ-47 | Color independence | Change resolution across alternating phases/colors | Chosen/complementary colors and jelenpont phase color preserved; resolution popup chrome uses interface tokens only | None |

</intent-contract>

## Code Map

- `src/space-view.h` — `SpaceView` owns `resolution_`/`setResolution` (lines 49–50, 426–434), `SourcePopup *popup_`, input methods and `eventFilter`; add resolution-popup member and arbitration helpers.
- `src/space-view.cpp` — `PaletteSwatch`/`SourcePopup` custom overlay pattern (lines 34–361), `setResolution`/`setPhase`/`closeSourcePopup` (426–486), `clampPopup` (508–560), `resizeEvent`/`eventFilter` (562–589), `mousePressEvent`/`mouseReleaseEvent` (731–780), `paintEvent` shading cache (653–671); reuse `simulationGeometry`/`impulseRendering`; add `ResolutionPopup` and dual-popup logic here.
- `src/emission.h`, `src/emission.cpp` — `simulationGeometry(frame, av, resolution)` and `impulseRendering` already provide recompute/routing/color rules; no change expected.
- `src/main.cpp` — already reads `readResolution(CHAOS_CONFIG_PATH)` into `SpaceView`; no runtime config reload or write; no change expected.
- `src/run-controls.cpp` — `run-controls` child widget is always-visible obstacle and outside-click/new-run trigger; no change expected.
- `src/space-view-test.cpp` — popup helpers (around lines 200–340), popup/coexistence tests (`popupColorControl`, `colorControlKeyboardAndDirtyAv`, `sourcePopup`, `popupAtMinimumViewSize`, `clampPopupKeepsControlsAccessible`, `resizeKeepsSourceAndControlsAccessible`, `heldEndpointSceneAndPopup`, `resolutionChangeColorComposition`); add resolution-popup tests nearby.

## Tasks & Acceptance

**Execution:**
- [x] `src/space-view.h` — add `ResolutionPopup` forward declaration/member, resolution-popup visibility/clamp/placement helpers, and popup interaction z-order/focus state; keep existing public API stable.
- [x] `src/space-view.cpp` — implement `ResolutionPopup` (fixed 244 × 136 px panel, title `Felbontás`, close `Close`, readout `Jelenlegi szint` / `Current resolution level`, three 70 × 32 px segments 2/5/10 at x=12/87/162 with 4 px radius, helper `1 = alapértelmezés (nem választható)`, radio-group accessibility/arrow-home-end-space-enter/focus ring, selected check+outline, baseline no-check state) bound to `SpaceView::setResolution` with immediate repaint/recompute and announcement; right-click viewport opening with pointer anchor/12 px gap/8 px inset/obstacle priority and fixed position; resize clamp; right-click on popups/control bar ignored.
- [x] `src/space-view.cpp` — extend `eventFilter`/`setPhase`/`mousePressEvent` for dual-popup coexistence: click hit-test order, raise most-recently-interacted popup, clicks inside one don't close other, outside click closes both without swallowing, source hit target opens/keeps source and not outside for resolution, Escape closes only active/last-interacted popup and moves focus safely, Tab order across open popups, control-bar/new-run/Stop close behavior, held transition stays open, selection/dismissal preserves state/colors/config file.
- [x] `src/space-view-test.cpp` — add focused Qt tests at the public `SpaceView` seam covering all REQs: popup layout/geometry/accessibility/readout/baseline state, right-click opening in all phases with no orbit/state change, selection 2/5/10 immediate recomputation and preserved frame/phase/colors/AV/preview including held t=10, session retention and config immutability, dual-popup coexistence/z-order/outside-click/Escape/focus/persistence, placement/avoidance/clamp at minimum 260 × 432 view and resize, and keyboard/Dismissal flows; run at DPR 1 and 2.

**Acceptance Criteria:**
- REQ-35: WHEN the viewer right-clicks in the space view in any phase, the simulation shall open the resolution popup without changing camera orientation or simulation state.
- REQ-36: The resolution popup shall control one global resolution level for all sources with no per-source controls.
- REQ-37: The popup shall show segments 2, 5, 10 and the current effective level, including `1 (alapértelmezés)` with no checked segment when baseline 1 applies and no selectable baseline option.
- REQ-38: WHEN an offered level is activated, the simulation shall apply it immediately and recompute the jelenpont and full emitted shell set from t = 0 at the current simulation time with the new N+1-sphere representation, shared boundaries counted once, displaying the routing-eligible subset.
- REQ-39: WHEN resolution changes, simulation time, run phase, alternating emission phase, integer impulse boundaries, colors and jelenpont phase color shall remain unchanged with no reset; stopped t=0 adds no shells and preserves preview; running continues; paused stays paused; held stays held at t=10 with 10N frozen shells and updated rendered N counts.
- REQ-40: The selected level shall persist in session state across Stop, pause, held endpoint, new runs and popup close/reopen until another selection or restart.
- REQ-41: Runtime resolution changes shall not modify `src/config.toml`; next application start shall read the config again.
- REQ-42: The resolution popup and source-preview popup shall be independent in state, position, clicks, z-order and focus, and opening/using/closing either shall not change AV, time, phase, alternating phase, colors, preview, camera, zoom or the other popup.
- REQ-43: The viewer shall dismiss the resolution popup by ×, Escape, outside click, control-bar action or new-run/Stop without changing resolution.
- REQ-47: All jelenpont and impulse sphere colors and jelenpont phase color shall remain governed only by CAP-10 and unchanged by resolution level or resolution changes.

## Implementation Notes

- Added `ResolutionPopup`/`ResolutionSegment` in `src/space-view.cpp` bound to `SpaceView::setResolution`; the popup implements the 244 × 136 layout, current-level readout including `1 (alapértelmezés)`, segments 2/5/10 with selected check/outline and keyboard focus ring, radio-group accessibility, immediate application, and right-click opening with pointer anchoring/obstacle-aware placement and resize clamping.
- Extended `SpaceView` input arbitration for dual-popup coexistence: hit-testing/raise order, click scoping, outside-click closing both without swallowing, Escape targeting the active/last-interacted popup with focus handoff, cross-popup Tab order, and closed-on-Stop/new-run/open-on-held behavior. `EmissionClock::runStarted` now closes both popups.
- Added eight focused Qt tests in `src/space-view-test.cpp` covering the resolution popup layout/accessibility, right-click placement, immediate selection/state preservation across all phases including held t = 10, keyboard/dismissal, session retention/config immutability, dual-popup coexistence, minimum-view clamping, and color independence.
- Review patch pass fixed baseline Home selection, true RadioButton/Grouping accessible roles, the 12 px check mark, the popup's arrow cursor, and `runStarted` closing the resolution popup; tests were extended for each fix.
- Verification after patches: `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, focused new tests at DPR 1 and DPR 2, `tickets.py trace` (`clean: true`), full `ctest` (2/2 suites), and native X11 focused tests all passed.
- Follow-up review pass fixed raising the already-visible source-preview popup and updating `lastInteractedPopup_` on source-hit-target click, and disabled the AV field context menu so right-clicks on the source-preview field are ignored; tests were extended for both.
## Plan Change Log

## Review Triage Log

### 2026-12-26 — Review pass
- verdicts: 5 findings — high 0, medium 1, low 4, false 0, maybe-false 0
- findings:
  - `[low]` `[patch]` At baseline level 1, pressing Home while Resolution 2 has roving focus only set focus visibility and did not apply level 2 because the `targetIndex == index` branch skipped selection — made same-index Home/End targets still apply the focused segment's level; extended the keyboard test to cover baseline Home.
  - `[medium]` `[patch]` Resolution segments exposed CheckBox and the group exposed Client roles instead of an exclusive radio group/radio buttons (no `setAutoExclusive(true)`, no accessible grouping role) — enabled `autoExclusive` with temporary disable during baseline sync, added accessible factory exposing `RadioButton` for segments with checkable/checked state and `Grouping` for the named resolution group; tests assert the roles and exclusive flag.
  - `[low]` `[patch]` The selected check mark path was smaller than the specified 12 px check mark beside the numeral — resized the drawn path to a 12 px check mark (including 2 px stroke), preserving selected white-pixel checks and layout.
  - `[low]` `[patch]` Resolution popup background/group/labels/readout inherited the SpaceView pointing-hand cursor when opened over the source hit target — set the default arrow cursor on the popup so only Close and segments show the pointing hand; tests assert arrow cursors on popup/group/readout.
  - `[low]` `[patch]` `EmissionClock::runStarted` closed only the source popup, leaving an open resolution popup when a new run started without `phaseChanged` wired to `setPhase` — made `runStarted` call `closeResolutionPopup()` too; added a direct test for that seam.

### 2026-12-26 — Review pass
- verdicts: 2 findings — high 0, medium 1, low 1, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` Left-clicking the 24 × 24 px source hit target while the source-preview popup was already visible did not raise it or update `lastInteractedPopup_` (the `setLastInteractedPopup` call sat inside the `!popup_->isVisible()` open branch), so an overlapping resolution popup stayed on top and focusless Escape closed the resolution popup first instead of the source popup despite the coexistence rule — on release over the source hit target with the popup visible, call `setLastInteractedPopup(popup_)` so the source popup raises and becomes last-interacted; updated the coexistence test to expect focusless Escape to close the raised source popup before the resolution popup.
  - `[low]` `[patch]` Right-clicking the source-preview AV number field was not ignored: `QLineEdit` kept its default context menu policy and could show its standard context menu, contrary to the rule that right-clicks on any popup surface including the number field are ignored — set `Qt::NoContextMenu` on `av-field`; extended the coexistence test to send right-click/context-menu events to the field and assert no popup menu, unchanged text/AV and both popups still open.
## Design Notes

- Keep `SourcePopup` and `ResolutionPopup` as separate child `QWidget`s of `SpaceView` with their existing inline-class style in `space-view.cpp`; create the resolution popup alongside the source popup and use object names (`resolution-popup`, `resolution-group`, `resolution-2`, `resolution-5`, `resolution-10`, `resolution-current`, `resolution-close`) so tests and accessibility queries stay consistent with the existing source-popup tests.
- Reuse `SpaceView::setResolution` as the single session-state seam: keep its normalization (`1`, `2`, `5`, `10`), no-op on equal value, immediate `update()`, and make it sync the resolution popup without writing config or touching phase/frame/AV/colors. Popup selection calls this seam; `ResolutionPopup::sync()` renders readout/checked/roving-focus state from `view_->resolution()`.
- Implement placement as a scored candidate set: anchor above/below (12 px gap, horizontally centered), clamped to 8 px inset, plus obstacle-edge candidates; prefer candidates intersecting none of run controls, visible source popup, source hit target in that avoidance priority, then above, then below, then closest to click; if unavoidable, keep controls clear and minimize overlap/distance. Never re-anchor while open; clamp on resize only.
- For input arbitration, centralize “inside popup” detection (`widget == popup || popup->isAncestorOf(widget)`) and track `lastInteractedPopup_` on open, mouse press inside, and focus-in; use `raise()` for z-order. Existing single-popup tests must keep passing exactly, so preserve source-popup internal tab order and its existing outside-click/close semantics while adding the resolution popup to the same filter paths.
- Tests should assert observable UI state and pixels/geometry (popup size/positions, segment layout, `SpaceView::resolution()`, rendered scene equality where state is preserved, config bytes), not only private flags; include a baseline `setResolution(1)` setup and both alternating/phases to exercise REQ-37/39/47.

## Verification

**Commands:**
- `./src/compile.sh` — expected: configure/build succeeds.
- `cmake --build build/space-view --parallel 3` — expected: all targets build including tests and session probe.
- `./build/space-view/space-view-test <new-resolution-test-functions> -platform offscreen` — expected: pass at DPR 1.
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test <new-resolution-test-functions> -platform offscreen` — expected: pass at DPR 2.
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation | python3 -c 'import json,sys; d=json.load(sys.stdin); sys.exit(0 if d["clean"] else 1)'` — expected: `clean: true`.
- `ctest --test-dir build/space-view --output-on-failure` — expected: default and DPR 2 offscreen suites both pass.
- Native X11 check per `REVIEW.md` for popup layout/overlay changes: `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/space-view-test <new-resolution-test-functions>` — expected: pass sequentially, not concurrently with the app.

## Auto Run Result

Status: built

Summary of implemented change: the follow-up review pass preserved the built resolution popup and source-preview coexistence behavior, fixing source-hit-target popup raising/last-interacted state and suppressing the AV number field context menu on right-click, with focused test coverage extended for both.

Files changed:
- `src/space-view.cpp` — raise the already-visible source-preview popup and mark it last-interacted on source-hit-target left-click; disable the AV field context menu so right-clicks on the source popup surface are ignored.
- `src/space-view-test.cpp` — added `QContextMenuEvent` coverage for right-click on the source AV field, and updated coexistence expectations so Escape without popup focus closes the source popup first after clicking the visible source hit target.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-resolution-increase/tickets/story-set-global-resolution-from-the-right-click-popup-result.md` — recorded the review triage entry, implementation note and this result.

Review findings breakdown: 2 findings — 2 patched (medium 1, low 1), 0 deferred, 0 rejected. Patched this pass: source-hit-target raise/last-interacted fix and AV-field right-click context-menu suppression. Deferred items: none.

Follow-up review recommendation: false (follow-up pass; no high finding was patched; patched counts: high 0, medium 1, low 1).

Verification performed:
- `./src/compile.sh` — passed.
- `cmake --build build/space-view --parallel 3` — passed (all targets).
- `./build/space-view/space-view-test resolutionPopupLayoutAndAccessibility resolutionPopupRightClickPlacement resolutionPopupSelectionPreservesState resolutionPopupKeyboardAndDismissal resolutionPopupSessionRetentionAndConfig resolutionPopupCoexistence resolutionPopupControlsAndMinimumView resolutionPopupColorIndependence -platform offscreen` — passed (10 passed including init/cleanup).
- `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test resolutionPopupLayoutAndAccessibility resolutionPopupRightClickPlacement resolutionPopupSelectionPreservesState resolutionPopupKeyboardAndDismissal resolutionPopupSessionRetentionAndConfig resolutionPopupCoexistence resolutionPopupControlsAndMinimumView resolutionPopupColorIndependence -platform offscreen` — passed (10 passed including init/cleanup).
- `uv run _bmad/method/scripts/tickets.py --project-root . trace _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation` — `clean: True`.
- `ctest --test-dir build/space-view --output-on-failure` — passed 2/2 (default 91.78 s, DPR 2 103.53 s).
- Native X11 focused tests: `LD_LIBRARY_PATH=/home/kriszo/.local/lib DISPLAY=:0 QT_QPA_PLATFORM=xcb ./build/space-view/space-view-test resolutionPopupLayoutAndAccessibility resolutionPopupRightClickPlacement resolutionPopupSelectionPreservesState resolutionPopupKeyboardAndDismissal resolutionPopupSessionRetentionAndConfig resolutionPopupCoexistence resolutionPopupControlsAndMinimumView resolutionPopupColorIndependence` — passed (10 passed including init/cleanup).

Residual risks: the plain native X11 command fails to load the Qt xcb plugin because `libxcb-cursor0` is not on the default loader path in this environment; the native check passed with the local runtime library path in `LD_LIBRARY_PATH`. The AV-field right-click test exercises synthesized right-click and context-menu events rather than a desktop menu interaction.

