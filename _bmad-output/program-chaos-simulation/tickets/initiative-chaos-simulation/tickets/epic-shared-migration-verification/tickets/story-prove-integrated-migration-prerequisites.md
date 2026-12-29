---
id: 3
type: story
title: "Prove integrated migration prerequisites"
parent: epic-shared-migration-verification
covers: [REQ-05, REQ-06]
invariants: [INV-1, INV-2, INV-3, INV-4, INV-5]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md]
after: [2, epic-s4-simulation]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Prove integrated migration prerequisites

## Description

Integration proves the guarded, isolated P1–P3 candidate before releasing the GUI, Tools and Source Interaction starts.

## Requirements

- **REQ-05 — Test consumers:** The integration owner shall isolate the named test-only consumers without dropping their assertions.
- **REQ-05 — Production build:** The owner shall build the enabled production targets with testing disabled.
- **REQ-05 — Isolation:** The owner shall run the current isolation matrix on the integrated revision.
- **REQ-05 — Architecture guard:** The owner shall run the architecture guard on the integrated revision.
- **REQ-05 — Scope guard:** The owner shall run the scope guard on the integrated revision.
- **REQ-05 — Desktop:** The owner shall pass the complete desktop gate on the same integrated revision.
- **REQ-05 — Evidence:** The program owner shall record the date, revision, P3 receipt and passing checks before clearing the T1, G1 and L1 entry and story gates.
- **REQ-06 — Failed check:** IF a required check fails, THEN the owner shall keep all three starts blocked.
- **REQ-06 — Unavailable check:** IF a required check is unavailable, THEN the owner shall keep all three starts blocked.
- **REQ-06 — Exception:** IF an exception is unapproved, THEN the owner shall keep all three starts blocked.

## Invariants & Boundaries

- Binding invariants: `INV-1` view, `INV-2` moving source, `INV-3` distance as delay, `INV-4` held endpoint, `INV-5` controls.
- Preserve named test selectors and fixtures; test-only exceptions grant no production access.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-05 | P1–P3 integrated candidate | Named test consumers are isolated; all current suites, both DPRs and fresh Qt-free builds pass | Run the desktop, isolation and guard matrices; compare required CTest names and focused selectors. |
| REQ-05 | Testing disabled | Product targets build with no test programs, probe or test registrations | Configure a fresh build and inspect targets and CTest registrations. |
| REQ-06 | Missing P3 receipt or failing guard | T1, G1 and L1 remain blocked | Inspect each entry and story gate and the integrated evidence. |
| REQ-06 | An unapproved exception | T1, G1 and L1 remain blocked | Run the exception negative fixture and inspect each entry and story gate against the evidence. |
| REQ-06 | A required gate is unavailable | T1, G1 and L1 remain blocked | Simulate or record the unavailable gate in an isolated candidate and inspect each entry and story gate before any clearance. |

Verify: Run P4 and the current desktop, Qt-free and boundary gates on one recorded revision.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/epic-shared-migration-verification.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Automated boundary checks
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Shared prerequisites

## Notes

- Risk: high — releasing one stream on a partial candidate can expose unguarded APIs. A separate reviewer checks the integrated revision and every required gate before clearance.
- Decision (2026-12-29): The program owner accepted the P3 façade isolation and reader proof from story 3.1 (commit `fdbb4db`, result `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/tickets/story-publish-the-isolated-session-facade-result.md`, accepted retrospective); final follow-up candidate `8f5b9dc` passed 113/113 guard fixtures and local/integration verification, with 10/10 Qt-free suites and 12/12 desktop suites recorded in the final verification. The 13.3 entry and story P3 Unknown gates are cleared and P4 starts.
- Decision (2026-12-29): The existing P4 handoff also covers L1, as required by the migration plan; inspect and clear each consumer's entry and story gates together only after recording passing evidence.
- Decision (2026-12-29): P4 clears only its portion of the T1, G1 and L1 gates; their entry and story Unknown gates stay blocked until the 13.4 test-documentation split is also accepted and recorded.
