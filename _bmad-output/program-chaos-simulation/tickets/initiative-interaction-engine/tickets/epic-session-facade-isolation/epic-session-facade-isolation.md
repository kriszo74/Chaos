---
type: epic
title: "Isolate the session facade"
parent: "initiative-interaction-engine"
covers: ["CAP-3"]
invariants: ["INV-1", "INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/initiative-interaction-engine.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-i2-session"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Isolate the session facade

## Description

Publish the P3 Interaction façade and propagate only approved Simulation observation values, without broad source exports.

## Outcome

A GUI consumer reads a coherent `FrameView` and startup result through Interaction without gaining access to Simulation operations.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — Single writer:** The simulation shall be the only writer of run state.
- **INV-2 — Time:** The session shall advance time only through explicit or due simulation commands.
- **INV-3 — Camera:** The viewer shall control camera and zoom in every run phase without changing simulation state.

## Requirements

- **REQ-01 — Facade:** The Interaction module shall publish its session façade through its approved public include root.
- **REQ-02 — Values:** The façade shall propagate only the approved P2 observation values required by its contract.
- **REQ-03 — Encapsulation:** The façade shall hide the live Simulation instance and gesture policy from GUI production consumers.
- **REQ-04 — Compatibility:** The owner shall retain I1–I2 traces, scheduling tokens and diagnostics after isolation.
- **REQ-05 — Reader:** A consumer shall read the frame view and startup result through the façade without importing Simulation operations.
- **REQ-06 — Handoff:** The owner shall record the P3 reader proof and passing interaction and desktop checks for P4.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Publish the isolated session facade | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06 | INV-1, INV-2, INV-3 |

## Done when

- The isolated reader compiles through the façade alone; retained copies cannot mutate the live run.
- I1–I2 traces, tokens, diagnostics, Qt tests and direct-access negative checks pass.

## Boundaries

- Non-goal: switching the live desktop writer or moving GUI files.
- Touch point: Simulation owns the P2 value definitions; Integration owns P4.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/initiative-interaction-engine.md`, CAP-3
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Public and internal headers
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Shared prerequisites

## Notes

- Decision (2026-12-29): The program owner accepted the P2 value isolation and its verification (story 13.2 done and operator-confirmed in commit `9f6fbff`; P2 receipt in its result); P3 starts from that accepted receipt.
- Decision (2026-12-28): P3 accepts the P2 story receipt and sends its reader and parity evidence to P4; neither handoff requires closure of its containing initiative.
- Decision (2027-01-01): Reconciled the epic status with the [program owner's 2026-12-29 acceptance](../../../../program-chaos-simulation.md#notes) at `8725118`. The [reader and isolation proof](tickets/story-publish-the-isolated-session-facade-result.md) and [accepted retrospective](epic-session-facade-isolation-retrospective.md#verdict) cover REQ-01 through REQ-06, all three invariants and the completion criteria. The linked reader used only the approved public headers, retained values stayed independent, and 10/10 Qt-free and 12/12 desktop cases passed.
