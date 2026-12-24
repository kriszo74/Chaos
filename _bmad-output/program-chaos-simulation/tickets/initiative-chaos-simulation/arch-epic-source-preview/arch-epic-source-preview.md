---
title: "Forrás-előnézet — technical architecture"
template: arch-epic
label: "Epic Technical Design"
version: 1.0.0
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
status: final
created: "2026-12-24"
updated: "2026-12-24"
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

Status: accepted by the author on 2026-12-24. This note adds the technical seam
contracts for the [source-preview PRD](../prd-epic-source-preview/prd-epic-source-preview.md).
It changes no finished plan, ticket, or PRD. The later popup-lifetime decision
in the [epic Notes](../tickets/epic-source-preview/epic-source-preview.md#notes)
supersedes the PRD's older wording that the popup remains open across Stop,
pause, and resume; the [UX companion](../ux-source-preview.md) reflects that
decision.

## Context and inherited spine

This epic turns the driving requirements of the
[source-preview PRD](../prd-epic-source-preview/prd-epic-source-preview.md)
into one moving jelenpont (current point, also called the forrás), a session AV,
a clickable source popup with a t = 0 preview, and pause plus retroactive
recalculation. It inherits distance-as-delay (`INV-3`), fixed run length
(`INV-4`), viewer control (`INV-5`), and the amended moving-first-point rule
(`INV-2`). The PRD supersedes the fixed-origin clauses of the point-emission
and run-control histories, their indicator semantics, and the retained
final-frame rule; those historical artifacts stay read-only.

No parent architecture spine exists. This note sets the compact model and the
`AD-1`–`AD-6` contracts below so the three proposed stories cannot invent
incompatible coordinates, clocks, AV state, or popup behavior.

## Codebase grounding

- `src/emission.h` and `src/emission.cpp` hold `Shells{frame}` with radii in
  screen pixels at zoom, `FrameSchedule` driven by a continuous wall-clock
  origin, and `EmissionClock` with a boolean `running_`. Restart discards the
  whole schedule, completion leaves frame 600 visible, and there is no paused
  phase or accumulated simulation elapsed.
- `src/space-view.h` and `src/space-view.cpp` fix
  `SpaceFrame::pointPositionWorld` at the origin, use `64 px` per world unit at
  initial zoom, draw every shell around the projected origin, and cache shell
  shading once because the shells are assumed concentric. Left-button press
  always starts orbit drag; there is no click release, hit test, source model,
  AV, or popup.
- `src/run-controls.cpp` binds two buttons to `play`/`stop` and paints the
  current outline indicators from the boolean `runningChanged`.
- `src/config.toml` and `readFrameHandling` accept one top-level setting. The
  preview circle count needs an independent setting with its own fallback.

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
  `e = 0 .. floor(frame / 60)`. Wave `e` has fixed center
  `C_e = (av * e, 0, 0)` and radius `R_e = t - e`.
- The wave emitted at `t = 0` has radius `t` simulation distance units from
  its own emission center: at `t = 10` its radius is 10, independent of AV
  and elapsed real time.
- The stopped initial state at frame 0 has no emitted waves. Stop and the
  `t = 10` endpoint both produce that state. The preview circles are a separate
  render-only overlay, never entries in the wave list.
- AV never changes `R_e`; it moves the source and every recomputed emission
  center from `t = 0`. At `AV = 0` all centers stay at the origin; at
  `AV = 0.5` centers compress toward `+x`; at `AV = 1` the source and the event
  horizon advance together; above 1 the centers outrun the expansion.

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
projected center. Do not apply the current optimization that assumes
concentric shells and discards inner layers after outer layers cover them.
At one emission per simulation time unit and a reset at `t = 10`, at most ten
waves exist during a run. Keep projected surfaces visible when their outlines
leave the viewport. Consider a new optimization only if a measured
performance problem warrants one, and verify that it preserves the image.

### Run state and frame clock

`EmissionClock` becomes the single owner of
`RunPhase { Stopped, Running, Paused }` and frame. It accumulates simulation
elapsed only while `Running`. At the default pace, `t = 10` corresponds to
10 seconds of real time; performance limitations can extend elapsed real time,
and future acceleration or slowdown can change it. Neither elapsed real time
nor timing mode changes the endpoint or distorts the geometry. Implementing
future acceleration or slowdown is outside this epic.

- `Stopped -> Running` starts a fresh run at frame 0 and emits `runStarted`;
  the new run closes the source popup.
- `Running -> Paused` stops the timer, freezes the frame and accumulated
  elapsed, and keeps the current view state. A Pause button click closes the
  popup as an outside click. Repaints from camera or zoom while paused must not
  schedule or advance frames in either timing mode.
- `Paused -> Running` resumes from the frozen frame and elapsed position with
  the existing next deadline; pause time never counts as simulation time. A
  Resume button click closes the popup as an outside click.
- Stop from any phase and reaching `finalFrame` while running use one reset
  path: stop the timer, frame 0, no emitted waves, phase `Stopped`, retaining
  AV, camera, and zoom. A Stop button click closes the popup as an outside
  click, including when already stopped or paused. The automatic `t = 10`
  endpoint is not a click and does not itself close an open popup. The endpoint
  is not left visible; the superseded final-frame retention does not apply.
- Changing AV never changes phase, frame, schedule, or elapsed. Both existing
  drop and slowdown policies remain in force, including `framePainted` waits
  only while `Running`.

`RunControls` binds its Play/Pause toggle to the clock's toggle transition and
keeps Stop separate. The toggle shows the pause icon iff `Running`, otherwise
the play icon; the clock exposes `RunPhase` so the icon and active-state outline
derive from one state. Styling follows the UX companion and PRD.

### AV state and preview

One in-memory session owner holds AV, initially 0, retained across Stop, the
`t = 10` endpoint, pause/resume, and new runs, and never persisted or read from
config. It accepts only finite values `>= 0`. The popup slider maps 0–5 in
0.05 steps and applies immediately; it represents values above 5 at its 5
maximum. The number field accepts finite values `>= 0`, including above 5, and
applies on Enter. Invalid input leaves AV unchanged and restores the field to
the authoritative value. Applying AV triggers only recomputation and repaint at
the unchanged frame.

The preview is generated from the same wave-family relation used by emitted
waves, drawn as a miniature at the source. It is visible only when the phase is
`Stopped` and frame is 0: hidden during `Running` even at frame 0, during
`Paused`, and at any later frame; it returns after Stop or the `t = 10` reset.
Its count comes from `src/config.toml` (`3`–`5`, default `4`), parsed
independently from `frame_handling` and read once at startup; a missing or
invalid preview value falls back to 4 without affecting timing mode.

### Source interaction and popup

`SpaceView` separates a click from an orbit drag: a left press within the
source's 24 × 24 logical-pixel hit target records a candidate; movement
reaching Qt's `QApplication::startDragDistance()` threshold becomes orbit drag
and cancels the click. A release within the hit target before reaching that
threshold opens the popup. Use Qt logical coordinates for both distance and
hit testing. This author-selected Qt threshold matches the UX companion and
supersedes its earlier fixed 3-pixel threshold.
Wheel zoom is unchanged. The popup is a child overlay that consumes its own
mouse events, so its controls never start an orbit drag.

At opening, compute the source's logical screen point and clamp the popup
rectangle fully inside the view. Store that opening position; source motion,
camera orbit, and zoom never move the popup. A view resize clamps the current
popup rectangle back inside the view and moves it the minimum additional distance
needed to keep the source hit target and run controls accessible. Repeat source clicks keep the position,
and the close control, Escape, a primary click outside both popup and source,
or `runStarted` close it. Stop, Pause, and Resume button clicks are outside
clicks and close it; the automatic `t = 10` endpoint alone leaves an open
popup open. An outside click is not swallowed, so the control action still
occurs. The popup sends AV requests to the session owner and renders the
authoritative value; it does not own geometry, time, or emission state.

## Invariants and decisions

### AD-1 — One pure geometry derivation

- **Binds:** Point-emission REQ-05, REQ-07–REQ-09, REQ-12; source-preview
  REQ-04–REQ-11, REQ-35–REQ-38; amended `INV-2`, `INV-3`.
- **Prevents:** Stored incremental wave centers, stale ages after AV changes,
  or preview math diverging from emitted form.
- **Rule:** The simulation derives source position and every wave center/radius
  from `(frame, AV)` from `t = 0`; changing AV recomputes at the unchanged
  frame and phase.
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

### AD-3 — Pausable frame clock with accumulated running time

- **Binds:** Run-control REQ-06; source-preview REQ-12–REQ-16, REQ-39–REQ-46;
  point-emission REQ-17, REQ-18; `INV-4`, `INV-5`.
- **Prevents:** Resume jumps, wall-clock catch-up after pause, camera repaints
  advancing time, icon/state drift, or endpoint retention.
- **Rule:** `EmissionClock` owns `Stopped/Running/Paused` and frame, freezes
  accumulated simulation elapsed while paused, resumes the same deadline, and
  routes Stop and the `t = 10` endpoint through one reset to stopped frame 0
  while retaining AV and view settings.

### AD-4 — Single session AV owner and derived preview overlay

- **Binds:** Source-preview REQ-01–REQ-03, REQ-25–REQ-34, REQ-48–REQ-50.
- **Prevents:** Persisted AV, validation drift between slider and field, or
  preview circles leaking into simulation state.
- **Rule:** One session model owns validated AV (default 0, not persisted); the
  popup applies changes through it, and preview circles derive from the same
  wave-family function and are visible only when stopped at frame 0.

### AD-5 — Gesture arbitration and fixed anchored popup lifecycle

- **Binds:** Source-preview REQ-17–REQ-24, REQ-47, REQ-51–REQ-53; `INV-5`.
- **Prevents:** Orbit drags opening the popup, popup controls rotating the
  camera, a popup chasing the source, or run-state transitions closing it
  inconsistently.
- **Rule:** A source click requires press and release in the source hit target
  without reaching Qt's drag threshold; the popup is a child overlay fixed at
  its clamped position except for resize clamping and the minimum
  additional movement needed to keep the source hit target and run controls
  accessible, and closes only on its close controls, Escape,
  a primary click outside both popup and source, or `runStarted`. Stop, Pause,
  and Resume button clicks close it as outside clicks without swallowing the
  control action; an automatic `t = 10` reset does not itself close it.

### AD-6 — Render displaced wave surfaces

- **Binds:** Point-emission REQ-11, REQ-19–REQ-22; source-preview REQ-07,
  REQ-08, REQ-35–REQ-38.
- **Prevents:** Dropping a visible surface or reusing origin-based lighting
  because wave centers were incorrectly assumed to be concentric.
- **Rule:** The renderer draws each positive-radius wave in the bounded run at
  its own center, using diffuse lighting derived from that center and the
  fixed world-space light. It does not use concentric-only occlusion pruning.
  Any later optimization requires performance evidence and image-equivalence
  verification.

## Consequences and boundaries

- Existing tests and renderer assumptions tied to a fixed origin, concentric
  shells, `64 px` scale, frame-600 retention, and control-bar state need
  adaptation during implementation; the historical plans remain unchanged.
- Configuration parsing must accept independent `frame_handling` and preview
  count keys with independent validation and fallback.
- Presets, AV persistence, several points, pulsation, rotation, light control,
  UI shell, and run-length changes stay outside this epic as the PRD states.

## Confirmation

Verify the pure geometry at AV 0, 0.5, 1, and above 1, and verify AV changes
recompute source and wave centers at unchanged frame in running and paused
states. Verify the wave emitted at `t = 0` has radius `t` from its own center,
including radius 10 at the `t = 10` boundary before reset, across AV values and
timing modes. Verify the default real-time correspondence and that delayed
real time changes neither geometry nor the endpoint. Verify Stop and the
`t = 10` reset return to origin with no waves and retained AV, camera, and
zoom. Verify pause freezes time in both timing modes
and resume does not jump. Verify source click versus orbit drag, fixed clamped
popup position, lifecycle across each transition, control validation, and
preview visibility only when stopped at t = 0. Verify independent config
fallbacks for both settings.

With the popup open, verify Stop clicks in stopped, running, and paused phases,
and Pause and Resume clicks in their respective phases, each close it and
still perform the control action. Verify a new run closes it; an automatic
`t = 10` reset preserves an open popup. Separately verify the close control,
Escape, and primary clicks outside both popup and source close it, while a
repeated source click keeps it open at its current screen position.

For projection, run repeatable checks at device pixel ratios 1 and 2, at
initial zoom and at least one zoom level above and below it. At a fixed
simulation frame, project the source and oldest wave using the same view:
at AV 1, the source coincides with the wave's forward point within raster
rounding; at AV 0.5 and 2, projected displacement and radius retain their
world-space ratio. Repeat after orbit and a device-pixel-ratio change, and
check the projected source against the logical-coordinate hit target and
popup anchor. Compare the initial shell's physical size with the existing
renderer at both scales; record any unavoidable visual difference separately.
Test a source press and release below Qt's drag threshold and a drag reaching
the threshold, including at device pixel ratios 1 and 2. Only the former
opens the popup; the latter orbits without opening it.
Verify displaced overlapping waves at AV 0, 0.5, 1, and above 1 against a
reference with all positive-radius waves rendered, including after an AV
change. Check diffuse shading during orbit and a projected wave surface whose
outline lies outside the viewport. Measure performance before adding pruning.
