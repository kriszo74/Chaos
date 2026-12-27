---
id: 1
type: story
title: "Save and replay immutable presets"
parent: "epic-t3-presets"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07"]
invariants: ["INV-1", "INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-t2-scenarios"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Save and replay immutable presets

## Description

The tools owner chooses the physical store and interchange format before T3 starts; a researcher can then save and replay immutable revisions.

## Requirements

- **REQ-01 — Catalogue:** The tools shall expose stable typed definitions derived from simulation domains.
- **REQ-02 — Revision:** The tools shall retain complete effective typed inputs by stable preset ID and positive revision.
- **REQ-03 — Validation:** IF a record is invalid or its revision is missing, THEN the tools shall reject it without modifying history.
- **REQ-04 — Import:** IF the same identity has different content, THEN the tools shall reject the import.
- **REQ-04 — Idempotence:** WHEN identical content is imported again, the tools shall keep one revision.
- **REQ-05 — Atomicity:** IF publication is interrupted, THEN reopening shall expose the old revision or the complete new revision.
- **REQ-06 — Transfer:** The tools shall round-trip typed values through export and import.
- **REQ-06 — Replay:** The tools shall replay the exact revision in a fresh process.
- **REQ-07 — Recovery:** The owner shall rehearse recovery before durable publication.
- **REQ-07 — Reader:** The tools shall retain a compatible reader after publication.
- **REQ-07 — Backup:** The tools shall retain a restorable copy after publication.

## Invariants & Boundaries

- Binding invariants: `INV-1` isolation, `INV-2` explicit inputs, `INV-3` durable history.
- Must not implicitly load or overwrite desktop configuration.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-02, REQ-05, REQ-06, REQ-07 | Fresh stores and replay processes | The independent storage suite owns persistence and recovery; its replay checks detect wrong revision selection or lost values | Record per-case writable resources and replay evidence for joint verification and later parallel runs. No shared writable store across cases. |
| REQ-01, REQ-02, REQ-06 | Save, export, import into empty store and replay | Exact typed values, references and deterministic report | Fresh-process round-trip test. |
| REQ-03, REQ-04 | Missing, invalid, duplicate, identical and conflicting records | Explicit failure or idempotence; old data unchanged | Negative and identity tests. |
| REQ-05, REQ-07 | Interrupt publication and reopen; read-only destination | Old or complete new revision only; recovery succeeds; write error reported | Fault injection and recovery rehearsal. |
| INV-1, INV-2 | No Qt, display or desktop configuration | The catalogue, transfer and replay succeed using only explicit inputs; desktop settings stay unchanged | Isolated process and byte comparison. |

Verify: Run the storage and tools gates. The program owns the later joint G3/T3 comparison.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t3-presets/epic-t3-presets.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Presets, parameter database and test engine

## Notes

- Unknown: the tools owner must decide the physical store and interchange format before T3 starts.
- Risk: high — a damaged store can permanently destroy experiment history. Extra check: a separate reviewer audits the identity-conflict and rollback evidence against the chosen format.
