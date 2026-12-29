---
type: initiative
title: "Source Interaction"
parent: "program-chaos-simulation"
covers: ["INIT-05"]
okrs: []
sources: ["_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Source Interaction

## Description

Establish the independent Qt-free boundary for future scientific source-interaction calculations.

## Outcome

Simulation can retain the no-interaction reference path while a separately testable scientific-calculation module has a defined owner.

## OKRs

No target OKRs are specified.

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| CAP-1 | L1 independent source-interaction target and boundary | epic-source-interaction-boundary | - |

## Invariants

- **INV-1 — Independence:** The source-interaction module shall not depend on other Chaos modules or Qt.
- **INV-2 — State ownership:** The simulation shall be the only writer of run state.

## Done when

- The independent target and its public boundary build and pass their own tests without other Chaos modules or Qt.
- The module introduces no scientific law, model registry or fictitious model.

## Boundaries

- Non-goal: choosing or implementing a scientific interaction law or history-dependent behavior.
- Touch point: Simulation is the sole production consumer; the Simulation owner verifies no-interaction parity.

## References

- parent — `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, INIT-05
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Source Interaction contract
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Independent follow-ups

## Notes

- Decision (2026-12-28): The author approved L1 after the integrated P4 proof; L2 parity belongs to Simulation and gates joint acceptance, not independent T1 or G1 starts.
- Decision (2026-12-29): The 13.4 test-documentation split joins P4 as an L1 start prerequisite; P4 alone does not release L1.
