---
tracker_id: ""
type: epic
title: "A point emits its existence"
parent: "initiative-chaos-simulation"
covers: ["CAP-2"]
okrs: []
invariants: ["INV-2", "INV-3"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"]
companions: []
after: ["epic-space-view"]
refined: false
risk: medium
model: "SubQ Savant 1.4 Free (opencode/subq-savant-1.4-free)"
---

# A point emits its existence

## Description

One point fixed at the origin continuously emits its existence as expanding spheres. Distance reads as delay: an observer farther from the point sees it later, the way a light source in deep space is seen only when its light arrives.

## Outcome

The viewer watches a single point's existence expand through the space, and distance behaves like time for them.

## Invariants

- **INV-2 - Fixed first point:** The first point shall stay fixed at the origin (0,0,0).
- **INV-3 - Distance as delay:** The simulation shall treat distance and time as one quantity, so an observer sees a distant source later.

## Done when

- The point stays at the origin and the viewer cannot move it (`INV-2`).
- The point draws expanding spheres continuously while the simulation advances.
- An observer farther from the point sees the expansion later (`INV-3`).

## Boundaries

- Non-goal: several points; CAP-6 is parked.
- Non-goal: starting and stopping the run; the next epic adds it.
- Non-goal: pulsation and rotation of the point; parked for later.

## References

- parent - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`

## Notes

- Parked: pulsation and rotation of the point - CAP-2 names them, but this round is the foundation.
- Assumption: distance-as-delay is the core mechanic, so it is proven here on one point before points multiply.
