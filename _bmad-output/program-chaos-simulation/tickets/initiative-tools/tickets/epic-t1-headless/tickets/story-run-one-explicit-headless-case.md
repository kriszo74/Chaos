---
id: 1
type: story
title: "Run one explicit headless case"
parent: "epic-t1-headless"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07"]
invariants: ["INV-1", "INV-2"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Run one explicit headless case

## Description

Run an explicit in-memory case using a fresh S4 simulation without ambient desktop configuration.

## Requirements

- **REQ-01 — Run:** The runner shall execute the architecture reference case through the production simulation API.
- **REQ-02 — Report:** The CLI shall emit a versioned machine-readable outcome separately from diagnostics.
- **REQ-03 — Invalid input:** IF an input is invalid, THEN the CLI shall exit 2 without executing it.
- **REQ-04 — Build:** The CLI shall run without Qt or display when testing is enabled or disabled.
- **REQ-05 — Gates:** The owner shall pass the desktop and Qt-free tools gates.
- **REQ-06 — Typed API:** The Tools library shall accept explicit typed cases and return typed results or diagnostics without invoking the CLI.
- **REQ-07 — Thin CLI:** The CLI shall translate inputs and serialize the library result without implementing a second runner.

## Invariants & Boundaries

- Binding invariants: `INV-1` isolation, `INV-2` explicit inputs.
- Must not read or write desktop settings.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-04 | S4 fixtures through the CLI | A separate tools suite detects command translation, report and exit-status errors without repeating the full geometry matrix | Run focused process tests. Record which independent checkpoints verify the simulation-to-CLI boundary. |
| REQ-01, REQ-02 | Reference case: AV 0.5, N 2, alternation on, complementary off; advance 60 then 1; pause, set AV 1 and N 5, resume and advance 539 | Paired source at 60/61; index 2 first appears at 61 as Chosen; paused 61 has six shells; Held/600 has sourceX 10, 50 emitted and 30 Chosen; versioned report; exit 0 | Run CLI without display against independent expected values. |
| REQ-06, REQ-07 | Submit the reference case directly to the typed library and twice through the CLI in fresh processes | Typed result and decoded reports agree on deterministic fields; diagnostics remain separate | Compare against independent fixtures with testing on and off, Qt and Interaction absent. |
| REQ-03 | Invalid case | Diagnostic on separate stream; exit 2; no case commands executed | CLI negative test. |
| REQ-04, REQ-05 | GUI off, Qt disabled, testing on and off | CLI builds and runs; desktop gate passes | Two fresh builds and desktop gate. |
| INV-1, INV-2 | Unset DISPLAY/WAYLAND_DISPLAY; change ambient desktop config | Same report; no Qt or interaction dependency; desktop config bytes unchanged | Isolated process and dependency checks. |

Verify: Run the T1 and Qt-free tools gates from the migration plan.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t1-headless/epic-t1-headless.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Presets, parameter database and test engine

## Notes

- Unknown: P4 integrated shared-prerequisite proof and the 13.4 test-documentation split must be recorded before T1 starts; the program owner records the dates, revisions, provider results and passing checks before clearing this gate and its entry.
- Decision (2026-12-28): The [S4 verification](../../../../../program-chaos-simulation.md#notes) at `f4e6871` confirmed the simulation API and independent fixtures required for T1.
- Decision (2026-12-29): The P4 gate also includes the 13.4 test-documentation split; both receipts are required before clearing this gate and its entry.
- Risk: medium — a hidden desktop dependency invalidates headless use.
