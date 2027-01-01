---
type: epic
title: "Harden audited architecture boundaries"
parent: "initiative-chaos-simulation"
covers: ["CAP-19"]
okrs: []
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-shared-migration-verification"]
refined: true
status: done
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Harden audited architecture boundaries

## Description

Integration and Simulation address the four findings in the five-module audit, preserving behavior while strengthening the public boundary and its verification.

## Outcome

The integrator can rely on module isolation results and detect the audited boundary violations before accepting changes.

## OKRs

No numeric target OKRs are specified.

## Invariants

- **INV-1 — View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.
- **INV-4 — Fixed run length:** The run shall hold at t = 10 until Stop or a new run.
- **INV-5 — Viewer control:** The viewer shall control camera and zoom in every run phase.

## Requirements

- **REQ-01 — Missing results:** IF a required isolation case has no result, THEN the isolation matrix shall fail the row.
- **REQ-02 — Skips:** IF a required isolation case is skipped or disabled, THEN the isolation matrix shall fail the row.
- **REQ-03 — Duplicate results:** IF a required isolation case has duplicate results, THEN the isolation matrix shall fail the row.
- **REQ-04 — Passing results:** WHEN every expected isolation case passes exactly once, the isolation matrix shall report the verified case count.
- **REQ-05 — Internal helpers:** The Simulation boundary shall prevent consumers from accessing its geometry and role helper declarations.
- **REQ-06 — Classification:** The Simulation boundary shall retain the approved `classify` operation for its direct consumers.
- **REQ-07 — Preservation:** The Simulation boundary shall preserve the existing geometry, role, snapshot and classification behavior.
- **REQ-08 — SQLite ownership:** IF a production module other than Tools directly links SQLite, THEN the architecture guard shall reject the dependency.
- **REQ-09 — SQLite availability:** The architecture guard shall allow the approved Tools SQLite dependency.
- **REQ-10 — Required suite:** IF the parameter-definitions I/O suite is missing, THEN the architecture guard shall report the missing suite.
- **REQ-11 — Required suite consistency:** The architecture guard fixtures shall compare policy-required Qt-free suite names excluding `chaos-architecture-guards` with the union of active Qt-free isolation-row suite names.
- **REQ-13 — Drift rejection:** IF either set contains a name absent from the other, THEN the guard fixtures shall report the discrepancy.
- **REQ-12 — Regression evidence:** The owner shall retain automated negative regression cases for each audited failure mode.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Detect incomplete isolation results | REQ-01, REQ-02, REQ-03, REQ-04, REQ-12 | INV-1–INV-5 |
| Keep Simulation helpers internal | REQ-05, REQ-06, REQ-07, REQ-12 | INV-1–INV-5 |
| Guard SQLite and required suites | REQ-08, REQ-09, REQ-10, REQ-11, REQ-12, REQ-13 | INV-1–INV-5 |

## Done when

- All four audit findings have automated positive and negative regression evidence on the final candidate.
- The architecture guards and all five isolation rows pass with actual case outcomes recorded and no unexplained skipped, disabled, missing or duplicate cases.
- The full desktop suite passes on the final code state under the repository's single-run policy, with zero skipped CTest cases and zero skipped QTest cases evidenced separately from the same run.
- The final story owns the integrated guard, five-row isolation and full-desktop evidence on the final candidate; where the orchestrator owns the full run, its verify log supplies the receipt.
- Approved public consumers continue to compile and runtime behavior remains covered by the existing module and desktop suites.

## Boundaries

- Non-goal: implement a source interaction model, new GUI features or new scientific behavior.
- Non-goal: claim migration acceptance or replace the separate optimized-revision G3/T3, joint desktop/CLI, native and serial-versus-parallel evidence.
- Touch point: Simulation test owners coordinate helper coverage; Integration owns shared architecture policy and isolation tooling.
- Feature branches record root policy-document proposals in the story result or deferred-work ledger; only their owners adjudicate changes on main.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-19 and Invariants
- audit — `_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md`, Findings
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, AD-12, AD-19, AD-22 and Public and internal headers
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Required isolation matrix

## Notes

- Decision (2026-12-31): The author approved three ordered stories: isolation outcomes first, Simulation helper boundary second, and SQLite plus required-suite guards third.
- Decision (2026-12-31): Serialize the shared verification lane; the last story consumes the reliable matrix and the completed Simulation boundary, and owns final integrated evidence.
- Decision (2026-12-31): Do not add plan checkpoints to unattended stories; the Simulation API change still requires provider and affected consumer approval before implementation.
- Decision (2026-12-31): The accepted parameter-definitions story and its registered I/O follow-up are existing inputs, not a new whole-epic closure gate. The program owner accepted them in the program record; the predecessor epic's status is unset and is not changed here.
- Decision (2026-12-31): The final architecture gate is not a waiver or substitute for the separately required migration acceptance proofs.
- Decision (2027-01-01): Closed after the closure check and owner confirmation. Executed evidence at candidate `7b060a7ec783a20c6aada85128703304c0d1348e`: `tests/architecture/verify-full-desktop.sh` passed 25/25 CTest cases and all 8 QTest suites with 0 skipped (JUnit/LastTest/revision artifacts in `build/space-view/Testing/`); `tests/architecture/run-isolation-matrix.sh` passed all five rows with 7+3+4+1+9 = 24 verified suites; 16.2 was accepted and closed at `842a3c7` under the recorded 2027-01-01 owner approval. All three stories are `done` and `tickets.py trace` is clean.
