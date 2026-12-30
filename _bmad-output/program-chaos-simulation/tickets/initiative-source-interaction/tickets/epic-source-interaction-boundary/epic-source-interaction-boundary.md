---
type: epic
title: "Establish the source-interaction boundary"
parent: "initiative-source-interaction"
covers: ["CAP-1"]
invariants: ["INV-1", "INV-2"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/initiative-source-interaction.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Establish the source-interaction boundary

## Description

Establish L1 as an independent Qt-free target with a minimal public boundary and its own test.

## Outcome

The Simulation owner can consume an independently verified module boundary without adopting a scientific law.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — Independence:** The source-interaction module shall not depend on other Chaos modules or Qt.
- **INV-2 — State ownership:** The simulation shall be the only writer of run state.

## Requirements

- **REQ-01 — Independent target:** The build shall provide a Qt-free source-interaction target with no other Chaos dependency.
- **REQ-02 — Boundary:** The module shall expose a minimal public boundary without introducing a scientific model or payload.
- **REQ-03 — Isolation:** The target shall build and its public boundary shall compile with no other Chaos module.
- **REQ-04 — Module test:** The source-interaction module shall provide and pass its own independent test.
- **REQ-05 — Reverse edge:** The architecture checks shall reject a reverse model dependency.
- **REQ-06 — Handoff:** The owner shall record the accepted target and isolation evidence for Simulation's L2 parity work.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Establish an independent model boundary | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06 | INV-1, INV-2 |

## Done when

- The target, its public surface and its own test compile and run without Qt or any other Chaos module.
- A reverse include or link fails the architecture checks.

## Boundaries

- Non-goal: implementing a model, fictitious payload, registry or scientific law.
- Touch point: Simulation owns the later no-interaction parity proof.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/initiative-source-interaction.md`, CAP-1
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Source Interaction contract
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Independent follow-ups

## Notes

- Decision (2026-12-29): The program owner recorded the P4 (13.3) and 13.4 receipts and cleared the L1 entry and story gate; L1 may start.
- Decision (2026-12-28): Integration reserves root registration; the Source Interaction owner supplies the independent target and test.
- Decision (2026-12-29): L1 requires both the P4 integrated proof and the 13.4 test-documentation split before start.
- Decision (2026-12-30): the owner accepted closure of the epic after the epic-source-interaction-boundary retrospective; the closure check passed against REQ-01..REQ-06, INV-1/INV-2 and Done when, with DW-1 and the retrospective follow-ups open.
