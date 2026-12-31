---
type: epic
title: "Prove disabled-interaction parity"
parent: "initiative-chaos-simulation"
covers: ["CAP-18"]
invariants: ["INV-2", "INV-3", "INV-4"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-shared-migration-verification"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# Prove disabled-interaction parity

## Description

After the independent L1 boundary is accepted, verify Simulation's unchanged no-interaction path.

## Outcome

The reference simulation remains reproducible without evaluating a source-interaction model.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.
- **INV-4 — Fixed run length:** The run shall hold at t = 10 until Stop or a new run.

## Requirements

- **REQ-01 — Disabled path:** Simulation shall skip model evaluation when source interactions are disabled.
- **REQ-02 — Reference parity:** The disabled path shall preserve phases, frames, revisions, source, ordered waves and roles against S4.
- **REQ-03 — Session parity:** The disabled path shall preserve the I2 replay including the initial `SetAv(0.5)` revision offset.
- **REQ-04 — Acceptance:** The Simulation owner shall record independent matrix and replay evidence before joint migration acceptance.
- **REQ-05 — Failure:** IF parity fails, THEN the owner shall retain or restore the green single-source path.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Preserve the disabled-interaction reference run | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05 | INV-2, INV-3, INV-4 |

## Done when

- The S4 matrix and I2 replay match phases, frames, revisions, source, ordered waves and roles with zero unexplained differences, including the initial `SetAv(0.5)` revision offset.

## Boundaries

- Non-goal: model evaluation, scientific laws or changes to the reference calculation.
- Touch point: Source Interaction owns the independent L1 boundary.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-18
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Independent follow-ups

## Notes

- Decision (2026-12-31): The L1 operator confirmation recorded on 2026-12-30 confirms program owner acceptance of candidate `fb562c115d07955d0cc27f81b406117d43ad18e9` and its independent boundary evidence, the Integration decision and separate reviewer inspection. The L1 evidence start gate is cleared. Evidence: `_bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/tickets/epic-source-interaction-boundary/tickets/story-establish-an-independent-model-boundary-result.md`, L1 handoff receipt and Operator Confirmation.
- Decision (2026-12-31): the owner accepted closure of the epic after the epic-disabled-interaction-parity retrospective; the closure check passed against REQ-01..REQ-05, INV-2..INV-4 and Done when, with the accepted-with-open-items retrospective open items (stale post-confirm approval wording and the remaining pre-existing deferred items) recorded; story 15.1 provided the L2 parity evidence and the integrated joint proof passed at `e77f252`.
