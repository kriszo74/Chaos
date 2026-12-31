---
id: 1
type: story
title: "Save and replay immutable presets"
parent: "epic-t3-presets"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07", "REQ-08", "REQ-09"]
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

A researcher saves immutable preset revisions in SQLite, exports a selected revision as versioned TOML and replays it after import into a fresh database.

## Requirements

- **REQ-01 — Catalogue:** The tools shall expose stable typed definitions derived from simulation domains.
- **REQ-02 — Revision:** The tools shall retain complete effective typed inputs in SQLite under a unique pair of stable preset ID and positive revision.
- **REQ-03 — Format:** IF the TOML document is malformed, incomplete or uses an unsupported format or catalogue version, THEN the importer shall reject it before any database write.
- **REQ-03 — Validation:** IF a record is invalid or its revision is missing, THEN the tools shall reject it without modifying history.
- **REQ-04 — Import:** IF the same identity has different content, THEN the tools shall reject the import.
- **REQ-04 — Idempotence:** WHEN identical content is imported again, the tools shall keep one revision.
- **REQ-05 — Atomicity:** IF publication is interrupted, THEN reopening shall expose the old revision or the complete new revision.
- **REQ-06 — Transfer:** The tools shall round-trip a complete preset revision through versioned TOML without losing type or value.
- **REQ-06 — Replay:** The tools shall replay the exact revision in a fresh process.
- **REQ-07 — Recovery:** The owner shall rehearse recovery before durable publication.
- **REQ-07 — Reader:** The tools shall retain a compatible reader after publication.
- **REQ-07 — Exporter:** The tools shall retain a compatible exporter after publication.
- **REQ-07 — Backup:** The tools shall retain a restorable copy after publication.
- **REQ-08 — Provenance:** The catalogue shall derive domain definitions from the accepted Simulation D1 API.
- **REQ-09 — Encapsulation:** The Tools public API shall not expose storage handles, parser internals or runner internals.

## Invariants & Boundaries

- Binding invariants: `INV-1` isolation, `INV-2` explicit inputs, `INV-3` durable history.
- Must not implicitly load or overwrite desktop configuration.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-02, REQ-05, REQ-06, REQ-07 | Fresh stores and replay processes | The independent storage suite owns persistence and recovery; its replay checks detect wrong revision selection or lost values | Record per-case writable resources and replay evidence for joint verification and later parallel runs. No shared writable store across cases. |
| REQ-01, REQ-02, REQ-06 | Save two revisions, export the earlier one as TOML, import into empty SQLite and replay | Format and catalogue versions, preset identity, typed values and deterministic report match the selected revision | Reopen in a fresh process and compare against the original. |
| REQ-08, REQ-09 | Direct typed consumer enumerates the catalogue and saves a revision | Definitions match the accepted D1 revision and evidence; storage and parser internals remain inaccessible | Compare the catalogue with the recorded D1 handoff and independent examples; compile a public-only consumer. |
| REQ-03 | Malformed TOML, missing or unsupported versions, missing, duplicate, unknown or invalid fields | Explicit input error, exit 2, no writes or fallback to desktop settings | Compare stored revisions before and after each rejection. |
| REQ-04 | Reimport with comments and reordered keys, then change a value under the same identity | Equivalent data produces one revision; conflicting data fails without overwrite | Compare decoded records and revision counts. |
| REQ-05, REQ-07 | Interrupt the SQLite transaction before commit, reopen after commit and attempt a read-only write | No partial records; prior revisions survive; committed data is complete; write error reported | Fault injection and recovery rehearsal using a restorable copy. |
| REQ-07 | Verified backup and additional readable revisions after a simulated storage failure | Fresh restored store preserves identities, revisions, versions, typed values and deterministic replay results | Restore the backup to a fresh SQLite database, import additional readable revisions with the retained compatible exporter, and compare records and replay reports before resuming writes. |
| INV-1 | Build with tools disabled and SQLite unavailable; build tools with Qt disabled | The first build needs no preset dependencies; the second runs storage tests without Qt | Use fresh build directories and inspect target dependencies. |
| INV-1, INV-2 | No Qt, display or desktop configuration | The catalogue, transfer and replay succeed using only explicit inputs; desktop settings stay unchanged | Isolated process and byte comparison. |

Verify: Run the storage and tools gates. The program owns the later joint G3/T3 comparison.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t3-presets/epic-t3-presets.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Presets, parameter database and test engine

## Notes

- Decision (2026-12-31): The program owner accepted the Simulation D1 parameter definitions and verification in [story 14.1 result receipt](../../../../../tickets/initiative-chaos-simulation/tickets/epic-parameter-definitions/tickets/story-publish-authoritative-parameter-definitions-result.md): candidate `df178c2c540f50991ea61b67f77d28f5795beffb`, catalogue version `1` with the seven stable keys, operator confirmation `1ec56e2` (2026-12-29), independent validation/startup and no-I/O evidence, 10/10 Qt-free and 12/12 desktop gates, 125/125 guard fixtures and local verification. The D1 start gate is cleared; T3 may start.
- Risk: high — a damaged store can permanently destroy experiment history. Extra check: a separate reviewer audits the identity-conflict and rollback evidence against the chosen format.
