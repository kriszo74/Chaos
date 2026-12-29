---
id: 1
type: story
title: "Establish an independent model boundary"
parent: epic-source-interaction-boundary
covers: [REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06]
invariants: [INV-1, INV-2]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md]
after: []
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Establish an independent model boundary

## Description

Source Interaction supplies a Qt-free independent target, minimal boundary and module test without choosing a scientific law.

## Requirements

- **REQ-01 — Target:** The build shall provide the Qt-free source-interaction target.
- **REQ-01 — Dependency:** The target shall not depend on other Chaos modules.
- **REQ-02 — Boundary:** The module shall expose a public boundary that builds without other Chaos modules.
- **REQ-02 — No model:** The module shall not introduce a model implementation.
- **REQ-02 — No law:** The module shall not introduce a scientific law.
- **REQ-02 — No registry:** The module shall not introduce a model registry.
- **REQ-02 — No dummy payload:** The module shall not introduce a fictitious payload.
- **REQ-03 — Product isolation:** The target shall compile with Qt and other Chaos modules absent.
- **REQ-03 — Header isolation:** A consumer shall compile the public boundary with only the target's declared usage requirements.
- **REQ-04 — Module test:** The module shall provide a test executable independent of other Chaos modules.
- **REQ-05 — Reverse include:** The architecture checks shall reject a reverse model include.
- **REQ-05 — Reverse link:** The architecture checks shall reject a reverse model link.
- **REQ-06 — Handoff:** The owner shall record the accepted target revision and isolation evidence for L2.

## Invariants & Boundaries

- Binding invariants: `INV-1` module independence, `INV-2` Simulation state ownership.
- Do not add a dummy model, registry, payload or scientific law. Integration owns root registration; Simulation owns L2.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-03, REQ-04 | Fresh Qt-disabled configuration with no other Chaos providers available | Target and its public consumer build; module-local test passes | Build target and run its own registered suite in isolation. |
| REQ-01, REQ-03 | Testing disabled | Product target builds; no test program, probe or test registration remains | Repeat the isolated build with testing off and inspect targets and CTest registrations. |
| REQ-02, REQ-05 | Public boundary, module implementation and forbidden reverse include/link fixtures | No model, law, registry or dummy payload exists in the module; reverse dependencies are rejected | Inspect the public surface and module source, then run independent architecture guard negative fixtures. |
| REQ-06 | Accepted isolated target | L2 owner receives the revision, commands and results | Record provider evidence without requiring Source Interaction initiative closure. |
| REQ-01, REQ-04, REQ-06 | Integrated candidate with root registration | Integration's registered target and test agree with the module-owner isolated proof | Integration owner coordinates the root registration and records the integrated revision and test results before accepting the L1 handoff. |
| INV-2 | Default desktop reference path | No new module writes Simulation state | Inspect the production dependency graph and retain the S4 reference checks. |

Verify: Run L1 and the applicable desktop, Qt-free and boundary gates in the migration plan.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/tickets/epic-source-interaction-boundary/epic-source-interaction-boundary.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Source Interaction contract
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Independent follow-ups and Qt-free build gate

## Notes

- Unknown: The program owner must record P4 integrated shared-prerequisite proof and the 13.4 test-documentation split before L1 starts.
- Decision (2026-12-29): The P4 gate also includes the 13.4 test-documentation split; both receipts are required before clearing this gate and its entry.
- Risk: high — an unintended reverse edge or dummy model would compromise the boundary. A separate reviewer inspects the isolated build and negative dependency proof.
