---
id: 1
type: story
title: "The viewer explores the lit space"
parent: epic-space-view
covers: [E01-REQ-01, E01-REQ-02, E01-REQ-03, E01-REQ-04]
invariants: [INV-1, INV-5]
after: []
refined: true
hitl: false
risk: low
model: "SubQ Savant 1.4 Free (opencode/subq-savant-1.4-free)"
---

# The viewer explores the lit space

## Description

The first interaction with the space: the viewer circles the origin with the mouse and zooms with the wheel, and the scene stays flat, shadowless, and lit by one fixed light. It delivers the whole first epic, leaving the light's control for a later slice.

## Requirements

- **E01-REQ-01 - Orbit:** WHEN the viewer drags with the mouse, the camera shall rotate around the origin (0,0,0).
- **E01-REQ-01 - Orbit keeps the target:** WHILE the viewer orbits, the camera shall look at the origin.
- **E01-REQ-02 - Zoom in:** WHEN the viewer scrolls forward, the camera shall zoom in.
- **E01-REQ-02 - Zoom out:** WHEN the viewer scrolls backward, the camera shall zoom out.
- **E01-REQ-03 - Fixed light:** The renderer shall draw the space with one light source at a fixed position.
- **E01-REQ-04 - Real-time:** The view shall follow the viewer's camera input in real time.

## Invariants & Boundaries

- Binding invariants: `INV-1` (orthographic projection, shadows disabled), `INV-5` (viewer controls camera, zoom and light in real time)

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| E01-REQ-01 | Drag the mouse | The view turns around the origin, and the origin stays in the middle | Manual: run and drag |
| E01-REQ-02 | Scroll forward, then backward | The view zooms in, then out | Manual: run and scroll |
| E01-REQ-03 | Orbit and zoom | The light stays in the same place relative to the space | Manual: run and watch the light |
| E01-REQ-04 | Drag and scroll | The view changes during the input, not only after it | Manual: run and watch |

Verify: Run the program, drag the mouse - the view circles the origin; scroll - it zooms; the projection stays flat, no shadows appear, and the single light stays put.

## References

- parent - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-space-view/epic-space-view.md`, section Requirements
- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`

## Notes

- Decision (2026-12-23): orbit keeps the camera looking at the origin; the author chose it over a free look.
- Decision (2026-12-23, from the build plan): the window shows only a uniform near-black blue background; no grid, axes, light marker, or other content.
- Decision (2026-12-23, from the build plan): 960 x 640 window, `#03050c` background, 0.5 degrees per logical pixel of drag, eight wheel steps double the scale, the light at world (4, 6, 8).
- Decision (2026-12-23, from the build plan): the author approved programmatic checks of orbit, zoom, and the fixed light; visual confirmation waits for the first simulation point.
- Parked: visual confirmation of orbit, zoom, orthographic shape, shadows, and illumination - once the first simulation point appears.
