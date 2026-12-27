---
id: 1
type: story
title: "Extract geometry behind the desktop helper"
parent: "epic-s1-geometry"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04"]
invariants: ["INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s0-baseline"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Extract geometry behind the desktop helper

## Description

Extract the existing geometry while keeping the desktop helper and launch path usable.

## Requirements

- **REQ-01 — Geometry:** The core shall return ordered shells with positive radius and the source position specified by the architecture.
- **REQ-02 — Compatibility:** The desktop helper shall forward to the pure geometry implementation.
- **REQ-03 — Qt-free build:** The core test shall build and run with Qt discovery disabled.
- **REQ-04 — Parity:** The owner shall run the full desktop gate before promotion.

## Invariants & Boundaries

- Binding invariants: `INV-2` motion, `INV-3` delay.
- Must not switch the live clock or alter display roles.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-03 | S0 geometry cases | The independently runnable simulation geometry suite owns the full matrix; desktop checks still exercise the forwarding adapter and projection | Record case-to-suite mappings and the focused run command. Keep both desktop runs intact. |
| REQ-01, REQ-02 | Frames 0–600, AV 0/0.5/1/2/7.25, N 1/2/5/10 | Exact indices and counts; doubles within 1e-9; no zero radii | Compare both paths with independently derived equations. |
| REQ-03 | GUI off, Qt discovery disabled | Pure build and CTest pass | Run the Qt-free build gate. |
| REQ-04 | Recorded green predecessor | Desktop build and both DPR suites pass; config unchanged | Run desktop gate. |

Verify: Run the migration plan's geometry, Qt-free and desktop gates.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s1-geometry/epic-s1-geometry.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Snapshot and emission

## Notes

- Risk: high — incorrect geometry corrupts every consumer. Extra check: a separate reviewer audits the independent equation fixture and confirms the adapter rollback rehearsal.
