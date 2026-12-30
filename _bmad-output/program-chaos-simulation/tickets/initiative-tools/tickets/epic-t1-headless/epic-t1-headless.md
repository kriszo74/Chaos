---
type: epic
title: "T1 — Run a headless case"
parent: "initiative-tools"
covers: ["CAP-1"]
invariants: ["INV-1", "INV-2"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-tools/initiative-tools.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
refined: true
status: done
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# T1 — Run a headless case

## Description

Provide a typed Tools library and a thin CLI over S4.

## Outcome

A researcher runs an explicit case without Qt or desktop state.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — Isolation:** The tools shall execute without Qt, a display or interaction-engine dependencies.
- **INV-2 — Explicit inputs:** The tools shall not read or write desktop settings implicitly.

## Requirements

- **REQ-01 — Explicit run:** The runner shall execute an explicit case against a fresh production simulation.
- **REQ-02 — Output:** The CLI shall produce a versioned machine-readable report with separate diagnostics.
- **REQ-03 — Invalid input:** IF the case is invalid, THEN the CLI shall report an error and exit 2 without running it.
- **REQ-04 — Independent build:** The CLI shall build and run with GUI disabled and with testing both enabled and disabled.
- **REQ-05 — Compatibility:** The owner shall pass the desktop and Qt-free tools gates before promotion.
- **REQ-06 — Library:** The Tools library shall accept an explicit typed case and return a typed result or diagnostics without invoking the CLI.
- **REQ-07 — Adapter:** The CLI shall translate input and serialize the library result without implementing a second runner.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Run one explicit headless case | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07 | INV-1, INV-2 | - |

## Done when

- The reference case runs without Qt, display or desktop config and returns 0; invalid input returns 2.
- A direct C++ caller and the CLI agree on the reference case with testing enabled and disabled.

## Boundaries

- Non-goal: durable storage, GUI preset import or duplicate physics.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-tools/initiative-tools.md`, CAP-1
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Presets, parameter database and test engine

## Notes

- Decision (2026-12-27): T1 starts after S4 and may run in parallel with I1.
- Decision (2026-12-28): P4 additionally gates T1; the typed library is shared by the CLI and future GUI adapters.
- Decision (2026-12-29): T1 requires both the P4 integrated proof and the 13.4 test-documentation split before start.
