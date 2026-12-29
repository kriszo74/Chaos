---
type: initiative
title: "Interaction engine"
parent: "program-chaos-simulation"
covers: ["INIT-02"]
okrs: []
sources: ["_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---

# Interaction engine

## Description

Extract the existing desktop input, camera, run intents and scheduling policy into a Qt-free session over the S4 simulation API.

## Outcome

The desktop can consume one tested coherent view and effects without owning simulation state or input policy.

## OKRs

No target OKRs are specified.

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| CAP-1 | I1 normalized input and camera | epic-i1-input-camera | - |
| CAP-2 | I2 session, scheduling and coherent presentation | epic-i2-session | - |
| CAP-3 | P3 isolated session façade and approved value sharing | epic-session-facade-isolation | - |

## Invariants

- **INV-1 — Single writer:** The simulation shall be the only writer of run state.
- **INV-2 — Time:** The session shall advance time only through explicit or due simulation commands.
- **INV-3 — Camera:** The viewer shall control camera and zoom in every run phase without changing simulation state.

## Done when

- I1 passes Qt-free input and camera parity tests.
- I2 passes scripted lifecycle, scheduling, stale callback and coherent-view tests using S4 fixtures.
- P3 publishes an isolated session façade and passes its reader and existing interaction parity tests.

## Boundaries

- Non-goal: scientific point interactions, new UI, Step and Qt event conversion.
- Touch point: S4 simulation API and fixtures — owner: `initiative-chaos-simulation`; desktop adapters — owner: `initiative-gui`.

## References

- parent — `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, Capabilities
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Interaction and GUI

## Notes

- Decision (2026-12-27): the existing initiative remains the simulation owner with seven historical epics; interaction, GUI and tools extraction belongs to the three new siblings. I1 requires S4; I2 requires I1; GUI requires I2, not completion of this initiative's future research.
- Decision (2026-12-27): the author explicitly requests I1 and I2 as phase epics. Coordinate shared build-file edits with the core owner and retest after merging concurrent tools changes; do not serialize the two workstreams.
- Model assignment: Astra 6.3 for architecture and decisive review; Terra 6.1 for medium-risk implementation and review; DeepSeek V4.1 Flash for bounded bulk implementation and tests. Sol is excluded, including fallback.
- Decision (2026-12-28): P3 waits for the accepted P2 story receipt, not closure of its containing shared-verification epic. P4 waits for the P3 receipt; neither requires closing this initiative.
