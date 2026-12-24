---
title: "Forrás-előnézet — UX companion"
type: ux-companion
status: final
version: 1.0.0
created: "2026-12-24"
updated: "2026-12-24"
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
sources:
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-source-preview/epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md"
  - "_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/epic-run-control.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/toolbar-example.jpg"
  - "src/main.cpp"
  - "src/run-controls.cpp"
  - "src/space-view.cpp"
  - "src/config.toml"
companions:
  - "ux-source-preview-states.svg"
---

# Forrás-előnézet (source preview) — UX companion

## Table of Contents

- [Purpose and scope](#purpose-and-scope) — what this companion settles
- [Supersessions and alignment](#supersessions-and-alignment) — how conflicting old rules are handled
- [Visual basis and tokens](#visual-basis-and-tokens) — reference toolbar and palette
- [State model](#state-model) — stopped, running and paused at a glance
- [Source hit target and cursor](#source-hit-target-and-cursor) — clickable 6 px forrás
- [Preview circles at t = 0](#preview-circles-at-t--0) — 3–5 circle miniature form
- [Source-preview popup](#source-preview-popup) — placement, layout, AV controls, closing
- [Control bar](#control-bar) — Play/Pause toggle and separate Stop
- [State transitions](#state-transitions) — triggers and exact results
- [Edge cases and failure modes](#edge-cases-and-failure-modes) — verification matrix
- [Requirement traceability](#requirement-traceability) — PRD coverage
- [UX decisions and references](#ux-decisions-and-references) — open gaps, visuals and inputs

## Purpose and scope

This UX companion accompanies the [source-preview PRD](prd-epic-source-preview/prd-epic-source-preview.md), [epic ticket](tickets/epic-source-preview/epic-source-preview.md), [glossary](glossary.md), and accepted [architecture](arch-epic-source-preview/arch-epic-source-preview.md). It translates their requirements into interaction and visual guidance without changing those sources. The PRD and architecture agree on preview visibility, including at the start of a run.

The forrás (source) and the jelenpont (current point) are the same entity. Hungarian domain terms keep their [glossary](glossary.md) meanings. This companion covers:

- the clickable 6 px forrás, its hit target and cursor;
- the 3–5 circle forrás-előnézet (source preview) shown at t = 0;
- the source-preview popup with its AV (absolut velocity) slider, number field, Enter handling and close control;
- the updated bottom control bar with a Play/Pause toggle and a separate Stop button;
- the stopped, running and paused (pillanatállj) states.

Out of scope, matching the PRD: AV presets and persistence, multiple points, pulsation and rotation, light control, changing the `t = 10` endpoint, future acceleration or slowdown, the full UI shell, log viewer and settings. Direct viewer movement of the forrás apart from AV remains excluded.

**Time and geometry:** `t` is measured in simulation time units; emanáció (emanation), the expansion of léthullámok, is the fundamental measure. The wave emitted at `t = 0` has radius `t` simulation distance units from its own emission center, including radius 10 at the `t = 10` boundary, regardless of AV or elapsed real time. By default the endpoint corresponds to 10 seconds of real time; performance problems may extend that time, and future acceleration or slowdown may change it. Preserve geometric proportions across timing modes: positions and radii share one projection and scale, and at AV 1 the source and horizon remain coincident.

## Supersessions and alignment

The source-preview PRD already records the following conflicts and their replacements under "Changes to the parent". This companion follows those replacements and edits no ticket or brief.

| Existing rule | Old rule (summary) | Replaced by in the source-preview PRD | UX consequence |
| --- | --- | --- | --- |
| `INV-2` (initiative) | First point stays fixed at the origin. | Amended moving first point: starts at the origin and moves along +x at AV × léthullám expansion rate (REQ-04, REQ-05). | Forrás is at the origin only at t = 0; during a run it moves along +x. |
| Initiative non-goal | Moving the first point away from the origin. | Removed; AV motion is in scope. | No "cannot move" affordance; the only motion control is AV in the popup. |
| Brief lines 42 and 65 (committed revision) | One fixed point at the origin. | Working-tree brief Vision entries already describe moving source and AV, forrás-előnézet and pillanatállj; PRD REQ-04/05. | Brief and tickets are not edited by this companion. |
| `epic-point-emission` REQ-01 | Position the point at the origin (0,0,0). | REQ-04 origin at t = 0 and REQ-05 AV motion. Point-emission REQ-02 (no direct viewer move) remains. | Origin is the t = 0 reset position, not a permanent position. |
| `epic-run-control` REQ-15 | Control bar contains only Play and Stop buttons. | REQ-39 Play/Pause toggle and a separate Stop button. | Left control is a toggle; the two-button bar remains. |
| `epic-run-control` REQ-16 | Running indicator: outline around Play. | REQ-40 pause icon on the toggle while running. | Toggle shows pause bars and carries the active-session outline (see [Control bar](#control-bar)). |
| `epic-run-control` REQ-17 | Stopped indicator: outline around Stop. | REQ-41 play icon on the toggle when stopped or paused. | Stop keeps the outline only in the stopped state. |
| `epic-run-control` REQ-04 | Pressing Play during a run continues unchanged. | REQ-42 toggle during a run pauses at the current simulation time. | Pressing the pause icon freezes time instead of being a no-op. |
| `epic-run-control` non-goal | Pausing or changing run length. | Pause is in scope (REQ-42–REQ-45); the endpoint remains `t = 10` simulation time units (INV-4). | Three run states exist; the endpoint remains fixed. |
| `epic-run-control` REQ-07/08 and final-image wording | Keep the final image visible at the endpoint. | REQ-13/REQ-15: at `t = 10` reset to the initial state at t = 0, with the forrás at the origin, no léthullámok and AV retained. | The endpoint resets the simulation like Stop and shows the t = 0 preview again, but does not itself close the popup. |

The existing emission interval, expansion rate, shell appearance and lighting, viewport surface behavior, frame-handling modes, camera/zoom controls and fixed light remain applicable. `INV-4` requires reconciliation of older simulation-second terminology with the `t = 10` simulation-unit endpoint; `INV-5` (camera and zoom controllable) continues.

**Popup lifetime alignment:** The later decision in the [epic Notes](tickets/epic-source-preview/epic-source-preview.md#notes) supersedes the older PRD and architecture wording that keeps the popup open on Stop, pause and resume. Those companion documents still need alignment; this UX companion does not modify them. The automatic `t = 10` reset is not a click and does not itself close an open popup.

## Visual basis and tokens

The control bar continues the supplied [toolbar-example.jpg](tickets/epic-run-control/toolbar-example.jpg): a compact dark rounded panel with crisp white line icons and a thin white rounded outline around the active-state item, never a filled selection background. The current implementation (`src/run-controls.cpp`) uses a `#171D2D` panel, 40 × 40 px icon buttons, 2 px white strokes and a 4 px corner radius on the outline; keep those proportions.

| Token | Value | Use |
| --- | --- | --- |
| `bg-space` | `#03050C` | Viewport background (existing scene background). |
| `surface-panel` | `#171D2D` | Control bar and popup panel. |
| `surface-field` | `#0B1120` | Number field background. |
| `border-panel` | `#38425A` | 1 px popup border; subtle separators. |
| `border-field` | `#4B5873` | 1 px number field border. |
| `outline-active` | `#FFFFFF` | 2 px icon strokes and active-state outline. |
| `accent-turquoise` | `#40E0D0` | Point, shells, preview circles, slider fill/handle, focus border. |
| `text-primary` | `#F2F5FA` | Titles and field values. |
| `text-secondary` | `#AAB3C5` | Endpoint labels and helper text. |
| `invalid` | `#E06C6C` | Transient invalid-entry border (600 ms). |
| `radius-panel` | `8 px` popup, `6 px` control bar | Rounded surfaces. |
| `radius-control` | `4 px` | Number field and active outline. |
| `type` | System UI font, 12 px labels, 13 px field/title | No display type; keep the app compact. |

## State model

The control bar's outline encodes stopped versus active session: outline on Stop means stopped; outline on the Play/Pause toggle means the session is active (running or paused). The toggle icon distinguishes running (pause bars) from paused (play triangle).

| State | Simulation time | Forrás and léthullámok | Preview circles | Control bar | Popup | Camera / zoom | Source clickable |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Stopped at t = 0 (startup, after Stop, after endpoint) | 0 | Forrás at origin; no emitted léthullámok. | Visible; updates with AV. | Toggle: play icon, unoutlined. Stop: outlined. | Closed at startup and on Stop; the automatic endpoint preserves its open/closed state. | Free; preserved across Stop and new run. | Yes, all states. |
| Running | Advances from current t to `t = 10` simulation units. | Forrás moves along +x at AV × expansion rate; each new léthullám starts at the current forrás position and stays centered there. | Hidden, including at the initial frame. | Toggle: pause icon, outlined. Stop: unoutlined. | Can be opened; stays at its current screen position except for the resize exception, until closed. Pause and Stop button clicks close it. | Free. | Yes, all states. |
| Paused (pillanatállj) | Frozen at current t. | Forrás and all léthullámok frozen. | Hidden. | Toggle: play icon, outlined. Stop: unoutlined. | Can be opened; stays at its current screen position except for the resize exception, until closed. Resume and Stop button clicks close it. | Free. | Yes, all states. |

At startup AV is 0, the popup is closed and the preview circles are visible at the origin. AV is session-only and is never restored from a previous run of the application.

## Source hit target and cursor

- **Visual point:** solid turquoise `#40E0D0` sphere, 6 physical pixels in diameter at every zoom level and in every state, as in the accepted architecture. The preview circles never enlarge or replace it.
- **Hit target:** invisible 24 × 24 Qt logical-pixel square centered on the point's projected screen center. It moves with the forrás during a run, sits at the origin at t = 0, and is active in stopped, running and paused states, including while the popup is open. It does not scale with zoom.
- **Cursor:** pointing hand (`Qt::PointingHandCursor`) while hovering anywhere inside the 24 × 24 px target in all three states. Outside it, the viewport keeps the default arrow cursor. Popup controls use the pointing hand over buttons and standard slider/field cursors.
- **Click versus orbit:** a primary-button press and release inside the target before reaching `QApplication::startDragDistance()` is a click. Movement reaching the Qt system drag threshold in logical coordinates becomes a camera-orbit drag and cancels the click. The point hit target is not a drag handle for the forrás.
- **Click result:** if the popup is closed, it opens near the point; if the popup is already open, the click leaves it open at its current screen position (REQ-47). A click does not re-anchor or move the popup. Right-click does nothing.
- The 24 × 24 px target is an invisible interaction area only; do not draw a ring or halo around the point to advertise it.

## Preview circles at t = 0

**Visibility:** the preview is visible only in the stopped initial state at t = 0: at startup, after Stop or the `t = 10` reset, and after an AV change while stopped. Hide it immediately when a run starts, even before t advances, and keep it hidden while running or paused, including at t = 0 (REQ-32–REQ-34). It reappears on reset using the retained AV. Closing the popup does not hide it.

**Count:** read at startup from `src/config.toml` as an integer 3–5; use 4 when the file or setting is missing or invalid (REQ-48, REQ-49). Changes take effect at the next application start.

**Appearance:**

- N unfilled 1 px circles in `#40E0D0` at about 65% opacity, arranged as a miniature wave family around the forrás; drawn beneath the opaque point so it stays crisp.
- Use one fixed uniform scale independent of AV for both radii and center offsets; increasing AV never shrinks the circles. The symmetry axis follows the projected +x direction of the current camera view; orbiting while stopped rotates the miniature with the world direction.
- Static while t = 0; no animation. An applied AV replaces the arrangement immediately (REQ-33).
- For equal aging steps `tau_i = i/N`, the miniature uses radius proportional to `tau_i` and shifts each center by `-AV * radius_i` along +x. Apply the same fixed scale to both; never compress AV or independently rescale offsets. The exact AV is readable in the number field.

| AV value | Required arrangement | Read at a glance |
| --- | --- | --- |
| 0 | Circles concentric around the forrás, evenly spaced. | Symmetric form, centered on the origin. |
| 0 < AV < 1 (e.g. 0.5) | Circle centers shift toward −x; forward (+x) edges bunch together and spacing ahead shrinks as AV rises. | Léthullámok denser toward +x; múlttérsűrűség grows. |
| 1 | All circles are tangent to the forrás on their +x side, nested through the point. | The forrás rides the eseményhorizont. |
| AV > 1 (e.g. 7.25) | Circles detach behind the point on −x and fan into a cone; higher values shift the fixed-size centers farther toward −x. | Conical form; exact value shown in the field. |

The companion state board [ux-source-preview-states.svg](ux-source-preview-states.svg) illustrates the four arrangements and all three run states.

## Source-preview popup

**Content:** one compact floating panel titled "Forrás" with a close control, an AV slider, a number field beside it, and 0 / 5 endpoint labels beneath the slider. There is no Apply/OK button: dragging the slider applies live, and Enter commits the number field.

**Layout (256 × 100 px panel, 12 px padding):**

```text
┌──────────────────────────────────────────────┐  #171D2D, 1 px #38425A, r=8
│ Forrás                                  [×]  │  title 12/600; close 24×24 at top-right
│                                              │
│ AV [━━●─────────────────────]   [  0.00   ]  │  row height 28 px
│    0                        5                │  0 / 5 labels, 12 px, centered under ends
└──────────────────────────────────────────────┘
  18      8        134         8       64   px
```

- Panel: fixed 256 × 100 px, `surface-panel`, 1 px `border-panel`, 8 px radius, 12 px padding; no pointer arrow. It matches the control bar's dark panel language.
- Header row: 24 px tall. Title "Forrás" left; close button 24 × 24 px top-right with 10 px × icon, 2 px white stroke, 4 px radius, pointing hand, hover background `rgba(255,255,255,0.10)`. Accessible name "Close".
- Control row: 28 px tall. 18 px "AV" label + 8 px gap + 134 px slider + 8 px gap + 64 × 28 px number field. Slider track 4 px tall, `rgba(255,255,255,0.22)`, filled portion `#40E0D0`, 14 px turquoise handle; range 0–5, step 0.05 (100 intervals). Endpoint labels "0" and "5" in 12 px `text-secondary` beneath the track ends.
- Number field: `surface-field`, 1 px `border-field`, 4 px radius, 13 px right-aligned `text-primary` tabular numerals. Focus shows a 1 px `#40E0D0` border and selects the text for easy replacement. Display uses a dot decimal and trims unnecessary zeros (e.g. `0`, `0.5`, `7.25`).
- Opening the popup does not auto-focus the number field. Clicking the field focuses it.

**Placement and lifetime:**

- Opens 12 px from the 24 × 24 px hit target, preferring above the point (horizontally centered on the point); if there is not enough room above, place below it. Then clamp the whole panel inside the viewport with an 8 px inset on every side. Keep the view's minimum size at least 272 × 264 px so the fixed panel can fit above the source with the inset at the initial position.
- After opening, the panel keeps its screen position. It never follows the forrás, camera motion or zoom. On viewport resize, clamp it inside the 8 px inset; if that position covers the source hit target or the run controls, move it the minimum additional distance needed to leave both accessible. It does not otherwise re-anchor to the point.
- Remains open until: the close control is activated; Escape is pressed; a primary click lands outside both the popup and the 24 × 24 logical-pixel forrás hit target; or a new run starts from the stopped state. Stop, pause and resume button clicks close it as outside clicks. Starting a run also closes it (REQ-24). The automatic `t = 10` reset is not a click and leaves it open if already open. Clicking the forrás while it is open keeps it open and does not move it (REQ-47).
- A click outside closes the popup and is not swallowed: camera orbit remains usable. Clicking inside the panel never closes it. Escape closes the popup regardless of which popup control has focus, discarding any uncommitted number-field text.
- Closing discards uncommitted number-field text. Reopening shows the applied AV in the field and the slider at `min(AV, 5)`.
- Stop while open closes the panel; the forrás jumps to the origin and the t = 0 preview reflects the retained AV. At the automatic `t = 10` reset, an open panel remains fixed while the same simulation reset occurs. Pause and resume button clicks close the panel.

**AV slider:**

- Dragging or clicking the slider applies each new 0.05-step value immediately (REQ-26); the number field updates live to the same value.
- The slider range is always 0–5. When the applied AV is above 5, the slider sits at 5; moving the slider then applies the new 0–5 value immediately.
- For an AV within 0–5 that is not a 0.05 multiple (entered through the number field), the slider handle sits at the nearest 0.05 stop while the number field keeps and shows the exact applied value.

**Number field:**

- Accepts any non-negative decimal number, including values greater than 5 (REQ-28). Pressing Enter applies the entered value immediately (REQ-29).
- On valid Enter: AV becomes the entered value; the field shows the normalized applied value; the slider shows `min(AV, 5)` (snapped to its 0.05 step); recalculation rules below run immediately.
- On invalid Enter (negative, empty, non-numeric, NaN or infinite): the current AV stays unchanged, no recalculation runs, the field immediately restores the current applied AV, and its border shows `#E06C6C` for 600 ms (REQ-30). No error copy is added.
- Editing the field does not change AV until Enter. Leaving the field without Enter (blur) discards the edit and restores the applied AV. Escape closes the popup and discards the edit.
- Several rapid slider moves or Enters apply in order; the final displayed state matches the last applied AV at the unchanged simulation time.

**Immediate and retroactive application:**

- At stopped t = 0: the preview circles update immediately; the forrás stays at the origin and no léthullámok appear (REQ-32, REQ-33).
- While running or paused: the forrás position and all emitted léthullámok are recomputed from t = 0 using the new AV at the current unchanged simulation time, and the display updates immediately (REQ-35–REQ-38). This is a recalculation, not a restart: t does not reset, the run does not stop, pause stays paused, and the preview stays hidden, including at t = 0 (REQ-34, REQ-37).

## Control bar

The control bar remains always visible at the bottom center of the view, 12 px above the bottom edge, above the viewport. It keeps the `toolbar-example.jpg` material and geometry: 92 × 50 px panel in `#171D2D` with 6 px radius, 5 px padding, 2 px gap, and two 40 × 40 px icon buttons (left: Play/Pause toggle; right: Stop). It recenters on resize, never moves with the forrás, and does not overlap the popup by design (the popup sits near the forrás; if they meet, the popup stays above the bar).

**Icons** (white 2 px strokes matching the reference; no filled backgrounds):

- Play: outlined right-pointing triangle, same geometry as the existing Play icon (roughly vertices (14,12), (28,20), (14,28)).
- Pause: two white outlined vertical bars, each about 4 px wide × 16 px tall with a 4 px gap, vertically centered in the 40 px button. Reads as the `❚❚` pause icon in the same line style.
- Stop: outlined 14 × 14 px square centered in the button (existing Stop icon).
- Active-state outline: 2 px white rounded rectangle inset 1 px from the button edge with 4 px corner radius, no fill. Only one item is outlined at a time.

| State | Toggle icon | Outline | Toggle action | Stop action |
| --- | --- | --- | --- | --- |
| Stopped (t = 0) | Play triangle | Around Stop; toggle unoutlined | Starts a new run from the initial state at t = 0: closes the popup, hides the preview, toggle becomes pause and outlined (REQ-03, REQ-24, REQ-46). | Closes the popup; stays stopped, resets to t = 0, forrás at origin, no léthullámok, AV retained, view preserved. |
| Running | Pause bars | Around toggle; Stop unoutlined | Closes the popup; pauses at the current t; forrás and léthullámok freeze; toggle shows play and stays outlined (REQ-40, REQ-42, REQ-43). | Closes the popup; stops and resets to t = 0 as above (REQ-05, REQ-12, REQ-14, REQ-16). |
| Paused (pillanatállj) | Play triangle | Around toggle; Stop unoutlined | Closes the popup; resumes from the frozen t without a reset; toggle shows pause and stays outlined (REQ-41, REQ-45). | Closes the popup; stops and resets to t = 0 as above, including while paused. |

- Accessible names: "Play" when stopped, "Pause" when running, "Resume" when paused, always "Stop" for Stop. Cursor is the pointing hand over both buttons.
- Do not add a third button, a reset-view button, a time readout or a tooltip row in this slice; the bar keeps exactly the two controls (REQ-39).

## State transitions

| Trigger | From | Result |
| --- | --- | --- |
| Application start | — | Stopped at t = 0; AV = 0; forrás at origin; no léthullámok; preview visible (3–5 circles, default 4); popup closed; control bar play/Stop-outlined. |
| Click forrás | Any state | Popup opens near the point (or does not move if already open); no change to t, AV, run state or preview. |
| Slider move / valid Enter | Any state | AV applied immediately; t unchanged; while stopped at t = 0 the preview updates; while running or paused the source and waves recalculate and the preview stays hidden; popup stays open; run/pause state unchanged. |
| Toggle (play) | Stopped | New run starts at t = 0; popup closes; preview hides; forrás begins moving along +x by AV; toggle shows pause and outlined. |
| Toggle (pause) | Running | Popup closes; t freezes at its current value; forrás and léthullámok freeze; preview hidden; toggle shows play and outlined; camera/zoom remain usable. |
| Toggle (resume) | Paused | Popup closes; simulation continues from the frozen t with the current AV; toggle shows pause and outlined; preview stays hidden. |
| Stop | Stopped, running or paused | Popup closes; t = 0; forrás at origin; all léthullámok disappear; AV retained; preview reappears with retained AV; camera and zoom preserved; toggle shows play, outline moves to Stop. |
| `t = 10` simulation units reached | Running | Simulation resets to t = 0, origin, no waves, AV retained, view preserved and preview visible; the popup stays open if open because the endpoint is not a click. Not a final-image hold. |
| Close × / Escape / click outside popup and forrás | Popup open | Popup closes; any uncommitted field text is discarded; all other state unchanged. |
| Viewport resize | Any state | Control bar recenters; popup is clamped inside the 8 px inset and moves only as needed to leave the source hit target and run controls accessible; preview, hit target and scene reproject. |

## Edge cases and failure modes

| Case | Expected UX |
| --- | --- |
| Startup or restart | AV 0; popup closed; preview visible; previous session's AV is not restored. |
| Invalid preview count or missing config | 4 preview circles; independent of frame-handling setting; next start applies changes. |
| Click forrás while popup is open | Popup stays open at its current position; no move, no toggle. |
| Popup open near view edge / view resized | Fully inside the view with 8 px inset; the source hit target and run controls stay accessible after resizing, with minimum additional movement. |
| Popup open while forrás moves or camera orbits | Popup stays at its current fixed screen position, except for the resize exception above; source may pass behind it; clicking the visible forrás still keeps the popup in place. |
| 7.25 entered in number field | Enter applies AV = 7.25; field shows `7.25`; slider sits at 5; preview (at t = 0) shows cone character. |
| Slider dragged after AV > 5 | New 0–5 value in 0.05 steps applies live; field updates; AV no longer > 5. |
| Negative, empty or non-numeric field entry + Enter | Current AV unchanged; field restores current AV; 600 ms `#E06C6C` border; no recalculation. |
| Field edited but not confirmed | Blur restores applied AV; Escape closes popup and discards edit; only Enter applies. |
| AV changed rapidly | Every step applies; final state matches last applied AV at unchanged t. |
| AV changed while running | Source and waves recomputed from t = 0 at the current t; run keeps advancing from that t; preview stays hidden; t does not reset. |
| AV changed while paused | Same recalculation at frozen t; simulation stays paused; resume continues from frozen t with new AV; preview stays hidden. |
| Pause near `t = 10` | t freezes; resuming continues to `t = 10` simulation units; reaching it triggers the reset (origin, no waves, AV retained, preview visible). |
| Stop while paused or while popup is open | Reset as Stop; popup closes; preview becomes visible with retained AV. |
| Endpoint while popup is open | Reset to t = 0; popup stays open; preview shows retained AV; AV retained. |
| Popup open, then new run starts | Popup closes; preview hides; run starts at t = 0 with current AV. |
| Pause/resume with popup open | The button click closes the popup; preview stays hidden throughout. |
| Orbit drag starts on forrás | Movement reaching Qt's system drag threshold orbits the camera and does not open a popup; release within the target below the threshold is a click. |
| Both frame-handling modes | Pause freezes simulation time in both; the endpoint remains `t = 10` simulation units, with identical geometry proportions and reset/preview behavior regardless of elapsed real time. |
| Projection and emanation | Check the t = 0 wave's radius against t from its own center, including radius 10 at the endpoint boundary; at AV 1 source and horizon coincide across zoom, orbit and device pixel ratios. |
| Run started or paused at t = 0 | The preview hides immediately on start and remains hidden while running or paused, including after an AV change. |

## Requirement traceability

| PRD requirements / invariants | UX sections covering them |
| --- | --- |
| REQ-01–REQ-03 (default 0, no persistence, non-negative AV) | State model, Edge cases, Number field. |
| REQ-04–REQ-11 (origin at t = 0, +x motion, emission position/fixed centers, forms at 0, 0.5, 1, > 1) | State model, Preview circles, State transitions. |
| REQ-12–REQ-16 (Stop/`t = 10` reset, AV retained, view preserved) | State transitions, Control bar, Edge cases. |
| REQ-17–REQ-24, REQ-47, REQ-51–REQ-53 (clickability, popup open/close/lifetime/position/edge clamp) | Source hit target, Source-preview popup placement and lifetime; the later epic Notes decision supersedes old PRD/architecture wording on Stop/pause/resume. |
| REQ-25–REQ-31, REQ-33 (slider, immediate apply, number field, Enter, invalid, display sync, t = 0 update) | Source-preview popup controls, Edge cases. |
| REQ-32–REQ-34, REQ-48–REQ-50 (preview at t = 0, hidden after start, count/config, wave-family arrangement) | Preview circles at t = 0. |
| REQ-35–REQ-38 (retroactive recalculation, unchanged t, running and paused) | Source-preview popup, State transitions, Edge cases. |
| REQ-39–REQ-46 (control bar contents, icons, pause/resume/start semantics, camera while paused) | Control bar, State model, State transitions. |
| Amended INV-2, INV-3, INV-4, INV-5 | Supersessions and alignment, Control bar, State transitions, Edge cases. |

## UX decisions and references

The following details are UX decisions that fill gaps without changing the settled requirements:

- 24 × 24 logical-pixel hit target and pointing-hand cursor over the forrás; the click/drag threshold is Qt's system setting.
- Popup fixed 256 × 100 px, placement above/below with 12 px gap and 8 px viewport inset; 8 px minimum view inset and 272 × 264 px minimum view.
- Control-bar outline rule: outline on the toggle for an active session (running or paused), on Stop only when stopped; pause icon while running, play icon when stopped or paused.
- Preview styling (1 px, 65% opacity, axis along projected +x), with a fixed uniformly scaled wave-family model that preserves proportions independent of AV.
- Number-field focus/select, blur discards uncommitted edit, and 600 ms invalid border feedback.
- Accessible names for the two control-bar buttons and the popup close button.

Companion visual: [ux-source-preview-states.svg](ux-source-preview-states.svg) — state board showing stopped/running/paused views, hit target, popup anatomy and the four preview arrangements.

Sources referenced in this companion:

- [Source-preview epic PRD](prd-epic-source-preview/prd-epic-source-preview.md)
- [Source-preview epic ticket and author decisions](tickets/epic-source-preview/epic-source-preview.md#notes) and [accepted architecture](arch-epic-source-preview/arch-epic-source-preview.md)
- [Glossary](glossary.md) and [initiative ticket](initiative-chaos-simulation.md)
- [Brief](../../../brief-chaos-simulation/brief-chaos-simulation.md)
- [Point-emission epic](tickets/epic-point-emission/epic-point-emission.md) and [PRD](tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md)
- [Run-control epic](tickets/epic-run-control/epic-run-control.md), [PRD](tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md) and [toolbar reference](tickets/epic-run-control/toolbar-example.jpg)

**Remaining handoff to Sofia:** Older simulation-second wording in the initiative, ticket and architecture needs reconciliation with the `t = 10` simulation-unit decision.

**Remaining PRD and architecture handoff:** Align the older popup-lifetime wording with the later epic Notes decision: Stop, pause and resume button clicks close the popup as outside clicks; the automatic `t = 10` endpoint alone does not close it.



