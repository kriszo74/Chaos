---
type: epic
title: "Publish simulation parameter definitions"
parent: "initiative-chaos-simulation"
covers: ["CAP-17"]
invariants: ["INV-2", "INV-3", "INV-4"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-shared-migration-verification"]
refined: true
status: done
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# Publish simulation parameter definitions

## Description

Supply D1 parameter definitions from Simulation's operational API for the later Tools catalogue.

## Outcome

Tools can discover authoritative typed domains and defaults without duplicating validation policy.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.
- **INV-4 — Fixed run length:** The run shall hold at t = 10 until Stop or a new run.

## Requirements

- **REQ-01 — Definitions:** Simulation shall expose parameter definitions through its operational API.
- **REQ-02 — Metadata:** Each definition shall include a stable key, type, unit, domain, scope and catalogue version.
- **REQ-03 — Defaults:** Each applicable definition shall identify the shipped value and fallback.
- **REQ-04 — Consistency:** Definitions shall agree with existing validation and startup behavior.
- **REQ-05 — Isolation:** The definition query shall perform no I/O and shall not introduce a second validation policy.
- **REQ-06 — Handoff:** The Simulation owner shall record the accepted definitions and verification evidence for T3.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Publish authoritative parameter definitions | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06 | INV-2, INV-3, INV-4 |

## Done when

- Definitions expose stable keys, types, units, domains, scope, catalogue version, shipped values and applicable fallbacks.
- Independent startup and validation examples verify shipped N=2, fallback N=1, legal edits and fixed durations.

## Boundaries

- Non-goal: I/O, GUI exposure or a second validation policy; Tools owns labels and search.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-17
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Independent follow-ups

## Notes

- Decision (2026-12-28): D1 gates T3 only and is independent of T1, T2, G1 and L1 after P4.
- Decision (2026-12-29): D1 waits for the full shared-verification epic, including the 13.4 test-documentation split, because D1 records its new test guidance in the final Simulation guide; it still gates T3 only and remains independent of T1, T2, G1 and L1.
- Decision (2027-01-01): Closed after the retrospective (`accepted-with-open-items`) and owner confirmation. 14.1 is `done`; the program owner accepted D1 and cleared the T3 D1 gate on 2026-12-31 (`54e7e14`), the automated parameter I/O suite follow-up landed in `3839e98`, and the current merged tree at `7b060a7` passes the 25/25 full desktop suite (8 QTest suites, 0 skipped) and the five-row isolation matrix (24 verified suites). Receipt-consistency items remain non-blocking follow-ups.
