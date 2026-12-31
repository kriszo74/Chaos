---
type: epic
title: "G3 — Remove transitional desktop writes"
parent: "initiative-gui"
covers: ["CAP-3"]
invariants: ["INV-1", "INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md"]
after: ["epic-g2-presentation"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# G3 — Remove transitional desktop writes

## Description

Remove compatibility writers only after consumers and synthetic test setups use supported adapters.

## Outcome

The desktop follows the five-module dependency graph with preserved behavior.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The GUI shall use orthographic projection with shadows disabled.
- **INV-2 — Ownership:** The GUI shall send run changes through the interaction session.
- **INV-3 — Controls:** The viewer shall control camera and zoom in every run phase.

## Requirements

- **REQ-01 — Test fixtures:** The tests shall use isolated synthetic view or fresh-session fixtures instead of live state writers.
- **REQ-02 — Remove bridge:** The GUI shall remove legacy frame and phase writes and direct production simulation access.
- **REQ-03 — Caller proof:** The owner shall verify no production caller remains before removing each adapter.
- **REQ-04 — Recovery:** The owner shall rehearse the previous green revision before deleting an adapter.
- **REQ-05 — Gates:** The owner shall pass fresh desktop, Qt-free, behavior and native gates with the final dependency graph.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Remove legacy writers after parity | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05 | INV-1, INV-2, INV-3 | - |

## Done when

- No forbidden production include or link remains; native and both DPR suites pass.
- Local G3 can close independently; the program owns the later joint G3/T3 proof after both local gates.

## Boundaries

- Non-goal: scientific research, Step or GUI preset import.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md`, CAP-3
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Coexistence and backfill and Tools gate

## Notes

- Decision (2026-12-27): G3 follows G2; the joint comparison belongs to program acceptance after both local gates on the same revision. This supersedes draft REQ-06 and avoids a circular closure or GUI-to-tools dependency.
- Decision (2026-12-29): The owner waives separate human native observations for the story, including the recovery rehearsal; automated native and other gates remain required. Record the waiver and unverified observations in the result before closure.
- Decision (2026-12-31): the owner accepted closure of the epic after the epic-g3-cleanup retrospective; the closure check passed against REQ-01..REQ-05, INV-1..INV-3 and Done when, with the owner native-observation waiver and open retrospective/deferred items (DW-1, DW-3, DW-5 and pending proposals) recorded.
