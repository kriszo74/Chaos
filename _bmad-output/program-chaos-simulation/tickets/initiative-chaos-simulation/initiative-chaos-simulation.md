---
tracker_id: ""
type: initiative
title: "Chaos Simulation"
parent: "program-chaos-simulation"
covers: ["INIT-01"]
okrs: []
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md"]
companions: []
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
| CAP-3 | Run control: the viewer starts the simulation and it stops after 10 seconds | epic-run-control | - |
| CAP-4 | Interaction engine: the research center, where 20+ decisions are still open | parked | - |
| CAP-5 | User interface around the engine: start/stop, log viewer, settings, control panel | parked | - |
| CAP-6 | Multiple points: several points, each with direction, speed, rotation, and color | parked | - |

## Invariants

- **INV-1 - View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 - Fixed first point:** The first point shall stay fixed at the origin (0,0,0).
- **INV-3 - Distance as delay:** The simulation shall represent the distance reached by the point's existence through the sphere's radius as time advances.
- **INV-4 - Fixed run length:** A started run shall stop at exactly 10 seconds of simulation time.
- **INV-5 - Viewer control:** WHILE the simulation runs in real time, the viewer shall control the camera and zoom.

## Done when

- A viewer starts a run and one point fixed at the origin draws expanding spheres for 10 seconds, then the run stops (`INV-2`, `INV-4`).
- The view stays orthographic with shadows off and one fixed light source while the camera flies freely and the viewer controls camera and zoom in real time (`INV-1`, `INV-5`).
- The expanding sphere's radius shows how far the point's existence has propagated over time (`INV-3`); the viewer observes the event externally without camera visibility delay.
- Every ticket in the tree names its source, and the author's git history shows what changed and why.

## Boundaries

- Non-goal: shadows and perspective projection in the view; they make the spheres read as eggs.
- Non-goal: moving the first point away from the origin.
- Non-goal: a finished interaction engine; it stays a research subject.
- Non-goal: runs longer than the fixed 10 seconds.
- Non-goal for the current foundation: viewer control of the light; the existing light remains fixed.

## References

- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- parent - `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, section Capabilities
- epic PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md`, section Changes to the parent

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
