---
title: "Forrás-előnézet — technical architecture"
template: arch-epic
label: "Epic Technical Design"
version: 1.1.2
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
status: final
created: "2026-12-24"
updated: "2026-12-25"
parent: "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md"
sources:
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-source-preview/epic-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md"
  - "_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md"
  - "src/emission.h"
  - "src/emission.cpp"
  - "src/space-view.h"
  - "src/space-view.cpp"
  - "src/run-controls.cpp"
  - "src/config.toml"
---

# Forrás-előnézet — technical architecture

Status: accepted by the author on 2026-12-24 and revised on 2026-12-25 for the
held `t = 10` endpoint, aligning with PRD v1.2 (final) and UX companion
v1.1.1. The PRD resolved OQ-3 and OQ-4 on 2026-12-25: at the held endpoint the
toggle starts a new run from `t = 0` with retained AV and view, closes the
popup, and hides the preview, while accepted AV changes recompute the source
and waves at unchanged `t = 10` without resuming and keep the preview hidden.
This note adds the technical seam contracts for the
[source-preview PRD](../prd-epic-source-preview/prd-epic-source-preview.md)
and [UX companion](../ux-source-preview.md). It changes no finished plan,
ticket, or PRD. Reaching `t = 10` simulation time units stops and holds the
run at `t = 10` with the jelenpont and emitted léthullámok frozen there; it
does not reset to `t = 0`. The later popup-lifetime decision in the [epic
Notes](../tickets/epic-source-preview/epic-source-preview.md#notes) supersedes
the PRD's older wording that the popup remains open across Stop, pause, and
resume; the [UX companion](../ux-source-preview.md) reflects that decision.

## Context and inherited spine

This epic turns the driving requirements of the
[source-preview PRD](../prd-epic-source-preview/prd-epic-source-preview.md)
into one moving jelenpont (current point, also called the forrás), a session
AV, a clickable source popup with a t = 0 preview, pause plus retroactive
recalculation, and a held `t = 10` endpoint. It inherits distance-as-delay
(`INV-3`), fixed run length (`INV-4`), viewer control (`INV-5`), and the
amended moving-first-point rule (`INV-2`). The PRD supersedes the fixed-origin
clauses of the point-emission and run-control histories and their indicator
semantics; the earlier supersession of run-control final-frame retention is
withdrawn because the held endpoint keeps the exact `t = 10` frame visible.
Those historical artifacts stay read-only.

No parent architecture spine exists. This note sets the compact model and the
`AD-1`–`AD-6` contracts below so the three story slices cannot invent
incompatible coordinates, clocks, AV state, held-endpoint behavior, or popup
behavior.

## Codebase grounding

- `src/emission.h` and `src/emission.cpp` hold `simulationGeometry(frame, av)`
  with radii in simulation world units, `FrameSchedule` with the Drop and
  Slowdown policies, and `EmissionClock` owning `RunPhase { Stopped, Running,
  Paused }`, accumulated running elapsed, and `phaseChanged`. Reaching
  `finalFrame = 600` currently calls the same `reset()` path as Stop and lands
  in `Stopped` at frame 0; there is no `Held` phase and the final frame is not
  displayed. `readFrameHandling` and `readPreviewCount` validate independent
  configuration keys.
- `src/space-view.h` and `src/space-view.cpp` host the source popup and AV
  controls, project the moving source and displaced waves with one
  `60 * 2^log2Zoom / devicePixelRatio` logical world scale, render every
  positive-radius wave at its own center, draw the preview only while
  `Stopped` at frame 0, and arbitrate source click versus orbit drag using
  Qt's drag threshold. `SpaceView::setPhase` currently closes the popup on
  every transition away from `Stopped`, which would close an open popup on an
  automatic `Running -> Held` transition; the repaired lifecycle distinguishes
  that automatic hold from control clicks and new runs.
- `src/run-controls.cpp` binds the Play/Pause toggle and separate Stop,
  deriving icon, outline, and accessible name from `RunPhase`. `RunPhase` has
  no `Held` state yet, so stopped and held currently share the same play
  icon/name/outline even though activating the toggle at held must start a new
  run and Stop must carry the outline.
- `src/config.toml` carries independent `frame_handling` and `preview_count`
  keys; parsing validates each with its own fallback.

## Story seam contracts

### Simulation geometry

Use one pure derivation from `(frame, av)` instead of accumulating wave state.
Emanation is the fundamental measure of simulation time: `t` is measured in
simulation time units, with 60 frames per unit. One simulation distance unit is
one simulation-space world unit, and a wave expands by one distance unit per
simulation time unit. Then:

- `t = frame / 60` simulation time units and the source position is
  `P(t) = (av * t, 0, 0)`.
- During an active run at `0 <= frame < 600`, emission indices are
  `e = 0 .. floor(frame / 60)`; waves with radius `> 0` have fixed centers
  `C_e = (av * e, 0, 0)` and radii `R_e = t - e`. The wave emitted at
  `t = 10` has radius 0 and is not rendered.
- The wave emitted at `t = 0` has radius `t` simulation distance units from
  its own emission center: at `t = 10` its radius is 10, independent of AV
  and elapsed real time.
- The stopped initial state at frame 0 has the source at the origin and no
  emitted waves. Only startup and Stop produce that state. The preview circles
  are a separate render-only overlay, never entries in the wave list.
- At the held `t = 10` endpoint (`frame = 600`, phase `Held`), the source is at
  `P(10) = (10 * av, 0, 0)` and the ten positive-radius waves `e = 0 .. 9` are
  frozen at centers `C_e = (av * e, 0, 0)` and radii `R_e = 10 - e` (10 down to
  1). The `e = 0` wave stays centered at the origin with radius 10. The held
  endpoint is not the stopped frame-0 state and does not reset to it.
- AV never changes `R_e`; it moves the source and every recomputed emission
  center from `t = 0`. At `AV = 0` all centers stay at the origin; at
  `AV = 0.5` centers compress toward `+x`; at `AV = 1` the source and the event
  horizon advance together; above 1 the centers outrun the expansion. This
  recomputation also applies while `Held`, at unchanged frame 600 / `t = 10`.

**Pixel convention:** retain the current shell's initial size where
possible: at device pixel ratio `d`, use `S = 60 * 2^log2Zoom` physical pixels
per world unit, or `S / d` Qt logical pixels per world unit. The number 60 is
an implementation baseline, not an independent requirement. Apply this one
scale to both positions and radii. Project into logical widget coordinates for
mouse hit tests, popup placement, and widget painting; convert to physical
pixels only at a physical-pixel rendering boundary, using the current `d`
exactly once. Keep intermediate coordinates fractional until rasterization.
For example, the logical radius is `R_e * S / d` and the logical projected
center comes from the same world-to-view transform and `S / d`. The point's
existing six-physical-pixel diameter is independent of the world scale.
Recompute the mapping when the device pixel ratio, viewport, or zoom changes.
This convention preserves the current physical shell size, not necessarily
its logical-pixel size, on a high-density display.

At AV 1 the source and the oldest wave's forward edge coincide in world space;
the same projection keeps them coincident on screen at any zoom and device
pixel ratio. The scene light remains fixed in world space. Compute each wave's
diffuse light direction from its own center toward that light and transform it
to view space; a cached shading image is reusable only when its lighting inputs
match. Preserve the existing diffuse appearance without specular highlights
or artificial rim lighting.

For the bounded run, render every emitted wave with positive radius at its own
projected center. At the held `t = 10` endpoint, render the source at its
projected `P(10)` position and all ten positive-radius waves `e = 0 .. 9` with
their `t = 10` centers and radii, including after AV changes there. Do not
apply the current optimization that assumes concentric shells and discards
inner layers after outer layers cover them. At one emission per simulation time
unit, at most ten positive-radius waves exist at any time, and exactly ten
exist at the held endpoint. Keep projected surfaces visible when their outlines
leave the viewport. Consider a new optimization only if a measured performance
problem warrants one, and verify that it preserves the image.

### Run state and frame clock

`EmissionClock` becomes the single owner of
`RunPhase { Stopped, Running, Paused, Held }`, frame, accumulated running
elapsed, and the run transition signals. `Stopped` is the initial state at
frame 0 / `t = 0`; `Held` is the endpoint state at `finalFrame = 600` /
`t = 10`. `Held` is distinct from `Paused`: it keeps the exact frame-600 image
frozen, has no resume path, and its toggle starts a new run rather than
resuming. The clock accumulates elapsed time only while `Running`. At the
default pace, `t = 10` corresponds to 10 seconds of real time; performance
limitations can extend elapsed real time, and future acceleration or slowdown
can change it. Neither elapsed real time nor timing mode changes the endpoint
or distorts the geometry; geometry derives from frame, never from accumulated
real time. Implementing future acceleration or slowdown is outside this epic.

- `Stopped -> Running` and `Held -> Running` both start a fresh run at frame 0
  with a fresh schedule and zero accumulated elapsed, emit `runStarted` and
  `phaseChanged(Running)`, close the source popup, and hide the preview
  immediately even at frame 0. Stopped-start retains AV, camera, and zoom; a
  new run from Held also retains them. Activating the toggle at Held is this
  new-run path, not resume.
- `Running -> Paused` stops the timer, adds the current running interval to the
  accumulated elapsed, freezes frame and elapsed position, and keeps the
  current view state. A Pause control click closes the popup as an outside
  click. Repaints from camera or zoom while paused must not schedule or advance
  frames in either timing mode.
- `Paused -> Running` resumes from the frozen frame and accumulated elapsed
  using the existing next deadline in both timing modes; pause wall time never
  counts as simulation time and it does not emit `runStarted`. A Resume control
  click closes the popup as an outside click.
- When `Running` reaches `finalFrame = 600`, the clock enters `Held` instead of
  the Stop reset path: it stops the running timer, ends accumulated-elapsed
  accumulation, leaves frame at 600, sets the view to frame 600, emits
  `phaseChanged(Held)`, and does not emit `runStarted`. It retains AV, camera,
  and zoom. The exact `t = 10` frame is displayed and stays frozen; elapsed
  overshoot beyond the endpoint never changes geometry or time.
  - In Drop mode, a tick whose elapsed time reaches or passes 10 seconds clamps
    frame to 600 and renders frame 600; the final frame is not skipped and is
    not replaced by a reset.
  - In Slowdown mode, frames advance one at a time to 600, and frame 600 is
    painted and retained; `framePainted`-driven scheduling runs only while
    `Running`, so no frame after 600 is scheduled and no reset occurs.
  - The automatic `Running -> Held` transition is not a click and does not
    close an open popup; the popup stays at its current fixed screen position
    with AV controls active.
- `Held` stays at frame 600 / `t = 10` until Stop or a new run. Its timer is
  inactive and accumulated elapsed does not advance. Accepted AV changes
  recompute the source and all ten waves at frame 600 without changing phase,
  frame, schedule, or elapsed, and without resuming the run. Camera orbit and
  zoom remain usable and only reproject the fixed scene. Toggle starts a new
  run from frame 0 as above (there is no separate restart control); Pause does
  not apply to `Held`; Stop resets to `Stopped` frame 0.
- Stop from `Stopped`, `Running`, `Paused`, or `Held` uses one reset path: stop
  the timer, frame 0, a fresh schedule, zero accumulated elapsed, phase
  `Stopped`, and target view frame 0 with the source at the origin and no
  emitted waves, retaining AV, camera, and zoom. A Stop control click closes
  the popup as an outside click, including when already stopped, paused, or
  held. The reset path restores the stopped `t = 0` preview with the retained
  AV.
- Changing AV never changes phase, frame, schedule, or elapsed in any phase,
  including `Held`. Both existing Drop and Slowdown policies remain in force,
  including `framePainted` waits only while `Running`.

`RunControls` binds its Play/Pause toggle to the clock's toggle transition and
keeps Stop separate. The toggle shows the pause icon iff `Running`; otherwise
it shows the play icon. The active-session outline is on the toggle while
`Running` or `Paused`, and on Stop while `Stopped` or `Held`. Accessible names
are "Play" when `Stopped` or `Held`, "Pause" when `Running`, "Resume" when
`Paused`, and "Stop" always. At `Held` the play icon/name means a new run
starts from `t = 0`. The clock exposes `RunPhase` so icon, outline, and
accessible name derive from one state. Styling follows the UX companion and
PRD. Stop, Pause, and Resume control clicks are outside clicks that close an
open popup without swallowing the control action.

### AV state and preview

One in-memory session owner holds AV, initially 0, retained across Stop, the
`t = 10` endpoint, pause/resume, and new runs, and never persisted or read from
config. It accepts only finite values `>= 0`. The popup slider maps 0–5 in
0.05 steps and applies immediately; it represents values above 5 at its 5
maximum. The number field accepts finite values `>= 0`, including above 5, and
applies on Enter. Invalid input leaves AV unchanged and restores the field to
the authoritative value. Applying AV triggers only recomputation and repaint at
the unchanged frame and phase. At the held endpoint accepted AV changes
recompute the source position and all ten positive-radius waves at unchanged
frame 600 / `t = 10`; phase stays `Held`, the timer stays stopped, and the run
does not resume or reset.

The preview is generated from the same wave-family relation used by emitted
waves, drawn as a miniature at the source. It is visible only when the phase is
`Stopped` and frame is 0: hidden during `Running` even at frame 0, during
`Paused`, and throughout `Held` including after AV changes at `t = 10`; it
returns only when Stop returns to `Stopped` at frame 0. The automatic `t = 10`
endpoint never shows it. Its count comes from `src/config.toml` (`3`–`5`,
default `4`), parsed independently from `frame_handling` and read once at
startup; a missing or invalid preview value falls back to 4 without affecting
timing mode.

### Source interaction and popup

`SpaceView` separates a click from an orbit drag: a left press within the
source's 24 × 24 logical-pixel hit target records a candidate; movement
reaching Qt's `QApplication::startDragDistance()` threshold becomes orbit drag
and cancels the click. A release within the hit target before reaching that
threshold opens the popup. Use Qt logical coordinates for both distance and
hit testing. This author-selected Qt threshold matches the UX companion and
supersedes its earlier fixed 3-pixel threshold. The hit target stays active in
`Stopped`, `Running`, `Paused`, and `Held`, including while the popup is open,
and is centered on the source's current projected position.
Wheel zoom is unchanged. The popup is a child overlay that consumes its own
mouse events, so its controls never start an orbit drag.

At opening, compute the source's logical screen point from the current
`(frame, AV)` projection and clamp the popup rectangle fully inside the view.
Store that opening position; source motion, camera orbit, zoom, and AV
recomputation never move the popup. At the held endpoint a closed popup opens
near the frozen source's recomputed `t = 10` projection; an already-open popup
does not re-anchor. The hit target continues to follow the source's recomputed
`t = 10` projection after AV changes and after camera orbit or zoom, while the
popup stays at its stored position. A view resize clamps the current popup
rectangle back inside the view and moves it the minimum additional distance
needed to keep the source hit target and run controls accessible, including at
the held endpoint. If both cannot stay clear at the minimum view size, keep the
run controls unobstructed and allow the source hit target to pass behind the
popup so the controls remain clickable. Repeat source clicks keep the position. The close control,
Escape, a primary click outside both popup and source, and `runStarted` close
it. Stop, Pause, and Resume button clicks are outside clicks and close it;
Play from `Stopped` or `Held` starts a new run and closes it through
`runStarted`. The automatic `Running -> Held` transition alone leaves an open
popup open at its current fixed screen position, with AV controls still active.
An outside click is not swallowed, so the control action still occurs. The
popup sends AV requests to the session owner and renders the authoritative
value; it does not own geometry, time, or emission state.

## Invariants and decisions

### AD-1 — One pure geometry derivation

- **Binds:** Point-emission REQ-05, REQ-07–REQ-09, REQ-12; source-preview
  REQ-04–REQ-11, REQ-35–REQ-38; amended `INV-2`, `INV-3`.
- **Prevents:** Stored incremental wave centers, stale ages after AV changes,
  or preview math diverging from emitted form.
- **Rule:** The simulation derives source position and every wave center/radius
  from `(frame, AV)` from `t = 0`; changing AV recomputes at the unchanged
  frame and phase, including frame 600 while held at `t = 10`.
- **Why:** Retroactive recalculation becomes a pure recomputation, not a
  restart or mutation of history.

### AD-2 — One world-unit projection

- **Binds:** Point-emission REQ-09, REQ-10; source-preview REQ-05, REQ-06.
- **Prevents:** Mixing pixel radii with world source positions, two zoom
  factors, or a moving source at the wrong pixel displacement.
- **Rule:** A wave expands by one world unit per simulation time unit. One
  world-to-view mapping and scale projects source positions, wave centers, and
  radii without distorting their proportions. The chosen
  baseline is `60 * 2^log2Zoom` physical pixels per world unit, divided by the
  device pixel ratio for logical widget coordinates; 60 is not a requirement.
  Hit tests and popup anchors use those same logical coordinates.

### AD-3 — Pausable frame clock with held endpoint and accumulated running time

- **Binds:** Run-control REQ-06; source-preview REQ-12–REQ-16, REQ-39–REQ-46;
  point-emission REQ-17, REQ-18; `INV-4`, `INV-5`.
- **Prevents:** Resume jumps, wall-clock catch-up after pause, camera repaints
  advancing time, icon/state drift, a skipped or reset final frame, or the
  endpoint resuming as pause.
- **Rule:** `EmissionClock` owns `Stopped/Running/Paused/Held` and frame,
  freezes accumulated running elapsed while paused, and resumes the same
  deadline in both timing modes. Reaching `finalFrame = 600` stops the timer
  and enters `Held` at frame 600, displaying and freezing the exact `t = 10`
  state in both Drop and Slowdown modes without resetting. Only Stop uses the
  reset path to stopped frame 0 while retaining AV and view settings.
  Activating the toggle at `Held` starts a new run from frame 0 with retained
  AV and view rather than resuming; AV changes at `Held` recompute geometry at
  frame 600 while phase and frame stay unchanged.

### AD-4 — Single session AV owner and derived preview overlay

- **Binds:** Source-preview REQ-01–REQ-03, REQ-25–REQ-34, REQ-48–REQ-50.
- **Prevents:** Persisted AV, validation drift between slider and field, or
  preview circles leaking into simulation state.
- **Rule:** One session model owns validated AV (default 0, not persisted); the
  popup applies changes through it and recomputes at the unchanged frame in
  every phase, including `Held` at frame 600. Preview circles derive from the
  same wave-family function and are visible only when `Stopped` at frame 0,
  never while `Running`, `Paused`, or `Held`.

### AD-5 — Gesture arbitration and fixed anchored popup lifecycle

- **Binds:** Source-preview REQ-17–REQ-24, REQ-47, REQ-51–REQ-53; `INV-5`.
- **Prevents:** Orbit drags opening the popup, popup controls rotating the
  camera, a popup chasing the source, or run-state transitions closing it
  inconsistently.
- **Rule:** A source click requires press and release in the source hit target
  without reaching Qt's drag threshold; the hit target stays centered on the
  source's projected position in every phase, including after AV recomputation
  at `Held`. The popup is a child overlay fixed at its clamped position except
  for resize clamping and the minimum additional movement needed to keep the
  source hit target and run controls accessible; when both cannot stay clear at
  the minimum view size, keep the run controls unobstructed and allow the
  source hit target to pass behind the popup so the controls remain clickable,
  and it closes only on its close
  controls, Escape, a primary click outside both popup and source, or
  `runStarted`. Stop, Pause, and Resume button clicks close it as outside clicks
  without swallowing the control action; a new run from `Stopped` or `Held`
  closes it through `runStarted`, while the automatic `Running -> Held`
  transition does not itself close it. An open popup at `Held` keeps its
  position and live AV controls even as the source hit target follows AV
  recomputation, orbit, or zoom.

### AD-6 — Render displaced wave surfaces

- **Binds:** Point-emission REQ-11, REQ-19–REQ-22; source-preview REQ-07,
  REQ-08, REQ-35–REQ-38.
- **Prevents:** Dropping a visible surface or reusing origin-based lighting
  because wave centers were incorrectly assumed to be concentric.
- **Rule:** The renderer draws each positive-radius wave at its own center,
  using diffuse lighting derived from that center and the fixed world-space
  light. It does not use concentric-only occlusion pruning. At the held
  `t = 10` endpoint it draws the source at `P(10)` and all ten positive-radius
  waves `e = 0 .. 9`, including after AV recomputation there. Any later
  optimization requires performance evidence and image-equivalence
  verification.

## Consequences and boundaries

- Existing tests and renderer assumptions tied to a fixed origin, concentric
  shells, `64 px` scale, endpoint reset to frame 0, and control-bar state need
  adaptation during implementation; the historical plans remain unchanged.
  Tests expecting frame 600 to be skipped or reset must instead assert the
  visible frozen frame-600 held state in both timing modes.
- Configuration parsing must accept independent `frame_handling` and preview
  count keys with independent validation and fallback.
- Presets, AV persistence, several points, pulsation, rotation, light control,
  UI shell, and run-length changes stay outside this epic as the PRD states.

## Confirmation

Verify the pure geometry at AV 0, 0.5, 1, and above 1, across both timing modes,
at representative frames before 600 and at the held endpoint frame 600: the
source is at `P(10) = (10 * AV, 0, 0)`, the ten positive-radius waves
`e = 0 .. 9` have centers `C_e = (AV * e, 0, 0)` and radii `10 - e`, the
`e = 0` wave has radius `t` at every frame and radius 10 from the origin at
`t = 10`, and the zero-radius `e = 10` wave is not rendered. Verify that AV
changes recompute the source and every wave center at unchanged frame and phase
in `Running`, `Paused`, and `Held`; radii and frame stay unchanged; at `Held`
the phase stays `Held`, the timer stays stopped, the preview stays hidden, and
the recalculated `t = 10` display updates immediately without resuming or
resetting. Verify the default real-time correspondence and that delayed real
time changes neither geometry nor the endpoint.

Verify the run-state and frame-clock transitions in both Drop and Slowdown
timing modes: startup is `Stopped` at frame 0; starting from `Stopped` or
`Held` creates a fresh run at frame 0 with a fresh schedule and emits
`runStarted`; pause
freezes frame and accumulated elapsed; resume continues from the frozen frame
and existing deadline without a jump; camera and zoom repaints while paused
schedule or advance no frames; pausing near the endpoint and resuming reaches
`Held` at `t = 10` without reset. Verify reaching `t = 10` stops the timer,
enters `Held` with frame 600 displayed and retained, and never routes through
the Stop reset path. In Drop mode, verify a tick whose elapsed time reaches or
passes 10 seconds still displays the exact frame-600 state instead of skipping
to a reset; in Slowdown mode, verify frames reach 600, frame 600 is painted and
retained, and no later frame is scheduled. Verify accumulated elapsed no longer
advances in `Held`, no timer fires there, and frame 600 stays frozen until Stop
or a new run. Verify Stop from `Stopped`, `Running`, `Paused`, and `Held` uses
the reset path to `Stopped` frame 0 with source at the origin, no waves,
retained AV, camera, and zoom, a fresh schedule, and the preview restored when
returning from `Held`. Verify the toggle at `Held` starts a new run from frame
0 with retained AV and view, closes the popup, hides the preview, and does not
resume from `t = 10`; verify toggle behavior in the other phases (Pause while
running, Resume while paused, Play from stopped) and the control-bar icon,
outline, and accessible-name rules for all four phases. Verify preview
visibility is exactly `Stopped` at frame 0, including hidden at running frame
0, paused, at `Held`/`t = 10`, and after AV changes there. Verify independent
config fallbacks for both settings.

Verify source hit testing and popup lifecycle in every phase, including
`Held`: the 24 × 24 logical-pixel hit target is centered on the current source
projection at DPR 1 and 2, follows the recomputed `t = 10` source after AV
changes, camera orbit, or zoom while `Held`, and remains clickable while the
popup is open. Clicking a closed popup's source at `Held` opens near the frozen
`t = 10` source projection; an open popup keeps its position through source
movement, AV recomputation, orbit, zoom, and the automatic `Running -> Held`
transition. On resize, including to the minimum 272 × 264 view and at `Held`,
verify the popup stays fully inside the inset and moves only the minimum
additional distance needed to keep the source hit target and run controls
accessible; when both cannot stay clear at the minimum size, verify the run
controls remain unobstructed and clickable and the source may pass behind the
popup. With the popup open, verify Stop control clicks in stopped,
running, paused, and held phases, Pause control clicks while running, and
Resume control clicks while paused each close it and still perform the action.
Verify a new run from stopped or held closes it; an automatic `Running -> Held`
transition leaves it open at its fixed position with AV controls active.
Separately verify the close control, Escape, and primary clicks outside both
popup and source close it, while a repeated source click keeps it open at its
current screen position. Verify slider/number-field validation and display
sync, and that AV controls at `Held` stay active and recompute at `t = 10`
while the preview remains hidden.

For projection, run repeatable checks at device pixel ratios 1 and 2, at
initial zoom and at least one zoom level above and below it. At a fixed
simulation frame, including held frame 600, project the source and oldest wave
using the same view: at AV 1, the source coincides with the wave's forward
point within raster rounding (at AV 1 and `t = 10`, every wave's forward edge
equals the source at `x = 10`); at AV 0.5 and 2, projected displacement and
radius retain their world-space ratio. Repeat after orbit and a
device-pixel-ratio change, and check the projected source against the
logical-coordinate hit target and popup anchor in running, paused, and held
states; verify held AV recomputation moves the hit target and projected waves
but not the stored popup position. Compare the initial shell's physical size
with the existing renderer at both scales; record any unavoidable visual
difference separately. Test a source press and release below Qt's drag
threshold and a drag reaching the threshold, including at device pixel ratios 1
and 2. Only the former opens the popup; the latter orbits without opening it.
Verify displaced overlapping waves at AV 0, 0.5, 1, and above 1 against a
reference with all positive-radius waves rendered, including after an AV change
and at the held `t = 10` endpoint where all ten waves and the source must be
present. Check diffuse shading during orbit and a projected wave surface whose
outline lies outside the viewport. Measure performance before adding pruning.
