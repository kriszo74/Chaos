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
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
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
- **REQ-04 — Limits:** IF a batch exceeds 256 cases or any case exceeds 2,048 operations, THEN the runner shall reject the entire input before executing any case. For this limit, each explicit command, virtual time sample and checkpoint counts as one operation; a multi-frame advance or multi-field checkpoint counts once.
- **REQ-05 — Reproducibility:** The runner shall produce identical deterministic fields for repeated identical inputs.
- **REQ-06 — Virtual time:** The runner shall support explicit advances or injected elapsed samples without sleeping.
- **REQ-07 — Shared API:** The Tools library shall expose ordered replay and comparison directly to typed consumers.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Replay and compare bounded scenarios | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07 | INV-1, INV-2 | - |

## Done when

- Reference, failure injection, independent endpoint matrix, case isolation and both limit boundaries pass.
- Direct typed callers and the CLI obtain matching replay results.

## Boundaries

- Non-goal: durable preset storage, Qt integration, runtime limit controls, automated parameter searches or GPU execution.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-tools/initiative-tools.md`, CAP-2
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Tools gate

## Notes

- Decision (2026-12-27): T2 follows T1. The initial limits are engineering defaults for the CPU runner. A batch fits the 160 combinations of five AV values, four resolutions, two independent flags and two timing modes. A case fits Start, 600 advances and 600 checkpoints. Revisit the limits when a concrete workload needs more.
