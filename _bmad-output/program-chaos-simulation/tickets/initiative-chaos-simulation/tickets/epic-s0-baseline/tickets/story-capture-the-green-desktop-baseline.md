---
id: 1
type: story
title: "Capture the green desktop baseline"
parent: "epic-s0-baseline"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04"]
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md"]
after: ["epic-alternating-existence"]
refined: true
hitl: true
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---

# Capture the green desktop baseline

## Description

The owner records a baseline before changing production ownership. A person performs the native desktop inspection.

## Requirements

- **REQ-01 — Desktop baseline:** The owner shall record the predecessor revision, build and both offscreen CTest results, registrations and startup-file bytes.
- **REQ-01 — Inventory:** The owner shall map each case and data row to its behaviors, proposed primary module, environment dependencies and possible overlap.
- **REQ-01 — Cost:** The owner shall record case and suite timings for both sequential offscreen runs.
- **REQ-02 — Native baseline:** The owner shall record every native GUI gate observation on an uncontended display.
- **REQ-03 — Fixtures:** The owner shall record independently derived frame, role and input-event expectations.
- **REQ-03 — Traces:** The owner shall record actual input-event traces for comparison with those expectations.
- **REQ-04 — Failure:** IF a required gate fails or is unavailable, THEN the owner shall stop extraction and record its evidence.

## Invariants & Boundaries

- Binding invariants: `INV-1` view, `INV-2` motion, `INV-3` delay, `INV-4` held endpoint, `INV-5` controls.
- Must not change production behavior or startup configuration.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01 | Full case listings and timed output at default DPR and DPR 2 | Every case accounted for, including mixed assertions, skips, real waits, display and shared resources | Reconcile listings with logs. Record host, build mode, commands, run order and wall time excluding compilation. Preserve the inventory in the result for all four modules. |
| REQ-01, REQ-03 | Current revision and startup bytes | Build and both registered DPR suites pass; revision, bytes, independent frame, role and input-event expectations and actual input-event traces recorded | Run the desktop gate in order. |
| REQ-02 | Native X11, no competing app | Popup sizes, keyboard, accessibility, controls and resizing checks pass; each result recorded | Run the native gate sequentially with a person. |
| REQ-04 | A failed or unavailable gate | Pass/fail or unavailable recorded with the discrepancy; S1 does not start | Inspect the result record. |

Verify: Follow the migration plan's Desktop gate and Native GUI gate and retain the evidence.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/epic-s0-baseline.md`, Requirements
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Desktop gate and Native GUI gate

## Notes

- Risk: high — the baseline is the rollback oracle; independently review the recorded startup bytes and revision.
