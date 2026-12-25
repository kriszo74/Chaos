---
title: "Forrás-előnézet — UX companion"
type: ux-companion
status: final
version: 1.1.3
created: "2026-12-24"
updated: "2026-12-25"
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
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
- [State model](#state-model) — stopped, running, paused and held at a glance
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
- the stopped, running, paused (pillanatállj) and held `t = 10` endpoint states.

Out of scope, matching the PRD: AV presets and persistence, multiple points, pulsation and rotation, light control, changing or resetting the `t = 10` endpoint, future acceleration or slowdown, the full UI shell, log viewer and settings. Direct viewer movement of the forrás apart from AV remains excluded.

**Time and geometry:** `t` is measured in simulation time units; emanáció (emanation), the expansion of léthullámok, is the fundamental measure. The wave emitted at `t = 0` has radius `t` simulation distance units from its own emission center, including radius 10 at the `t = 10` boundary, regardless of AV or elapsed real time. By default the endpoint corresponds to 10 seconds of real time; performance problems may extend that time, and future acceleration or slowdown may change it. Preserve geometric proportions across timing modes: positions and radii share one projection and scale, and at AV 1 the source and horizon remain coincident. At `t = 10` the run enters a held endpoint state: simulation time, the forrás and all emitted léthullámok stay frozen at their `t = 10` positions, centers and radii until Stop or a new run.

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
| `epic-run-control` REQ-17 | Stopped indicator: outline around Stop. | REQ-41 play icon on the toggle when stopped, paused or held at the endpoint. | Stop keeps the outline whenever no active run session is in progress (stopped at t = 0 or held at t = 10); the toggle is outlined while an active session is running or paused. |
| `epic-run-control` REQ-04 | Pressing Play during a run continues unchanged. | REQ-42 toggle during a run pauses at the current simulation time. | Pressing the pause icon freezes time instead of being a no-op. |
| `epic-run-control` non-goal | Pausing or changing run length. | Pause is in scope (REQ-42–REQ-45); the endpoint remains `t = 10` simulation time units (INV-4). | Four simulation states exist; the endpoint remains fixed and is held. |
| `epic-run-control` REQ-07/08 and final-image wording | Keep the final image visible at the endpoint. | REQ-13/REQ-15: at `t = 10` stop and hold at `t = 10` with the forrás and all emitted léthullámok frozen at their `t = 10` positions, centers and radii; AV and view retained; preview hidden. The supersession of final-frame retention is withdrawn. | The endpoint remains inspectable at `t = 10` instead of resetting to the t = 0 preview; the popup stays open if already open, and Stop is the reset to t = 0. |

The existing emission interval, expansion rate, shell appearance and lighting, viewport surface behavior, frame-handling modes, camera/zoom controls and fixed light remain applicable. `INV-4` fixes the endpoint at `t = 10` simulation time units and holds it there until Stop or a new run; `INV-5` (camera and zoom controllable) continues and applies to the held endpoint.

**Popup lifetime alignment:** The later decision in the [epic Notes](tickets/epic-source-preview/epic-source-preview.md#notes) supersedes the older wording that keeps the popup open on Stop, pause and resume. The revised PRD v1.2, epic ticket and accepted architecture v1.1.2 now record the same lifetime rule: Stop, pause and resume control clicks close the popup as outside clicks, while the automatic `t = 10` endpoint hold alone does not close it. This UX companion does not modify those sources.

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

There are four states: stopped at t = 0, running, paused (pillanatállj), and held at the `t = 10` endpoint. The control bar's outline encodes whether an active run session is in progress: outline on the Play/Pause toggle while running or paused; outline on Stop when no active session is in progress (stopped at t = 0 or held at t = 10). The toggle icon distinguishes the running pause bars from the play triangle shown when stopped, paused or held. At the held endpoint the toggle's accessible name is "Play", not "Resume", because activating it starts a new run from t = 0 rather than continuing from t = 10.

| State | Simulation time | Forrás and léthullámok | Preview circles | Control bar | Popup | Camera / zoom | Source clickable |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Stopped at t = 0 (startup, after Stop) | 0 | Forrás at origin; no emitted léthullámok. | Visible; updates with AV. | Toggle: play icon, unoutlined; accessible name "Play". Stop: outlined; accessible name "Stop". | Can be opened near the forrás at t = 0; closed at startup and after Stop; stays fixed except for resize. | Free; preserved across Stop and new run. | Yes, all states. |
| Running | Advances from current t to `t = 10` simulation units. | Forrás moves along +x at AV × expansion rate; each new léthullám starts at the current forrás position and stays centered there. | Hidden, including at the initial frame. | Toggle: pause icon, outlined; accessible name "Pause". Stop: unoutlined; "Stop". | Can be opened; stays at its current screen position except for the resize exception, until closed. Pause and Stop button clicks close it. | Free. | Yes, all states. |
| Paused (pillanatállj) | Frozen at current t. | Forrás and all léthullámok frozen. | Hidden. | Toggle: play icon, outlined; accessible name "Resume". Stop: unoutlined; "Stop". | Can be opened; stays at its current screen position except for the resize exception, until closed. Resume and Stop button clicks close it. | Free. | Yes, all states. |
| Held at t = 10 endpoint | Fixed at 10; does not advance and does not reset to 0. | Forrás frozen at its `t = 10` position; every emitted léthullám frozen at its emission center with its `t = 10` radius (the wave emitted at `t = 0` has radius 10). | Hidden, including after AV changes; reappears only after Stop. | Toggle: play icon, unoutlined; accessible name "Play" (starts a new run from t = 0). Stop: outlined; "Stop" (resets to t = 0). | Open popup stays open at its current screen position (endpoint hold is not a click); if closed, clicking the frozen forrás opens near its t = 10 position. AV controls remain active and recalculate at unchanged t = 10. | Free; camera and zoom work while held and stay preserved. | Yes, all states. |

At startup AV is 0, the popup is closed and the preview circles are visible at the origin. AV is session-only and is never restored from a previous run of the application. At the held endpoint, AV remains retained and editable; accepted AV changes recompute the frozen display at `t = 10` without resuming time.

## Source hit target and cursor

- **Visual point:** solid turquoise `#40E0D0` sphere, 6 physical pixels in diameter at every zoom level and in every state, as in the accepted architecture. The preview circles never enlarge or replace it.
- **Hit target:** invisible 24 × 24 Qt logical-pixel square centered on the point's projected screen center. It moves with the forrás during a run, sits at the origin at t = 0, and at the held endpoint stays centered on the frozen forrás at its `t = 10` projection (following any AV recalculation, camera orbit or zoom). It is active in stopped, running, paused and held states, including while the popup is open. It does not scale with zoom.
- **Cursor:** pointing hand (`Qt::PointingHandCursor`) while hovering anywhere inside the 24 × 24 px target in all four states. Outside it, the viewport keeps the default arrow cursor. Popup controls use the pointing hand over buttons and standard slider/field cursors.
- **Click versus orbit:** a primary-button press and release inside the target before reaching `QApplication::startDragDistance()` is a click. Movement reaching the Qt system drag threshold in logical coordinates becomes a camera-orbit drag and cancels the click. The point hit target is not a drag handle for the forrás; orbiting works at the held endpoint too.
- **Click result:** if the popup is closed, it opens near the point (at the held endpoint, near the frozen `t = 10` point); if the popup is already open, the click leaves it open at its current screen position (REQ-47). A click does not re-anchor or move the popup. Right-click does nothing.
- The 24 × 24 px target is an invisible interaction area only; do not draw a ring or halo around the point to advertise it.

## Preview circles at t = 0

**Visibility:** the preview is visible only in the stopped initial state at t = 0: at startup, after Stop, and after an AV change while stopped. Hide it immediately when a run starts, even before t advances, and keep it hidden while running, paused, or held at the `t = 10` endpoint, including at t = 0 during a run or pause and during AV changes at the held endpoint (REQ-32–REQ-34). It reappears only when Stop returns the simulation to t = 0, using the retained AV; the endpoint hold never shows it. Closing the popup does not hide it.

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

The companion state board [ux-source-preview-states.svg](ux-source-preview-states.svg) illustrates the four arrangements and all four run states.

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

- Opens 12 px from the 24 × 24 px hit target, preferring above the point (horizontally centered on the point); if there is not enough room above, place below it. Then clamp the whole panel inside the viewport with an 8 px inset on every side. Keep the view's minimum size at least 272 × 264 px so the fixed panel can fit above the source with the inset at the initial position. At the held endpoint, a first open uses the frozen `t = 10` point position; an already-open panel does not re-anchor to it.
- After opening, the panel keeps its screen position. It never follows the forrás, camera motion or zoom, including when AV recalculation moves the forrás at the held endpoint. On viewport resize, clamp it inside the 8 px inset; if that position covers the source hit target or the run controls, move it the minimum additional distance needed to leave both accessible. If no position can leave both clear at the minimum view size, keep the run controls unobstructed and allow the source hit target to pass behind the popup so the controls stay clickable. It does not otherwise re-anchor to the point.
- Remains open until: the close control is activated; Escape is pressed; a primary click lands outside both the popup and the 24 × 24 logical-pixel forrás hit target; or a new run starts from the stopped state or held endpoint. Stop, pause and resume button clicks close it as outside clicks. Starting a run also closes it (REQ-24). The automatic `t = 10` endpoint hold is not a click and leaves it open if already open, at its current screen position (REQ-22). Clicking the forrás while it is open keeps it open and does not move it (REQ-47).
- A click outside closes the popup and is not swallowed: camera orbit remains usable. Clicking inside the panel never closes it. Escape closes the popup regardless of which popup control has focus, discarding any uncommitted number-field text.
- Closing discards uncommitted number-field text. Reopening shows the applied AV in the field and the slider at `min(AV, 5)`.
- Stop while open closes the panel; the forrás jumps to the origin and the t = 0 preview reflects the retained AV. At the automatic `t = 10` endpoint, the simulation stops and holds at `t = 10` with the frozen forrás and léthullámok; an open panel remains open and fixed at its current screen position, the preview stays hidden, and AV controls remain active. Pause, resume and Stop button clicks close the panel; activating the toggle at the held endpoint (a new run from t = 0) also closes it.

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
- While held at the `t = 10` endpoint: recalculation is allowed. The forrás position and all emitted léthullámok are recomputed from t = 0 with the new AV at unchanged `t = 10`, and the display updates immediately; simulation time stays 10, the phase stays held and does not resume, and the preview stays hidden (REQ-13, REQ-34–REQ-38). The popup and source hit target do not change their rules: the popup stays fixed, while the hit target follows the recomputed forrás projection.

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
| Held at t = 10 endpoint | Play triangle | Around Stop; toggle unoutlined | Starts a new run from the initial state at t = 0 with the retained AV and view: closes the popup, clears the frozen held display, preview stays hidden, forrás starts at the origin and moves along +x, toggle becomes pause and outlined (REQ-24, REQ-34, REQ-41, REQ-46). | Closes the popup; resets to the initial state at t = 0: forrás at origin, no léthullámok, AV retained, view preserved, preview visible with retained AV; toggle shows play, outline stays on Stop (REQ-12, REQ-14, REQ-16, REQ-32). |

- Accessible names: "Play" when stopped at t = 0 or held at the `t = 10` endpoint, "Pause" when running, "Resume" when paused, always "Stop" for Stop. At the held endpoint the toggle is "Play", not "Resume", because it starts a new run from t = 0. Cursor is the pointing hand over both buttons.
- Do not add a third button, a reset-view button, a time readout or a tooltip row in this slice; the bar keeps exactly the two controls (REQ-39).

## State transitions

| Trigger | From | Result |
| --- | --- | --- |
| Application start | — | Stopped at t = 0; AV = 0; forrás at origin; no léthullámok; preview visible (3–5 circles, default 4); popup closed; control bar play/Stop-outlined. |
| Click forrás | Any state | Popup opens near the point (or does not move if already open); no change to t, AV, state or preview. At the held endpoint, a closed popup opens near the frozen `t = 10` point. |
| Slider move / valid Enter | Any state | AV applied immediately; t unchanged; while stopped at t = 0 the preview updates; while running, paused or held the source and waves recalculate at the current t and the preview stays hidden; at the held endpoint t stays 10 and the state stays held; popup stays open; run/pause/held state unchanged. |
| Toggle (play) | Stopped | New run starts at t = 0; popup closes; preview hides; forrás begins moving along +x by AV; toggle shows pause and outlined. |
| Toggle (pause) | Running | Popup closes; t freezes at its current value; forrás and léthullámok freeze; preview hidden; toggle shows play and outlined; camera/zoom remain usable. |
| Toggle (resume) | Paused | Popup closes; simulation continues from the frozen t with the current AV; toggle shows pause and outlined; preview stays hidden. |
| Toggle (play/new run) | Held at t = 10 endpoint | New run starts from the initial state at t = 0 with retained AV and view; popup closes; preview stays hidden; forrás resets to the origin and begins moving along +x; toggle becomes pause and outlined; accessible name becomes "Pause" (REQ-24, REQ-34, REQ-41, REQ-46). |
| Stop | Stopped, running, paused or held | Popup closes; t = 0; forrás at origin; all léthullámok disappear; AV retained; preview reappears with retained AV; camera and zoom preserved; toggle shows play, outline moves to/remains on Stop (REQ-12, REQ-14, REQ-16). |
| `t = 10` simulation units reached | Running | Simulation stops and holds at t = 10: forrás and every emitted léthullám freeze at their `t = 10` positions, centers and radii; AV, camera and zoom retained; popup stays open at its current fixed screen position if open (the hold is not a click and does not re-anchor); preview stays hidden; toggle shows play icon, accessible name "Play", unoutlined; Stop outlined; source remains clickable and camera/zoom usable (REQ-13, REQ-15, REQ-16, REQ-22, REQ-32, REQ-34). |
| Close × / Escape / click outside popup and forrás | Popup open | Popup closes; any uncommitted field text is discarded; all other state unchanged, including a held endpoint. |
| Viewport resize | Any state | Control bar recenters; popup is clamped inside the 8 px inset and moves only as needed to leave the source hit target and run controls accessible; if both cannot stay clear at the minimum size, the run controls stay unobstructed and the source may pass behind the popup; preview, hit target and scene reproject, including the frozen held scene. |

## Edge cases and failure modes

| Case | Expected UX |
| --- | --- |
| Startup or restart | AV 0; popup closed; preview visible; previous session's AV is not restored. |
| Invalid preview count or missing config | 4 preview circles; independent of frame-handling setting; next start applies changes. |
| Click forrás while popup is open | Popup stays open at its current position; no move, no toggle, in every state including the held endpoint. |
| Popup open near view edge / view resized | Fully inside the view with 8 px inset; the source hit target and run controls stay accessible after resizing, with minimum additional movement. If both cannot stay clear at the minimum view size, keep the run controls unobstructed and allow the source to pass behind the popup. |
| Popup open while forrás moves, camera orbits, or held at endpoint | Popup stays at its current fixed screen position, except for the resize exception above; source may pass behind it; at the held endpoint it does not re-anchor to the frozen forrás or follow an AV recalculation; clicking the visible forrás still keeps the popup in place. |
| 7.25 entered in number field | Enter applies AV = 7.25; field shows `7.25`; slider sits at 5; preview (at t = 0) shows cone character. |
| Slider dragged after AV > 5 | New 0–5 value in 0.05 steps applies live; field updates; AV no longer > 5. |
| Negative, empty or non-numeric field entry + Enter | Current AV unchanged; field restores current AV; 600 ms `#E06C6C` border; no recalculation. |
| Field edited but not confirmed | Blur restores applied AV; Escape closes popup and discards edit; only Enter applies. |
| AV changed rapidly | Every step applies; final state matches last applied AV at unchanged t. |
| AV changed while running | Source and waves recomputed from t = 0 at the current t; run keeps advancing from that t; preview stays hidden; t does not reset. |
| AV changed while paused | Same recalculation at frozen t; simulation stays paused; resume continues from frozen t with new AV; preview stays hidden. |
| AV changed while held at `t = 10` endpoint | Recalculation is allowed: source and all waves recomputed from t = 0 at unchanged t = 10; display updates immediately; simulation time stays 10 and the state stays held without resuming; preview stays hidden; popup stays fixed. |
| Pause near `t = 10` | t freezes; resuming continues to `t = 10` simulation units; reaching it stops and holds at `t = 10` (frozen source and waves, AV and view retained, preview hidden, no reset to 0). |
| Stop while paused or while popup is open | Reset as Stop; popup closes; preview becomes visible with retained AV. |
| Endpoint reached while popup is open | Stops and holds at `t = 10`; source and waves frozen at their `t = 10` positions, centers and radii; popup stays open at its current fixed screen position; preview stays hidden; AV and view retained. |
| Endpoint reached while popup is closed | Stops and holds at `t = 10`; popup stays closed; clicking the frozen forrás opens it near the point's `t = 10` position. |
| Held endpoint with popup open or opened | Frozen forrás remains clickable; AV slider and number field stay active and recalculate at unchanged `t = 10`; popup keeps its screen position; preview stays hidden; held state lasts until Stop or a new run. |
| Play/Pause toggle at held endpoint | Toggle shows play icon with accessible name "Play", unoutlined; Stop outlined. Activating it starts a new run from `t = 0` with retained AV and view, closes the popup, hides the preview, and moves the forrás from the origin along +x. |
| Stop while held at `t = 10` endpoint | Popup closes; returns to initial state at `t = 0`: forrás at origin, no waves, AV retained, camera and zoom preserved, preview visible with retained AV, outline stays on Stop. |
| Popup open, then new run starts | Popup closes; preview hides; run starts at t = 0 with current AV; applies from stopped or held endpoint. |
| Pause/resume with popup open | The button click closes the popup; preview stays hidden throughout. |
| Orbit drag starts on forrás | Movement reaching Qt's system drag threshold orbits the camera and does not open a popup; release within the target below the threshold is a click; same at the held endpoint. |
| Camera and zoom while held | Orbit and zoom reproject the frozen `t = 10` scene while time stays 10 and the state stays held; the source hit target stays clickable and fixed in physical screen pixels; popup stays fixed except for resize. |
| Both frame-handling modes | Pause freezes simulation time in both; the endpoint remains `t = 10` simulation units, displays and holds the exact `t = 10` state even if frame dropping would skip the final frame, with identical geometry proportions regardless of elapsed real time. |
| Projection and emanation | Check the t = 0 wave's radius against t from its own center, including radius 10 at the held `t = 10` boundary; at AV 1 source and horizon coincide across zoom, orbit and device pixel ratios. |
| Run started, paused or held | The preview hides immediately on start and remains hidden while running, paused or held at `t = 10`, including after an AV change; only Stop returning to t = 0 restores it. |

## Requirement traceability

| PRD requirements / invariants | UX sections covering them |
| --- | --- |
| REQ-01–REQ-03 (default 0, no persistence, non-negative AV) | State model, Edge cases, Number field. |
| REQ-04–REQ-11 (origin at t = 0, +x motion, emission position/fixed centers, forms at 0, 0.5, 1, > 1) | State model, Preview circles, State transitions. |
| REQ-12–REQ-16 (Stop reset from any phase, held `t = 10` endpoint, AV retained, view preserved) | State model, Control bar, State transitions, Edge cases. |
| REQ-17–REQ-24, REQ-47, REQ-51–REQ-53 (clickability while stopped/held/running/paused, popup open/close/lifetime/position/edge clamp) | Source hit target, Source-preview popup placement and lifetime, State transitions. |
| REQ-25–REQ-31, REQ-33 (slider, immediate apply, number field, Enter, invalid, display sync, t = 0 update) | Source-preview popup controls, Edge cases. |
| REQ-32–REQ-34, REQ-48–REQ-50 (preview at t = 0, hidden after start and while held, count/config, wave-family arrangement) | Preview circles at t = 0, State model, Edge cases. |
| REQ-35–REQ-38 (retroactive recalculation, unchanged t, running, paused and held endpoint) | Source-preview popup, State model, State transitions, Edge cases. |
| REQ-39–REQ-46 (control bar contents, icons, pause/resume/start from held, camera while paused or held) | Control bar, State model, State transitions, Edge cases. |
| Amended INV-2, INV-3, INV-4 (held endpoint), INV-5 (camera while held) | Supersessions and alignment, Control bar, State transitions, Edge cases. |

## UX decisions and references

The following details are UX decisions that fill gaps without changing the settled requirements:

- 24 × 24 logical-pixel hit target and pointing-hand cursor over the forrás; the click/drag threshold is Qt's system setting.
- Popup fixed 256 × 100 px, placement above/below with 12 px gap and 8 px viewport inset; 8 px minimum view inset and 272 × 264 px minimum view.
- Control-bar outline rule: outline on the toggle for an active session (running or paused), on Stop when no active session is in progress (stopped at t = 0 or held at t = 10); pause icon while running, play icon when stopped, paused or held.
- Held-endpoint control rule: toggle shows the play icon but is unoutlined with accessible name "Play"; activating it starts a new run from t = 0 rather than resuming. Stop is outlined and resets to t = 0. This keeps the held endpoint visually distinct from paused (play icon on outlined toggle, "Resume"). Resolved by OQ-3 on 2026-12-25.
- Held-endpoint AV rule: slider and number field remain active and recalculate the display at unchanged t = 10 while the state stays held; preview stays hidden and the popup keeps its position. Resolved by OQ-4 on 2026-12-25.
- Minimum-size clamp fallback: when the source hit target and run controls cannot both stay clear of the fixed popup at the 272 × 264 minimum view size, keep the run controls unobstructed and let the source pass behind the popup; controls must stay clickable. If the product prefers the source over the controls, flip this priority. Resolved by the 4.2 clamp ruling on 2026-12-25.
- Preview styling (1 px, 65% opacity, axis along projected +x), with a fixed uniformly scaled wave-family model that preserves proportions independent of AV.
- Number-field focus/select, blur discards uncommitted edit, and 600 ms invalid border feedback.
- Accessible names for the two control-bar buttons and the popup close button.

Companion visual: [ux-source-preview-states.svg](ux-source-preview-states.svg) — state board showing stopped/running/paused/held views, hit target, popup anatomy and the four preview arrangements.

Sources referenced in this companion:

- [Source-preview epic PRD](prd-epic-source-preview/prd-epic-source-preview.md)
- [Source-preview epic ticket and author decisions](tickets/epic-source-preview/epic-source-preview.md#notes) and [accepted architecture](arch-epic-source-preview/arch-epic-source-preview.md)
- [Glossary](glossary.md) and [initiative ticket](initiative-chaos-simulation.md)
- [Brief](../../../brief-chaos-simulation/brief-chaos-simulation.md)
- [Point-emission epic](tickets/epic-point-emission/epic-point-emission.md) and [PRD](tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md)
- [Run-control epic](tickets/epic-run-control/epic-run-control.md), [PRD](tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md) and [toolbar reference](tickets/epic-run-control/toolbar-example.jpg)

**Alignment status (2026-12-25):** The initiative, source-preview epic ticket, PRD v1.2.1, accepted architecture v1.1.2 and follow-up story 4.4 all record the revised held `t = 10` endpoint and agree with this UX companion. Stories 4.2 and 4.3 remain built historical records under the epic's 2026-12-25 decision and are not realigned.

**Resolved held-endpoint decisions:** The PRD resolved OQ-3 and OQ-4 on 2026-12-25, confirming this companion's held-endpoint behavior: the Play/Pause toggle starts a new run from `t = 0` with the retained AV and view (closing the popup and hiding the preview), and AV changes are accepted and recompute the forrás and waves at unchanged `t = 10` without resuming time while the preview stays hidden.



