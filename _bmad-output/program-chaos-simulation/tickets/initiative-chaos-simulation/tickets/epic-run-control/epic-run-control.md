---
tracker_id: ""
type: epic
title: "The viewer runs the simulation"
parent: "initiative-chaos-simulation"
covers: ["CAP-3"]
okrs: []
invariants: ["INV-4"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"]
companions: []
after: ["epic-point-emission"]
refined: false
risk: low
model: "SubQ Savant 1.4 Free (opencode/subq-savant-1.4-free)"
---

# The viewer runs the simulation

## Description

The viewer starts the simulation, watches it for a fixed 10 seconds, and it stops by itself. This closes the brief's Scope: one point, a real-time view, and a bounded run.

## Outcome

The viewer gets a bounded, repeatable run instead of an endless animation.

## Invariants

- **INV-4 - Fixed run length:** A started run shall stop after exactly 10 seconds.

## Done when

- The viewer starts the simulation and the point animates.
- The run stops after exactly 10 seconds (`INV-4`).

## Boundaries

- Non-goal: the full UI shell - a start/stop surface beyond a minimal trigger, a log viewer, settings. CAP-5 is parked.
- Non-goal: pausing or changing the run length.

## References

- parent - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`

## Notes

- Assumption: a minimal trigger (for example a key) is enough now; the UI epic later replaces it.
