---
type: epic
status: done
title: "G1 — Switch desktop state to session"
parent: "initiative-gui"
covers: ["CAP-1"]
invariants: ["INV-1", "INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md"]
after: []
refined: true
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# G1 — Switch desktop state to session

## Description

Switch startup, lifecycle, AV and N together to the tested I2 session.

## Outcome

The desktop and probe use one authoritative session while retaining existing controls and timing.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The GUI shall use orthographic projection with shadows disabled.
- **INV-2 — Ownership:** The GUI shall send run changes through the interaction session.
- **INV-3 — Controls:** The viewer shall control camera and zoom in every run phase.

## Requirements

- **REQ-01 — Startup:** The app and probe shall open the session with the existing startup bytes or read error.
- **REQ-02 — Writer switch:** The GUI shall dispatch lifecycle, AV and N changes through the session as one ownership switch.
- **REQ-03 — Timing:** The Qt edge shall adapt the session's timer and paint effects without a second live writer or timer.
- **REQ-04 — Presentation:** The existing render getters shall consume one coherent session view.
- **REQ-05 — Verification:** The owner shall pass startup, lifecycle, timing, desktop, native and Qt-free gates.
- **REQ-06 — Isolated fixtures:** The tests shall use constructed views or fresh sessions without changing a live run behind the session.
- **REQ-07 — Recovery rehearsal:** Before the writer switch, the owner shall rehearse the previous green revision in an isolated checkout with a fresh build and affected gates.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Run the desktop through the session | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07 | INV-1, INV-2, INV-3 | - |

## Done when

- One writer and at most one armed timer remain; both timing modes, probe and native desktop parity pass.

## Boundaries

- Non-goal: changing popup layout, Step, preset import or scientific interactions.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md`, CAP-1
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`

## Notes

- Decision (2026-12-27): G1 requires the tested I2 façade and switches all run-state ownership together.
- Decision (2026-12-29): G1 requires both the P4 integrated proof and the 13.4 test-documentation split before start.
- Decision (2026-12-29): The owner accepted the automated evidence and waived the separate human native inspection of the switched build. G1 is closed with the unverified observations and evidence limits recorded in its retrospective and story result; the waiver is not a passing observation.
