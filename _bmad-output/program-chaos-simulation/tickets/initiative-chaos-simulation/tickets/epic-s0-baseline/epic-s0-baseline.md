---
type: epic
title: "S0 — Record the migration baseline"
parent: "initiative-chaos-simulation"
covers: ["CAP-11"]
okrs: []
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-alternating-existence"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---

# S0 — Record the migration baseline

## Description

Record a reproducible green predecessor before moving any responsibility.

## Outcome

The migration owner can identify the baseline and compare later changes against independent observations.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.
- **INV-4 — Fixed run length:** The run shall hold at t = 10 until Stop or a new run.
- **INV-5 — Viewer control:** The viewer shall control camera and zoom in every phase.

## Requirements

- **REQ-01 — Desktop baseline:** The owner shall record the revision and the full desktop gate results in migration-plan order.
- **REQ-01 — Test inventory:** The owner shall record the baseline coverage map and timings for comparison after migration.
- **REQ-02 — Native baseline:** The owner shall record each native GUI gate observation on an uncontended display.
- **REQ-03 — Fixtures:** The owner shall record independent frame, role and input-event expectations before extracting the corresponding rules.
- **REQ-04 — Failure:** IF a required baseline gate fails or is unavailable, THEN the owner shall stop extraction and record the discrepancy.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Capture the green desktop baseline | REQ-01, REQ-02, REQ-03, REQ-04 | INV-1, INV-2, INV-3, INV-4, INV-5 | - |

## Done when

- The desktop and native gates pass and independent fixtures, startup bytes and predecessor revision are recorded; unexplained failures block S1.
- The test inventory covers every executed case, identifies candidate overlaps and records reproducible timings for both scale factors.

## Boundaries

- Non-goal: changing behavior or extracting code.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-11
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Desktop gate and Native GUI gate

## Notes

- Decision (2026-12-27): S0 precedes S1 because extraction requires a recorded green predecessor; the author explicitly requested phase epics.
- Decision (2026-12-27): the owner confirmed 8.1 done and accepted closure of the epic; both desktop offscreen suites, native focused xcb tests and the automated real-app X11 observation passed, the human visual inspection is not recorded, and S1 proceeds from this baseline with the recorded 8.1 evidence.
