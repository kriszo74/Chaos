---
type: epic
title: "I2 — Publish a coherent session"
parent: "initiative-interaction-engine"
covers: ["CAP-2"]
invariants: ["INV-1", "INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/initiative-interaction-engine.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-i1-input-camera"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# I2 — Publish a coherent session

## Description

Combine the S4 simulation and I1 inputs behind a session with injected time and paint acknowledgements.

## Outcome

The GUI can consume a coherent frame and scheduling effects through a tested façade.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — Single writer:** The simulation shall be the only writer of run state.
- **INV-2 — Time:** The session shall advance time only through explicit or due simulation commands.
- **INV-3 — Camera:** The viewer shall control camera and zoom in every run phase without changing simulation state.

## Requirements

- **REQ-01 — Session:** The session shall open from startup input and map semantic inputs to simulation commands.
- **REQ-02 — Coherent view:** The session shall publish the matching snapshot, roles, camera and display settings as one view.
- **REQ-03 — Scheduling:** The session shall return scheduling and repaint effects for Drop and Slowdown using injected monotonic time.
- **REQ-04 — Stale callbacks:** IF a wake or paint acknowledgement is stale or repeated, THEN the session shall leave state and effects unchanged.
- **REQ-05 — Desktop:** The existing desktop clock shall remain the live owner until G1.
- **REQ-06 — Handoff:** The owner shall pass scripted S4 fixture, Qt-free and desktop gates and expose the tested façade to GUI.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Drive a coherent session with virtual time | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06 | INV-1, INV-2, INV-3 | - |

## Done when

- Scripted modes, lifecycle, reentrant paint, stale callbacks and same-frame edits pass; G1 can consume the façade.

## Boundaries

- Non-goal: switching the desktop, adding a Step control or changing the scientific model.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/initiative-interaction-engine.md`, CAP-2
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API

## Notes

- Decision (2026-12-27): I2 follows I1; its tested façade, not closure of future research, gates GUI.
- Risk: high — incorrect scheduling can skip observations or duplicate time. Extra check: independently review callback token invalidation and recovery evidence.
- Decision (2026-12-28): the owner confirmed 2.1 done and accepted closure of the epic after the I2 retrospective; the closure check passed against REQ-01..REQ-06, INV-1/INV-2/INV-3 and `Done when`, with desktop wiring and real Qt timer/paint/gesture residuals remaining in G1/G2 scope.
