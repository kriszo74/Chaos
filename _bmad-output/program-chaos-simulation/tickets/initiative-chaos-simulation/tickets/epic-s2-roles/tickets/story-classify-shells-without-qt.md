---
id: 1
type: story
title: "Classify shells without Qt"
parent: "epic-s2-roles"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04"]
invariants: ["INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s1-geometry"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Classify shells without Qt

## Description

Move phase and shell roles out of Qt while keeping existing palette presentation.

## Requirements

- **REQ-01 — Source role:** The core shall return the architecture's source role for each frame and alternation setting.
- **REQ-02 — Shell roles:** The core shall return one ordered semantic role per shell without mutating geometry.
- **REQ-03 — Adapter:** The Qt adapter shall map those roles to the existing chosen and paired colors.
- **REQ-04 — Parity:** The owner shall pass the desktop and Qt-free gates before promotion.

## Invariants & Boundaries

- Binding invariants: `INV-2` motion, `INV-3` delay.
- Must not alter the emitted set or the palette.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-03 | S0 cases that combine classification and color | The Qt-free roles suite owns phase, hidden gaps and boundary counts; Qt checks verify color mapping and painted surfaces | Run the roles suite separately. Map each mixed assertion to its owner in the result. |
| REQ-01, REQ-02 | S1 frame/AV/N matrix and both flags independently varied | Exact ordered source and shell roles, including frames 60/61 | Compare with independent rules. |
| REQ-03 | N 1/2/5/10 at frame 600 | Chosen counts 10/15/30/55 when alternation on and display off; paired boundaries follow starting impulse when on | Run boundary and rendered-surface checks. |
| REQ-04 | Qt-free and desktop builds | All applicable tests pass | Run migration gates. |

Verify: Run the role, rendering, Qt-free and desktop gates in the migration plan.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s2-roles/epic-s2-roles.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Snapshot and emission

## Notes

- Risk: high — incorrect roles hide or miscolor physical observations. Extra check: a separate reviewer audits the boundary oracle and rehearsed role-adapter rollback.
