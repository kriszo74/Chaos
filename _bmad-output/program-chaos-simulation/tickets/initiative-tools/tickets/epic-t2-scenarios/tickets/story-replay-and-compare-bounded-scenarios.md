---
id: 1
type: story
title: "Replay and compare bounded scenarios"
parent: "epic-t2-scenarios"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07"]
invariants: ["INV-1", "INV-2"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-t1-headless"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Replay and compare bounded scenarios

## Description

Replay ordered cases with independent expectations and report the first difference.

## Requirements

- **REQ-01 — Order:** The runner shall execute commands by ordinal on fresh state for each case.
- **REQ-02 — Discrete comparison:** The runner shall compare discrete values exactly.
- **REQ-02 — Continuous comparison:** The runner shall compare continuous values with explicit absolute tolerances.
- **REQ-03 — Assertion:** IF an expected value differs, THEN the report shall identify the first divergence.
- **REQ-03 — Exit:** IF an assertion fails without an input or I/O error, THEN the CLI shall exit 1.
- **REQ-04 — Limits:** IF the input exceeds 256 cases per batch or 2,048 operations in any case, THEN the CLI shall exit 2 before running the first case.
- **REQ-05 — Repeat:** The runner shall produce identical deterministic report fields for identical cases and builds.
- **REQ-06 — Time:** The runner shall drive explicit frames or injected virtual elapsed samples without sleeping.
- **REQ-07 — Shared API:** The Tools library shall expose ordered replay and comparison directly to typed callers.

## Invariants & Boundaries

- Binding invariants: `INV-1` isolation, `INV-2` explicit inputs.
- Must not use production helpers as the only expected-value oracle.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-03, REQ-06 | S4 observations and deliberately wrong expectations | A separate replay suite tests ordering, comparison and first-error reporting without sleeping; the independent endpoint matrix remains covered | Record the faults detected by tools beyond core rule tests. Keep scenario input limits distinct from regression test counts. |
| REQ-01, REQ-05, REQ-06 | Reference scenario twice, isolated and in a batch | Identical canonical fields and independent case state | Fresh-process CLI tests. |
| REQ-01, REQ-02, REQ-03, REQ-07 | Submit the same replay through a typed caller and the CLI | The same ordered checkpoints and first divergence are reported by both adapters | Compare typed results with decoded CLI reports and independent fixtures. |
| REQ-02, REQ-03 | Deliberately wrong checkpoint count | Named first divergence; exit 1 | Independent failure injection. |
| REQ-04 | 256 valid short cases, then 257 | First batch runs in order; second exits 2 with no executed cases | Check case results and diagnostics. |
| REQ-04 | 2,048 operations including commands, virtual time samples and checkpoints; add one checkpoint to the last case | Exact limit accepted; excess exits 2 before even the first case runs | Check both single-case and batch input. Verify separately that one multi-frame advance counts once. |
| REQ-04, REQ-07 | A typed caller supplies 256 versus 257 cases and 2,048 versus 2,049 operations | Both legal limits are accepted; excess input is rejected before any case executes | Run each boundary independently through the library API and inspect execution counters and diagnostics. |
| REQ-02, REQ-03 | Non-finite observation; a failing case followed by a valid case; assertion failure plus input/I/O error | Non-finite is rejected; later case runs in fresh state; error exit 2 takes precedence over assertion exit 1 | Negative batch tests. |
| REQ-06 | Explicit frame advances and injected virtual elapsed samples | Both drive modes reproduce their independent expected traces without sleeping | Separate mode tests. |
| INV-1, INV-2 | Qt disabled, no display, ambient desktop config changed | Output remains determined by explicit input; desktop config unchanged | Isolated process and dependency tests. |

Verify: Run the T2 and tools gates including the endpoint matrix and desktop gate.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t2-scenarios/epic-t2-scenarios.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Presets, parameter database and test engine

## Notes

- Decision (2026-12-27): Use the epic's REQ-04 counting rules. Process validated cases sequentially on CPU and emit each result in order. Keep the two limits together in the runner for later adjustment.
- Risk: high — an incorrect oracle can mislead research results. Extra check: a separate reviewer audits reference fixtures and the failure report against the written formulas.
