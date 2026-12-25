---
tracker_id: ""
type: program
title: "Chaos Simulation"
parent: ""
covers: []
okrs: []
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"]
companions: []
after: []
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Chaos Simulation

## Description

The Chaos rebuild as one portfolio: the simulation itself and every module that grows around it - the interaction engine, the views that keep a million points readable, and the UI that steers them. One program lets a module gain its own outcome and discovery cycle without leaving the project's history. It derives from the brief at `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`.

## Outcome

The author runs the whole Chaos project from one tree, and each module advances on its own without the others stalling.

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| INIT-01 | Simulation core: the real-time 3D space, point emission, run control, and the first UI | initiative-chaos-simulation | - |

## Done when

- `tickets.py status` on the program reports every child's state, and no work sits outside the tree.
- Each started module names its outcome and keeps its decision record.
- Every ticket in the tree names its source.

## Boundaries

- Non-goal: deciding a child's requirements before its own discovery or PRD.
- Non-goal: a finished interaction engine; it stays a research subject.

## References

- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`

## Notes

- Decision (2026-12-23): the program wraps the project even with a single child; the author's call, since it is only a folder.
- Direction: the interaction engine, the dense-scene views, a separate UI initiative, and later VR headset rendering each become a child initiative when taken up.
- Decision (2026-12-25): the updated brief keeps the UI in initiative-chaos-simulation rather than a separate future initiative; its remaining pieces (log viewer, settings tab, control panel) and the new Vision directions váltott létezés, felbontásnövelés and színek belong to that initiative. This supersedes the "separate UI initiative" part of the direction above.
