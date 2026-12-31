---
type: epic
title: "G2 — Present the coherent session view"
parent: "initiative-gui"
covers: ["CAP-2"]
invariants: ["INV-1", "INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md"]
after: ["epic-g1-session-switch"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# G2 — Present the coherent session view

## Description

Route hit-tested input through interaction and render one session view while preserving existing UX.

## Outcome

The viewer sees the same camera, popups and rendered scene from a coherent frame.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The GUI shall use orthographic projection with shadows disabled.
- **INV-2 — Ownership:** The GUI shall send run changes through the interaction session.
- **INV-3 — Controls:** The viewer shall control camera and zoom in every run phase.

## Requirements

- **REQ-01 — Input:** The GUI shall translate hit-tested pointer and wheel events to interaction inputs.
- **REQ-02 — Camera:** The GUI shall project with the camera values returned by the session.
- **REQ-03 — Frame:** The GUI shall use the same snapshot and roles for hit testing, preview and painting.
- **REQ-04 — UX parity:** The GUI shall preserve the approved popup, palette, accessibility and rendering behavior.
- **REQ-05 — Verification:** The owner shall pass rendering, camera, popup, native, session, desktop and Qt-free gates after each switch.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Route input and paint through one view | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05 | INV-1, INV-2, INV-3 | - |

## Done when

- Input and rendering switches pass the independent behavior and native matrices without changing existing interactions.

## Boundaries

- Non-goal: new popup designs, new screens or GUI preset import.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md`, CAP-2
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`

## Notes

- Decision (2026-12-27): G2 follows G1 and switches input and presentation adapters with parity after each switch.
- Decision (2026-12-29): The owner waives separate human native observations for the story; automated native and other gates remain required. Record the waiver and unverified observations in the result before closure.
- Decision (2026-12-31): the owner accepted closure of the epic after the epic-g2-presentation retrospective; the closure check passed against REQ-01..REQ-05, INV-1..INV-3 and Done when, with the owner native-observation waiver and open retrospective/deferred items recorded.
