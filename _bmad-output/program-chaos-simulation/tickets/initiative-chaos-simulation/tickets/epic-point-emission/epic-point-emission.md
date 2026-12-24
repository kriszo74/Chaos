---
tracker_id: ""
type: epic
title: "A point emits its existence"
parent: "initiative-chaos-simulation"
covers: ["CAP-2"]
okrs: []
invariants: ["INV-2", "INV-3"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md"]
companions: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md"]
after: ["epic-space-view"]
refined: true
status: done
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# A point emits its existence

## Description

One point fixed at the origin continuously emits its existence as expanding spheres. Each sphere's radius shows how far the point's existence has propagated since emission. The viewer observes the event externally without camera visibility delay.

## Outcome

The viewer watches a single point's existence expand through the space, and distance behaves like time for them.

## Invariants

- **INV-2 - Fixed first point:** The first point shall stay fixed at the origin (0,0,0).
- **INV-3 - Distance as delay:** The simulation shall represent the distance reached by the point's existence through the sphere's radius as time advances.

## Requirements

- **REQ-01 — Fixed point:** The simulation shall position the point at the origin (0,0,0).
- **REQ-02 — Point movement:** The simulation shall prevent the viewer from moving the point.
- **REQ-03 — Point appearance:** The simulation shall display the point as a solid sphere.
- **REQ-04 — Point size:** The simulation shall display the point at 6 pixels in diameter regardless of zoom.
- **REQ-05 — Shared color:** The simulation shall color the point and emitted shells turquoise `#40E0D0`.
- **REQ-06 — Automatic start:** WHEN the application starts, the simulation shall begin emitting spheres.
- **REQ-07 — Emission interval:** WHILE the simulation advances, the simulation shall emit a sphere every simulated second.
- **REQ-08 — Initial sphere:** WHEN the simulation emits a sphere, the simulation shall give the sphere zero initial radius.
- **REQ-09 — Expansion rate:** At initial zoom, the simulation shall increase each sphere's projected horizontal radius by 60 pixels per simulated second.
- **REQ-10 — Zoom scaling:** WHEN the viewer changes zoom, the simulation shall scale the apparent radius of each emitted sphere with the view.
- **REQ-11 — Shell appearance:** The simulation shall display each sphere as a thin, 20%-opaque spherical surface across its projected interior, not just its outline.
- **REQ-12 — Continuing expansion:** WHILE the application runs, the simulation shall continue expanding emitted spheres.
- **REQ-13 — Off-screen spheres:** WHEN an emitted sphere leaves the view, the simulation shall preserve its expansion so it can reappear.
- **REQ-14 — Frame-rate target:** The simulation shall target 60 displayed frames per second.
- **REQ-15 — Configurable frame handling:** The simulation shall read frame-handling mode from the program's `src/config.toml` at startup.
- **REQ-16 — Frame-drop default:** IF `src/config.toml` is missing or its frame-handling setting is invalid, THEN the simulation shall use frame dropping.
- **REQ-17 — Frame-drop timing:** WHILE frame dropping is selected, the simulation shall advance in real time.
- **REQ-18 — Slowdown timing:** WHILE simulation slowdown is selected, the simulation shall display every simulation frame, slowing simulation time when necessary.
- **REQ-19 — Shell lighting:** The simulation shall illuminate each shell with diffuse shading from the scene light to reveal its spherical curvature.
- **REQ-20 — Orbit lighting:** WHEN the viewer orbits the camera, the simulation shall update shell shading to reflect the changed view of the fixed light.
- **REQ-21 — Shell highlights:** The simulation shall render shells without specular highlights or artificial rim lighting.
- **REQ-22 — Surface beyond the viewport:** WHEN a shell's outline leaves the viewport, the simulation shall continue rendering its projected surface within the viewport.

## Done when

- The point stays at the origin and the viewer cannot move it (`INV-2`).
- The point draws expanding spheres continuously while the simulation advances.
- Each sphere's radius shows how far the point's existence has propagated since emission (`INV-3`).
- The point, shells, timing modes, configuration fallback, and shell lighting satisfy REQ-01–REQ-22 as verified by the PRD.

## Boundaries

- Non-goal: several points; CAP-6 is parked.
- Non-goal: starting and stopping the run; the next epic adds it.
- Non-goal: pulsation and rotation of the point; parked for later.

## References

- parent - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md`, sections Requirements and Chunky story slice map

## Notes

- Parked: pulsation and rotation of the point - CAP-2 names them, but this round is the foundation.
- Assumption: distance-as-delay is the core mechanic, so it is proven here on one point before points multiply.
- Decision (2026-12-23): adopt the PRD's two-story slice map in order: Visible fixed point, then Expanding existence.
- Decision (2026-12-23): adopt the PRD's shell-surface clarification; an outline alone does not satisfy shell appearance.
- Source conflict: the current implementation draws shell outlines only, while REQ-11 requires visible spherical surfaces.
- Decision (2026-12-23): the previous outline-only conflict was corrected by the translucent surface story; preserve the earlier note as historical context.
- Decision (2026-12-23): add a follow-up story after Expanding existence to correct its built outline-only rendering without rewriting its plan.
- Decision (2026-12-23): the follow-up uses the already-built Expanding existence implementation without waiting for story 2.2 to close; review 2.2 after the correction.
- Decision (2026-12-23): adopt the approved PRD's shell-lighting requirements in story 2.3; retain the built plans and review story 2.2 with its correction.
- Decision (2026-12-23): adopt the PRD's viewport-surface requirement in story 2.3; the follow-up removes the viewport cutoff without rewriting the built plans.
- Decision (2026-12-24): close the epic with the user's approval after all three stories were accepted, the requirement trace passed, and the current test suite passed. The user inspected the running program, zoom, and orbit; free camera movement remains outside this slice.
- Subsequent change (2026-12-24): [The viewer runs the simulation](../epic-run-control/epic-run-control.md) replaces automatic startup emission with viewer-initiated Play; this completed epic remains a historical record.
- Subsequent change: [Forrás-előnézet](../epic-source-preview/epic-source-preview.md) supersedes REQ-01 fixed point; the jelenpont starts at the origin at t = 0 and moves along the positive x axis at AV times the léthullám expansion rate. This completed epic remains a historical record.
