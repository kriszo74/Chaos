---
type: epic
title: "S2 — Extract pure display roles"
parent: "initiative-chaos-simulation"
covers: ["CAP-13"]
invariants: ["INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s1-geometry"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# S2 — Extract pure display roles

## Description

Extract source and shell classification into pure semantic roles; retain Qt color mapping at the edge.

## Outcome

The existing desktop keeps its colors while future consumers can classify geometry without Qt.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.

## Requirements

- **REQ-01 — Source role:** The core shall classify the source by the frame and alternation setting.
- **REQ-02 — Shell roles:** The core shall classify each ordered shell by emission index, N and both display flags.
- **REQ-03 — Color adapter:** The existing Qt adapter shall map semantic roles to the existing palette without changing geometry.
- **REQ-04 — Parity:** The owner shall pass the independent role, rendering, desktop and Qt-free gates.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Classify shells without Qt | REQ-01, REQ-02, REQ-03, REQ-04 | INV-2, INV-3 | - |

## Done when

- Every frame and flag combination matches the independent role matrix and the existing desktop remains green.

## Boundaries

- Non-goal: changing the palette, geometry or live clock.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-13
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Snapshot and emission

## Notes

- Decision (2026-12-27): S2 follows S1 and retains one Qt role-to-color adapter.
- Decision (2026-12-27): the owner confirmed 10.1 done and accepted closure of the epic after the 10.1 retrospective; the independent role matrix, rendered checks and Qt-free and desktop gates passed.
