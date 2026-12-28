---
id: 2
type: story
title: "Isolate approved simulation values"
parent: epic-shared-migration-verification
covers: [REQ-03, REQ-04, REQ-06]
invariants: [INV-2, INV-3, INV-4]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md]
after: [1, epic-s4-simulation]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Isolate approved simulation values

## Description

Using P1's violation and correction inventory, consumers receive approved Simulation observation values without gaining access to operations or private implementation.

## Requirements

- **REQ-03 — Values:** The Simulation owner shall expose the approved observation values in a data-only include root.
- **REQ-03 — Complete value set:** The Simulation owner shall preserve each approved value definition listed in the architecture's public-header contract.
- **REQ-03 — Operations:** The value include closure shall exclude Simulation commands, validation, classification, startup parsing and schedules.
- **REQ-03 — Ownership:** The value include closure shall not expose mutable aliases to live state.
- **REQ-04 — Consumers:** Existing S4 snapshots and their consumers shall preserve their observable behavior after relocation.
- **REQ-04 — Proposal:** Before implementing a shared contract change, the provider shall document affected consumers, semantics, compatibility, tests and rollback.
- **REQ-04 — Provider approval:** Before implementation, the provider owner shall approve the shared contract change.
- **REQ-04 — Consumer approval:** Before implementation, affected consumer owners shall approve the shared contract change.
- **REQ-04 — Architecture approval:** IF the shared contract change alters the architecture, THEN the architecture owner shall approve it before implementation.
- **REQ-06 — Failure:** IF isolation or compatibility fails, THEN the owner shall retain the previous definitions and keep downstream starts blocked.

## Invariants & Boundaries

- Binding invariants: `INV-2` moving source, `INV-3` distance as delay, `INV-4` held endpoint.
- Preserve the desktop writer and existing value semantics; this story does not switch the GUI to the Interaction session.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-03 | Approved value set and independent consumer | Values compile without operational headers or private include closure | Compile the data-only surface and run transitive-operation and private-header negative checks. |
| REQ-03 | Every type listed in the architecture's approved value set | Each type remains present with its existing definition; every public header compiles independently | Compare all listed types against the baseline and compile each public header as a consumer. |
| REQ-04 | S4 snapshots, consumers and retained copies | Existing geometry, roles and lifetime behavior remain unchanged | Run S4 fixture matrices and affected consumers; compare independent expectations. |
| REQ-04 | Proposed shared contract change | Provider and affected consumers approve semantics, compatibility, tests and rollback before implementation; architectural changes also have architecture approval | Inspect the dated proposal and approvals in the implementation record. |
| REQ-06 | A forbidden operational declaration leaks through values | Check fails and T1/G1 stay blocked | Run checker negative fixture and inspect both gate entries. |
| REQ-06 | A failed value-header relocation | Previous definitions and their matching includes are restored together; consumers build again | Rehearse the rollback on an isolated candidate without disturbing unrelated work. |
| REQ-04 | P2 completes | The accepted revision and verification are available to P3 | Record the P2 receipt and identify affected consumers. |

Verify: Run the P2 value-isolation and affected Simulation/desktop gates from the migration plan.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/epic-shared-migration-verification.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Public and internal headers
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Shared prerequisites

## Notes

- Risk: high — a value header can leak operations or change shared semantics. A separate reviewer inspects the consumer closure and P3 handoff evidence.
