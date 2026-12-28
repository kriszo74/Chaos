---
type: epic
title: "I1 — Normalize input and camera"
parent: "initiative-interaction-engine"
covers: ["CAP-1"]
invariants: ["INV-1", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/initiative-interaction-engine.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# I1 — Normalize input and camera

## Description

Add a Qt-free input and camera policy after S4 without switching live desktop handling.

## Outcome

Scripted input produces the existing camera and popup intents without changing simulation state.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — Single writer:** The simulation shall be the only writer of run state.
- **INV-3 — Camera:** The viewer shall control camera and zoom in every run phase without changing simulation state.

## Requirements

- **REQ-01 — Inputs:** The interaction engine shall accept the plain pointer, wheel and hit-target values defined in the architecture.
- **REQ-02 — Gesture policy:** The interaction engine shall preserve source clicks, background drags, source drag threshold, cancellation and right-click intent.
- **REQ-03 — Camera:** The interaction engine shall calculate orientation and zoom using the existing camera rules.
- **REQ-04 — Isolation:** The interaction engine shall build and test without Qt or GUI headers.
- **REQ-05 — Compatibility:** The existing Qt gesture handler shall remain the live path until G2.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Replay pointer input and camera motion | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05 | INV-1, INV-3 | - |

## Done when

- Camera and input parity plus Qt-free and desktop gates pass; no live GUI switch occurs.

## Boundaries

- Non-goal: Qt hit testing, popup layout, Step or scientific interactions.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/initiative-interaction-engine.md`, CAP-1
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API

## Notes

- Decision (2026-12-27): I1 starts after S4 fixtures and keeps the Qt handler live until G2.
- Risk: high — a gesture regression can make camera or popup control unusable. Extra check: independently audit the event replay and rollback evidence.
- Decision (2026-12-28): the owner confirmed 1.1 done and accepted closure of the epic after the I1 retrospective; the closure check passed against REQ-01..REQ-05, INV-1/INV-3 and `Done when`, with Qt-only residuals remaining in I2/G2 scope.
