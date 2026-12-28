---
type: epic
title: "Publish simulation parameter definitions"
parent: "initiative-chaos-simulation"
covers: ["CAP-17"]
invariants: ["INV-2", "INV-3", "INV-4"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-shared-migration-verification"]
refined: false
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
