---
type: epic
title: "Verify shared migration boundaries"
parent: "initiative-chaos-simulation"
covers: ["CAP-16"]
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s4-simulation"]
refined: true
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Verify shared migration boundaries

## Description

Integration and Simulation establish the guards and value boundary needed before parallel Tools and GUI migration, then verify the integrated prerequisites after Interaction isolates its façade.

## Outcome

The integrator can release T1, G1 and L1 only after one recorded integrated revision passes the architecture and behavior gates.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.
- **INV-4 — Fixed run length:** The run shall hold at t = 10 until Stop or a new run.
- **INV-5 — Viewer control:** The viewer shall control camera and zoom in every run phase.

## Requirements

- **REQ-01 — Guard policy:** The integration owner shall establish version-controlled architecture and task-scope checks and an explicit exception inventory.
- **REQ-02 — Guard proof:** The checks shall reject the forbidden graph, header, forward-declaration, missing-suite and out-of-scope change fixtures in the migration plan.
- **REQ-03 — Values:** The Simulation owner shall separate the approved observation values from operations and private headers.
- **REQ-04 — Compatibility:** The existing S4 snapshots and consumers shall pass after value isolation.
- **REQ-05 — Integrated gate:** The integration owner shall isolate the named test consumers and verify P1–P3 together before releasing T1, G1 and L1.
- **REQ-06 — Failure:** IF a required check fails or an exception is unapproved, THEN the integration owner shall keep all three starts blocked.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Guard architecture and task scope | REQ-01, REQ-02, REQ-06 | INV-1, INV-2, INV-3, INV-4, INV-5 |
| Isolate approved simulation values | REQ-03, REQ-04, REQ-06 | INV-2, INV-3, INV-4 |
| Prove integrated migration prerequisites | REQ-05, REQ-06 | INV-1, INV-2, INV-3, INV-4, INV-5 |

## Done when

- P1 and P2 checks pass; the P3 receipt is accepted; P4 passes the isolation matrix, guards and desktop gate on a recorded integrated revision.
- The program owner records the date, revision and evidence before clearing the P4 blockers in both the entry and story for each of T1, G1 and L1.

## Boundaries

- Non-goal: switching the live desktop writer or implementing Tools.
- Touch point: P3 façade isolation is owned by `initiative-interaction-engine`.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-16
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, AD-19, AD-22 and AD-23
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Shared prerequisites

## Notes

- Decision (2026-12-28): P1 → P2 → P3 → P4 uses the P2 and P3 story receipts across initiative boundaries; the Interaction initiative need not close.
- Decision (2026-12-28): P1 may hand its documented existing violations to P2 for correction, or be staged with P2 where broad exports prevent a clean initial scan. Passing checker fixtures and a recorded correction inventory permit P2 to proceed; only the full P4 pass releases T1 and G1.
- Decision (2026-12-29): The P4 proof also gates L1, as already specified in the migration plan. Verify and clear each affected entry and story together; a ready board row alone does not establish that both copies agree.
