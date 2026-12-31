---
id: 3
type: story
title: "Guard SQLite and required suites"
parent: "epic-architecture-hardening"
covers: ["REQ-08", "REQ-09", "REQ-10", "REQ-11", "REQ-12", "REQ-13"]
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md"]
after: [2, "epic-shared-migration-verification"]
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Guard SQLite and required suites

## Description

Integration needs the architecture guard to detect forbidden SQLite dependencies and the missing parameter I/O suite. Keep permitted Tools storage working and guard the relationship between the required suite inventories.

## Requirements

- **REQ-08 — SQLite:** IF a production module other than Tools directly links SQLite, THEN the architecture guard shall reject the dependency.
- **REQ-09 — Tools:** The architecture guard shall allow the approved Tools SQLite dependency.
- **REQ-10 — Missing I/O suite:** IF the parameter-definitions I/O suite is absent, THEN the architecture guard shall report it as missing.
- **REQ-11 — Inventory scope:** The guard fixtures shall compare policy-required Qt-free suite names excluding `chaos-architecture-guards` with the union of active Qt-free isolation-row suite names.
- **REQ-13 — Inventory drift:** IF either inventory has a name absent from the other, THEN the guard fixtures shall fail with the discrepancy.
- **REQ-12 — Regression:** The guard fixtures shall reject the two audited failure modes.

## Invariants & Boundaries

- Binding invariants: `INV-1`–`INV-5` — existing simulation and viewer behavior.
- Do not reject the legitimate final transitive link closure of static libraries as a direct API edge.

## Verification

| Case / ID | Input / condition | Expected output | Check |
| --- | --- | --- | --- |
| REQ-08, REQ-12 | SQLite dependency in a non-Tools production target, including direct library, package target and runtime alias forms | Guard rejects the direct dependency | Negative fixtures |
| REQ-09 | Existing Tools SQLite dependency | Guard and Tools build pass | Positive fixture and module build |
| REQ-10, REQ-12 | Rename or remove parameter I/O registration | Guard reports missing suite | Negative fixture |
| REQ-11, REQ-13 | Add an unmatched name to each side in turn | Fixture reports each discrepancy | Negative and matching positive fixtures |
| REQ-08–09 | Fresh desktop build with Tools disabled | No SQLite discovery or SQLite link dependency | Build and link inspection |

Verify: `python3 tests/architecture/test_guards.py --root .`; run the Tools-off build, required isolation matrix and final desktop gate with per-case evidence.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-architecture-hardening/epic-architecture-hardening.md`, Requirements
- audit — `_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md`, findings 3 and 4
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Stack and Automated boundary checks

## Notes

- Risk: medium; missing guard coverage can admit a dependency or silently remove required verification.
- Trusted task scope must enumerate all code, test, scope record, result, deferred-work and operator bookkeeping paths before implementation. Follow the repository's full-suite and integration rules; record any extra epic-level evidence as an executable orchestrator check or explicit operator gate.
- On the final candidate, record guard and all five isolation-row outcomes. Configure the orchestrator's single full-desktop run to preserve detailed output from that same run, such as a verified fresh `build/space-view/Testing/Temporary/LastTest.log` captured before any later CTest invocation overwrites it; inspect and record CTest case statuses and each QTest suite's own skip totals separately. Check evidence completeness and revision; missing, truncated or ambiguous detail blocks acceptance. If the configured orchestrator cannot execute and preserve these checks, stop for an explicit operator gate before marking done. Do not run a duplicate full suite in the dev session.
- The parameter I/O suite was accepted as an existing input by the program owner in `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, Notes, decision 2026-12-31; the predecessor epic's unset closure status is not a new whole-epic gate.
