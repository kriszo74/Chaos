---
tracker_id: ""
type: initiative
title: "Chaos Simulation"
parent: "program-chaos-simulation"
covers: ["INIT-01"]
okrs: []
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md"]
companions: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: []
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Chaos Simulation

## Description

Chaos is a real-time, interactive 3D simulation of a space in which points emit their existence, drawn as expanding spheres. This initiative is the rebuild: a foundation that can carry the interaction work and a git history the author controls. It derives from the product brief at `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`.

## Outcome

The author and a small circle of 5-10 people run a real-time, interactive 3D simulation whose interaction engine advances round after round, and presentations made with it reach thousands of viewers.

## OKRs

The brief states success qualitatively - a round of work completes, and the interaction engine advances - so no tiered OKR exists yet.

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| CAP-1 | Real-time 3D view: a freely flying camera, orthographic projection, no shadows, one light source | epic-space-view | - |
| CAP-2 | Point appearance: each point emits its existence as expanding spheres, radius shows propagation over time, and a point can pulsate and rotate | epic-point-emission | - |
| CAP-3 | Run control: the viewer starts the simulation and it stops at t = 10 simulation time units | epic-run-control | - |
| CAP-4 | Interaction engine: the research center, where 20+ decisions are still open | parked | - |
| CAP-5 | User interface around the engine: start/stop, log viewer, settings, control panel | parked | - |
| CAP-6 | Multiple points: several points, each with direction, speed, rotation, and color | parked | - |
| CAP-7 | Forrás-előnézet: the viewer sets AV in a source popup, previews the form at t = 0, pauses the run, observes the held t = 10 endpoint, and sees the moving jelenpont recalculated retroactively at unchanged time | epic-source-preview | - |

## Invariants

- **INV-1 - View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 - Moving first point:** The first point shall start at the origin (0,0,0) and move along the positive x axis at AV times the léthullám expansion rate.
- **INV-3 - Distance as delay:** The simulation shall represent the distance reached by the point's existence through the sphere's radius as time advances.
- **INV-4 - Fixed run length:** A started run shall stop when t reaches 10 simulation time units, hold at t = 10 until Stop or a new run, and not reset to t = 0.
- **INV-5 - Viewer control:** WHILE the simulation runs in real time, the viewer shall control the camera and zoom.

## Done when

- A viewer sets AV in the source-preview popup, previews the form while stopped at t = 0, and starts a run in which the jelenpont moves along the positive x axis while each new léthullám starts at its current position; pausing freezes time, changing AV recalculates the state at the unchanged time while running, paused or held at t = 10, and at t = 10 the simulation stops and holds the frozen jelenpont and léthullámok at t = 10 with AV, camera and zoom retained and the preview hidden until Stop resets to t = 0 with the origin and no léthullámok or the toggle starts a new run from t = 0 (`INV-2`, `INV-4`).
- The view stays orthographic with shadows off and one fixed light source while the camera flies freely and the viewer controls camera and zoom in real time (`INV-1`, `INV-5`).
- The expanding sphere's radius shows how far the point's existence has propagated over time (`INV-3`); the viewer observes the event externally without camera visibility delay.
- Every ticket in the tree names its source, and the author's git history shows what changed and why.

## Boundaries

- Non-goal: shadows and perspective projection in the view; they make the spheres read as eggs.
- Non-goal: persisting AV; presets come later.
- Non-goal: a finished interaction engine; it stays a research subject.
- Non-goal: changing the fixed t = 10 simulation-time endpoint.
- Non-goal for the current foundation: viewer control of the light; the existing light remains fixed.

## References

- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- parent - `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, section Capabilities
- epic PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md`, section Changes to the parent
- source-preview PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md`
- source-preview UX - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- source-preview architecture - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Assumption: the brief's Scope section is the first slice's baseline; its Vision items (settings tab, control panel, several points, pulsation) are later capabilities in the same initiative.
- Assumption: mathematical derivations live as companions beside this container; their format is not decided yet.
- Open question: what "everything" this container must hold includes beyond epics, stories, and the mathematical derivations the author mentioned (owner: author).
- Open question: what proves the interaction engine advanced, and how it is measured (owner: author).
- Open question: which of the 20+ possible interaction decisions is real (owner: the interaction research).
- Decision (2026-12-23): the brief gets an initiative container beside it, on the bmad router's suggestion for a scientific project.
- Decision (2026-12-23): nested under `program-chaos-simulation`; the interaction engine splits into its own initiative when its work starts.
- Decision (2026-12-23): this round slices only the foundation epics (space view, point emission, run control); the other capabilities stay parked.
- Decision (2026-12-24): fixed run length means 10 seconds of simulation time; slowdown mode can take longer in wall-clock time.
- Decision (2026-12-24): the author defers viewer light control to later work; the current light stays fixed, and camera and zoom remain viewer-controlled. This supersedes the brief's present-tense light-control wording for the current foundation.
- Parked: CAP-4 - the interaction engine waits on its own initiative under the program, because its research needs a separate discovery cycle.
- Parked: CAP-5 - the UI is not in this round; it needs UX discovery when taken up.
- Parked: CAP-6 - multiple points are not in this round.
- Parked: viewer light control remains a later goal; its scope and ownership will be decided when taken up.
- Decision: the forrás-előnézet replan adopts the source-preview PRD, adds CAP-7 and epic-source-preview after epic-run-control, replaces INV-2 with the moving first point, removes the non-goal moving the first point away from the origin, adds the non-goal persisting AV, and updates Done when.
- Decision: t is measured in simulation time units; the fixed endpoint is t = 10. By default this corresponds to 10 seconds of real time, which may increase with performance limitations or change with future acceleration or slowdown. This clarifies the earlier simulation-second wording.
- Decision: epic-source-preview supersedes epic-point-emission REQ-01 and epic-run-control REQ-04, REQ-07, REQ-08, REQ-15–REQ-17, its final-image retention wording and its pausing non-goal; completed epic files and plans stay historical.
- Decision (2026-12-25): the held-endpoint replan adopts the final source-preview PRD v1.2, UX v1.1.1 and accepted architecture v1.1.1; reaching `t = 10` stops and holds the simulation at `t = 10` with the jelenpont and léthullámok frozen instead of resetting to `t = 0`; `INV-4`, `CAP-7` and `Done when` now state the held endpoint, Stop resets from any phase including held, the held toggle starts a new run from `t = 0` with retained AV and view, and AV changes at held recompute at unchanged `t = 10`. This supersedes the earlier endpoint-reset wording.
