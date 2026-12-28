---
type: epic
title: "S4 — Publish simulation snapshots"
parent: "initiative-chaos-simulation"
covers: ["CAP-15"]
invariants: ["INV-2", "INV-3", "INV-4"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s3-startup"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# S4 — Publish simulation snapshots

## Description

Introduce the Qt-free simulation, schedule and owned observation boundary while the Qt clock remains the live desktop owner until G1.

## Outcome

Interaction and tools can run independent deterministic cases against a tested core.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.
- **INV-4 — Fixed run length:** The run shall hold at t = 10 until Stop or a new run.

## Requirements

- **REQ-01 — Commands:** The simulation shall implement the architecture's lifecycle, AV and resolution command outcomes.
- **REQ-02 — Snapshots:** The simulation shall publish complete owned snapshots that remain valid after later changes and producer destruction.
- **REQ-03 — Schedule:** The pure schedule shall calculate due frames and deadlines for both existing timing modes.
- **REQ-04 — Invalid inputs:** IF a command is invalid, THEN the simulation shall reject it without changing state or schedule.
- **REQ-05 — Compatibility:** The Qt clock shall remain the sole live desktop run owner until G1.
- **REQ-06 — Handoff:** The owner shall publish independent fixtures and pass state, schedule, geometry, role, desktop and Qt-free gates.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Run deterministic state and retain snapshots | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06 | INV-2, INV-3, INV-4 | - |

## Done when

- S4's public API and fixtures pass all applicable matrices and lifecycle traces; interaction and tools can start without switching the desktop writer.

## Boundaries

- Non-goal: enabling Step, changing the Qt live writer or introducing concurrency.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-15
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Simulation API and time

## Notes

- Decision (2026-12-27): S4 follows S3 and gates I1 and T1; the live ownership switch is G1.
- Decision (2026-12-28): the owner confirmed 12.1 done and accepted closure of the epic after the S4 retrospective; the closure check passed, DW-6 is resolved, and the Qt-free simulation API, schedule, owned snapshots, independent fixtures and Qt-free/desktop gates passed.
