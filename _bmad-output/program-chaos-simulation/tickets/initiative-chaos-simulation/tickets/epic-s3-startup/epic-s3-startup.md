---
type: epic
title: "S3 — Decode startup once"
parent: "initiative-chaos-simulation"
covers: ["CAP-14"]
invariants: ["INV-2", "INV-4"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s2-roles"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# S3 — Decode startup once

## Description

Unify startup decoding for the app and probe without changing the shipped configuration.

## Outcome

The desktop reads its existing settings once and preserves independent fallbacks.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-4 — Fixed run length:** The run shall hold at t = 10 until Stop or a new run.

## Requirements

- **REQ-01 — Decode:** The Qt-free decoder shall parse startup bytes with the architecture's accepted values and independent fallbacks.
- **REQ-02 — Read error:** IF reading fails, THEN the decoder shall discard partial input and return all fallbacks.
- **REQ-03 — Consumers:** The application and session probe shall share one startup read and decoder.
- **REQ-04 — Compatibility:** The owner shall retain test wrappers and pass the startup, session, Qt-free and desktop gates.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Read startup settings through one decoder | REQ-01, REQ-02, REQ-03, REQ-04 | INV-2, INV-4 | - |

## Done when

- All five legacy reader results match the new decoder on the startup gate inputs; the app, probe and config bytes remain unchanged in behavior.

## Boundaries

- Non-goal: saving AV or palette or implementing presets.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-14
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Startup configuration

## Notes

- Decision (2026-12-27): S3 follows S2 and switches the application and probe together.
- Decision (2026-12-28): the owner confirmed 11.1 done and accepted closure of the epic after the S3 retrospective; the startup decoder, app/probe sharing and Qt-free and desktop gates passed.
