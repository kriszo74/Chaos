---
type: epic
title: "S1 — Extract Qt-free geometry"
parent: "initiative-chaos-simulation"
covers: ["CAP-12"]
invariants: ["INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s0-baseline"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# S1 — Extract Qt-free geometry

## Description

Introduce pure geometry behind the compatible desktop helper without changing the app.

## Outcome

Independent consumers can calculate the current emission geometry without Qt.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.

## Requirements

- **REQ-01 — Pure geometry:** The core shall calculate the source and ordered positive-radius shells using the architecture equations.
- **REQ-02 — Compatibility:** The existing desktop helper shall return the same geometry through the pure implementation.
- **REQ-03 — Qt-free build:** The core and its tests shall configure and build with GUI and Qt discovery disabled.
- **REQ-04 — Parity gate:** The owner shall pass the desktop and geometry gates against independent expectations before promotion.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Extract geometry behind the desktop helper | REQ-01, REQ-02, REQ-03, REQ-04 | INV-2, INV-3 | - |

## Done when

- The independent frame/AV/N matrix and Qt-free and desktop gates pass; the helper remains compatible.

## Boundaries

- Non-goal: changing source or shell display roles, the live clock or GUI behavior.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-12
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Simulation core and Behavior gates

## Notes

- Decision (2026-12-27): S1 follows S0 and retains the old helper as a compatibility adapter.
