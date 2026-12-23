---
tracker_id: ""
type: epic
title: "The viewer flies through the space"
parent: "initiative-chaos-simulation"
covers: ["CAP-1"]
okrs: []
invariants: ["INV-1", "INV-5"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"]
companions: []
after: []
refined: true
risk: low
model: "SubQ Savant 1.4 Free (opencode/subq-savant-1.4-free)"
---

# The viewer flies through the space

## Description

A person controls the 3D space in real time: the camera orbits the origin with the mouse, the wheel zooms, the projection stays orthographic with shadows off, and one fixed light source lights the scene. It is the first slice of the initiative, and it draws no points yet.

## Outcome

The viewer sees the space from any angle around the origin and at any zoom, and the light stays fixed while they explore.

## Invariants

- **INV-1 - View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-5 - Viewer control:** The viewer shall control the camera, zoom, and light source while the simulation runs in real time.

## Requirements

- **E01-REQ-01 - Orbit:** WHEN the viewer drags with the mouse, the camera shall rotate around the origin (0,0,0).
- **E01-REQ-02 - Zoom:** WHEN the viewer scrolls, the camera shall zoom in or out.
- **E01-REQ-03 - Fixed light:** The renderer shall draw the space with one light source at a fixed position.
- **E01-REQ-04 - Real-time:** The view shall follow the viewer's camera input in real time.

## Done when

- The viewer orbits the view around the origin with the mouse, and the view stays orthographic with shadows off (`INV-1`).
- The viewer scrolls to zoom, and the view responds in real time (`INV-5`).
- The space shows one light source at a fixed position.

## Boundaries

- Non-goal: light source control; `INV-5` names it, but it is parked for a later slice.
- Non-goal: free flight through the space; this slice orbits the origin.
- Non-goal: drawing points or animating anything; the next epics add them.
- Non-goal: perspective projection and shadows.

## References

- parent - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`

## Notes

- Decision (2026-12-23): camera = mouse-drag orbit around the origin plus wheel zoom (the author's choice).
- Decision (2026-12-23): one fixed light source this slice; light control parked (the author's choice).
- Parked: light source control - `INV-5` names it, but the light is fixed here.
- Assumption: the orthographic camera with shadows off is what makes the spheres read as spheres, so it is fixed before any point is drawn.
