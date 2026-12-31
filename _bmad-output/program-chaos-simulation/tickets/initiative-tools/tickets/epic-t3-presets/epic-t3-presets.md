---
type: epic
title: "T3 — Save and replay preset revisions"
parent: "initiative-tools"
covers: ["CAP-3"]
invariants: ["INV-1", "INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-tools/initiative-tools.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-t2-scenarios"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# T3 — Save and replay preset revisions

## Description

Expose a parameter catalogue, store immutable preset revisions in SQLite and exchange them as versioned TOML.

## Outcome

A researcher can recover and replay a precise saved revision without altering desktop configuration.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — Isolation:** The tools shall execute without Qt, a display or interaction-engine dependencies.
- **INV-2 — Explicit inputs:** The tools shall not read or write desktop settings implicitly.
- **INV-3 — Durable history:** The tools shall preserve previously published preset revisions.

## Requirements

- **REQ-01 — Catalogue:** The tools shall expose stable typed parameter definitions derived from the simulation domains.
- **REQ-02 — Revision:** The tools shall save complete versioned effective values as immutable preset revisions.
- **REQ-03 — Validation:** IF a record is invalid or references a missing revision, THEN the tools shall reject it without modifying stored revisions.
- **REQ-04 — Import:** The tools shall treat identical reimports as idempotent and reject a conflicting identity.
- **REQ-05 — Atomicity:** The tools shall publish a complete revision atomically and preserve the previous revision on interrupted writes.
- **REQ-06 — Replay:** The tools shall export, import and replay the exact referenced revision in a fresh process.
- **REQ-07 — Recovery:** The owner shall rehearse storage recovery and retain a compatible reader and restorable copy.
- **REQ-08 — Definition provenance:** The catalogue shall derive its domain definitions from the accepted Simulation D1 API.
- **REQ-09 — Encapsulation:** The Tools public API shall not expose storage handles, parser internals or runner internals.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Save and replay immutable presets | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09 | INV-1, INV-2, INV-3 | - |

## Done when

- SQLite transaction recovery and versioned TOML round trips pass, including replay from a fresh database and rejection of unsupported versions without writes.
- Local T3 can close independently; the program owns the later joint G3/T3 proof after both local gates.
- A direct caller uses the catalogue and preset API without access to storage or parser internals.

## Boundaries

- Non-goal: desktop configuration writes, GUI import or destructive conversion.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-tools/initiative-tools.md`, CAP-3
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Presets, parameter database and test engine

## Notes

- Decision (2026-12-27): The author chose SQLite for local storage and versioned TOML for preset interchange. This resolves both format prerequisites. T3 starts after T2 because replay verifies the stored revision.
- Decision (2026-12-29): T3 additionally waits for the accepted D1 definitions and evidence; it does not wait for GUI closure.
- Decision (2026-12-31): the owner accepted closure of the epic after the epic-t3-presets retrospective; the closure check passed against REQ-01..REQ-09, INV-1..INV-3 and Done when, with the accepted-with-open-items retrospective open items (the never-run independent follow-up review of the T3 implementation and the carried unbounded scenario-batch tree-materialization risk) recorded; the integrated joint G3/T3 proof passed at `e77f252`.
