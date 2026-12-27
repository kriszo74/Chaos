---
type: epic
title: "T2 — Verify repeatable scenarios"
parent: "initiative-tools"
covers: ["CAP-2"]
invariants: ["INV-1", "INV-2"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-tools/initiative-tools.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-t1-headless"]
refined: true
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# T2 — Verify repeatable scenarios

## Description

Extend T1 with ordered replay, independent assertions, virtual time and bounded batches.

## Outcome

The researcher can repeat cases and locate the first deterministic divergence.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — Isolation:** The tools shall execute without Qt, a display or interaction-engine dependencies.
- **INV-2 — Explicit inputs:** The tools shall not read or write desktop settings implicitly.

## Requirements

- **REQ-01 — Replay:** The runner shall execute commands in ordinal order on fresh state per case.
- **REQ-02 — Compare:** The runner shall compare exact values and ordered roles and use explicit absolute tolerances for continuous quantities.
- **REQ-03 — Divergence:** IF an expectation fails, THEN the CLI shall report the first divergence and exit 1.
- **REQ-04 — Limits:** The tools owner shall declare batch and command limits before T2 and reject limit plus one before execution.
- **REQ-05 — Reproducibility:** The runner shall produce identical deterministic fields for repeated identical inputs.
- **REQ-06 — Virtual time:** The runner shall support explicit advances or injected elapsed samples without sleeping.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Replay and compare bounded scenarios | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06 | INV-1, INV-2 | - |

## Done when

- Reference, failure injection, independent endpoint matrix, case isolation and both limit boundaries pass.

## Boundaries

- Non-goal: durable preset storage or Qt integration.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-tools/initiative-tools.md`, CAP-2
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Tools gate

## Notes

- Decision (2026-12-27): T2 follows T1; the owner declares batch limits before execution.
