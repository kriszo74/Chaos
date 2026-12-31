---
id: 2
type: story
title: "Keep Simulation helpers internal"
parent: "epic-architecture-hardening"
covers: ["REQ-05", "REQ-06", "REQ-07", "REQ-12"]
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md"]
after: [1, "epic-shared-migration-verification"]
refined: true
hitl: true
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Keep Simulation helpers internal

## Description

Simulation exposes internal geometry and role helpers through public operation headers. Before implementation, the Simulation provider and affected Interaction and Tools consumer owners approve the change; the builder then limits the public boundary without changing classification results or removing independent tests.

## Requirements

- **REQ-05 — Geometry:** The Simulation public boundary shall hide `simulationGeometry` from external consumers.
- **REQ-05 — Roles:** The Simulation public boundary shall hide `sourceRole`, `shellRole` and `shellRoles` from external consumers.
- **REQ-06 — Classification:** The Simulation public boundary shall expose `classify` to its approved direct consumers.
- **REQ-07 — Behavior:** Simulation shall preserve the existing geometry, role, snapshot and classification results.
- **REQ-12 — Regression:** Consumer probes shall reject access to each hidden helper.

## Invariants & Boundaries

- Binding invariants: `INV-1`–`INV-5` — existing simulation and viewer behavior.
- Preserve the independently derived Simulation geometry and role coverage; do not weaken or remove checks to hide the helpers.

## Verification

| Case / ID | Input / condition | Expected output | Check |
| --- | --- | --- | --- |
| REQ-05, REQ-12 | Approved Interaction and Tools consumer include roots; each helper through `simulation.h` and direct headers | External helper access fails | Negative standalone consumer probes |
| REQ-06 | Approved direct consumer uses `classify` | Compiles, links and returns expected source and ordered shell roles | Positive consumer and classification tests |
| REQ-07 | Existing geometry, role, snapshot, Interaction and Tools cases | Independent expected results remain unchanged | Module suites and affected consumers |

Verify: run the Simulation, Interaction and Tools suites and the architecture guard fixture suite; retain negative and positive consumer results.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-architecture-hardening/epic-architecture-hardening.md`, Requirements
- audit — `_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md`, finding 1
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Public and internal headers and Parallel development and write protection

## Notes

- Risk: medium; a public API change can break consumers or undermine existing test coverage.
- Before implementation, obtain and record Simulation provider and affected Interaction and Tools consumer approval as required by the architecture contract; document compatibility, tests and rollback. Escalate if approval is unavailable.
- Trusted task scope must enumerate all code, test, scope record, result, deferred-work and operator bookkeeping paths before implementation. Follow the repository's full-suite and integration rules.
