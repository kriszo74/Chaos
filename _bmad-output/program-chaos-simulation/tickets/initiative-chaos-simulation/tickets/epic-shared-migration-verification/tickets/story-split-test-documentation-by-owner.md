---
id: 4
type: story
title: "Split test documentation by owner"
parent: epic-shared-migration-verification
covers: [REQ-06, REQ-07, REQ-08, REQ-09]
invariants: [INV-1, INV-2, INV-3, INV-4, INV-5]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, TESTING.md]
after: [3]
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Split test documentation by owner

## Description

Replace the monolithic `TESTING.md` with an Integration-owned central index and five module-owned test guides under `tests/<module>/TESTING.md`. The split is documentation-only and preserves every existing test instruction, inbound anchor and mandatory gate through the parallel migration streams.

## Requirements

- **REQ-07 — Central index:** The integration owner shall reduce `TESTING.md` to the central index for build options, canonical desktop and Qt-free gates, shared testing conventions, shared-fixture rules and their owner, native GUI serialization, guard entry commands with a link to `tests/architecture/inventory.md`, the document-ownership and hotspot map, and links to the five module guides.
- **REQ-07 — Module guides:** The integration owner shall create `tests/simulation/TESTING.md`, `tests/interaction/TESTING.md`, `tests/gui/TESTING.md`, `tests/tools/TESTING.md` and `tests/source-interaction/TESTING.md`, and each guide shall describe only its module's owned suites, test files, CTest names, direct and focused commands, coverage boundary and relevant residual or cross-module checks.
- **REQ-07 — Content parity:** The split shall retain every pre-split command, suite name, CTest name, focused selector, test-file path, shared-fixture reference, guard and isolation-matrix command and native GUI instruction in the central index or a module guide.
- **REQ-07 — Inbound anchors:** The split shall preserve the `#suites-and-commands` and `#test-file-layout` anchors in `TESTING.md`, or update every inbound reference if either anchor moves.
- **REQ-07 — Migration map:** The integration owner shall record a pre-split section-to-new-location map and the verification evidence in the story result.
- **REQ-07 — Existing content inheritance:** Each module guide shall inherit the pre-split content relevant to its owned module from `TESTING.md`, and a guide for a module without registered tests yet shall state its owner, coverage boundary and gates without inventing suites.
- **REQ-07 — Legacy GUI suite:** The GUI guide shall describe the desktop Qt suite while it remains in `src/space-view-test.cpp`; the later GUI source relocation shall update that guide separately.
- **REQ-08 — Document ownership:** The central index shall name Integration as owner of `TESTING.md` and each module as owner of its `tests/<module>/TESTING.md` guide.
- **REQ-08 — Write rule:** Each document shall be changed only by its owner; a module guide shall not override the central index, and changing another owner's document shall require that owner's approval.
- **REQ-08 — Documentation-only scope:** The split shall modify only `TESTING.md`, the five `tests/<module>/TESTING.md` guides, the story result and the story scope record.
- **REQ-08 — Shared hotspots:** The split shall leave `src/`, test code, CMake files, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `AGENTS.md` and shared scripts unchanged; integration guard details shall remain in `tests/architecture/inventory.md` and no `tests/architecture/TESTING.md` shall be created.
- **REQ-09 — Module scope:** Each module guide shall state the module's owned behaviors and files, its coverage boundary and the checks that remain outside the module.
- **REQ-09 — Run triggers:** Each module guide shall include a "When to run" table that maps module-private changes, shared public API or value changes, shared-fixture changes and global shared-file changes to the required suites or Integration decision.
- **REQ-09 — Gate boundary:** The central index shall state the gate rule for changes to shared contracts, shared fixtures or global shared files; module change-scoped triggers shall not change, remove or weaken the current mandatory merge gate, and the full desktop and Qt-free gates shall remain required until separate test-optimization acceptance.
- **REQ-06 — Missing content:** IF a pre-split command, suite, selector, path, fixture, guard or native instruction is missing after the split, THEN T1, G1 and L1 shall remain blocked until it is restored.
- **REQ-06 — Scope violation:** IF the split changes a forbidden path or introduces a drifting owner, THEN T1, G1 and L1 shall remain blocked until the change is reverted and the documentation-only split is verified.
- **REQ-06 — P4 baseline:** IF an executable file, CMake file or test command changes, THEN the P4 proof shall be rerun before T1, G1 or L1 starts.

## Invariants & Boundaries

- Binding invariants: `INV-1` view, `INV-2` moving source, `INV-3` distance as delay, `INV-4` held endpoint, `INV-5` controls.
- Must not change runtime behavior, test registration, guard policy, verification scripts or the current required gate.
- Module guides with existing tests inherit their pre-split content instead of starting empty and do not override the shared rules in `TESTING.md`. `tests/tools/TESTING.md` and `tests/source-interaction/TESTING.md` start as minimal owner, gate and coverage-boundary guides until their modules have registered tests; `tests/gui/TESTING.md` documents the desktop suite while it remains in `src/space-view-test.cpp`.
- Only Integration approves the split; module owners take over their guides after merge.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-07 | Pre-split `TESTING.md` and post-split guides | Every section, command, suite, path, fixture and anchor is accounted for in the migration map | Compare an extracted command and heading inventory before and after; inspect the recorded map. |
| REQ-07 | Tools and Source Interaction guides with no registered suites; GUI guide while desktop tests remain in `src/space-view-test.cpp` | Minimal guides state owner, coverage boundary and gates without invented suites; the GUI guide documents the current desktop suite | Compare each guide with the current CTest roster and `TESTING.md`. |
| REQ-07 | Inbound links to `TESTING.md#suites-and-commands` and `TESTING.md#test-file-layout` | Every reference resolves to the preserved or updated anchor | Search repository documentation for `TESTING.md#` and verify each target heading. |
| REQ-08 | Ownership table and changed-path diff | The table names one owner per guide; the diff contains only allowed documentation paths and story evidence | Inspect the ownership table and run a changed-path scope comparison. |
| REQ-08 | Attempted change to source, tests, CMake, guard policy, inventory, `AGENTS.md` or a script | The allowed-path check fails and the protected file remains unchanged | Review the scope record and changed paths. |
| REQ-09 | Module-private, API or value, shared-fixture and shared-file changes | Each guide maps the change to its required suite or Integration decision; the central index states the shared-contract gate rule and the mandatory gate is unchanged | Review each "When to run" table and shared gate rule against the existing gate commands. |
| REQ-06 | Missing-reference trial copy | The parity check fails and T1, G1 and L1 remain blocked until the item is restored | Remove one row in an isolated documentation trial and inspect the parity check and gates. |
| REQ-06 | Forbidden path or command change | P4 is rerun and T1, G1 and L1 remain blocked until passing evidence is recorded | Inspect the scoped diff and gate records. |

Verify: Inspect `TESTING.md`, the five `tests/<module>/TESTING.md` guides and the section mapping; confirm every pre-split command and reference is present, both inbound anchors resolve, ownership is explicit, and only documentation paths changed.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/epic-shared-migration-verification.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Parallel development and write protection and Test suites by responsibility
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Shared prerequisites and Initiative order
- testing — TESTING.md

## Notes

- Risk: medium — a lost test instruction or unclear owner can reopen the shared-document hotspot or hide a mandatory gate. Extra check: compare the pre-split command and heading inventory with the new guides and inspect the ownership table and changed-path scope.
- Decision (2026-12-29): The documentation split follows P4, is approved by Integration alone, and creates an Integration-owned central index plus five module-owned guides at `tests/simulation/TESTING.md`, `tests/interaction/TESTING.md`, `tests/gui/TESTING.md`, `tests/tools/TESTING.md` and `tests/source-interaction/TESTING.md`; module owners inherit their guides after merge.
- Decision (2026-12-29): Guides with existing tests inherit current content rather than starting empty; integration guard details stay in `tests/architecture/inventory.md` and no `tests/architecture/TESTING.md` is created.
- Decision (2026-12-29): `tests/tools/TESTING.md` and `tests/source-interaction/TESTING.md` start as minimal module-owned guides recording owner, coverage boundary, "When to run" gates and missing suites because T1–T3 and L1 are not implemented yet; they do not invent tests.
- Decision (2026-12-29): `tests/gui/TESTING.md` records the current desktop Qt suite while it remains in `src/space-view-test.cpp`; the later GUI source move updates that guide.
- Scope: only `TESTING.md`, the five module guides, this story's result and its scope record are allowed paths.
