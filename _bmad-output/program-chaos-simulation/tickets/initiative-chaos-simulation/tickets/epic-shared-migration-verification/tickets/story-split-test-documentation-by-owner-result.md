---
title: 'Split test documentation by owner'
type: feature
ticket: '4'
created: '2026-12-29'
status: done
baseline_revision: 'ef820a948222272270ad998d110f1bac3b82a6b2'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md
  - TESTING.md
  - tests/architecture/inventory.md
warnings: [oversized]
deferred: []
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-06, REQ-07, REQ-08, REQ-09, INV-1, INV-2, INV-3, INV-4, INV-5

**Problem:** `TESTING.md` is a monolithic shared test document, so every module's suites, fixtures and residual checks live in one Integration hotspot. Parallel migration needs an Integration-owned central index and five module-owned guides without losing any pre-split instruction, inbound anchor or mandatory gate.

**Approach:** Reduce `TESTING.md` to the central index (build options, canonical gates, shared conventions/fixtures, native GUI serialization, guard entries linking `tests/architecture/inventory.md`, ownership/hotspot map, shared gate rule and links). Create five `tests/<module>/TESTING.md` guides inheriting their module's content with "When to run" tables, record the migration map and parity/scope evidence in the story result, and add the trusted scope record. Documentation paths only.

## Boundaries & Constraints

**Always:** Preserve INV-1–5; retain every pre-split command, suite name, CTest name, focused selector, test-file path, shared-fixture reference, guard/isolation command and native GUI instruction; preserve `TESTING.md#suites-and-commands` and `TESTING.md#test-file-layout`; one explicit owner per document; each guide scoped to its module and subordinate to the central index; shared-contract/fixture/global-file gate rule explicit; full desktop and Qt-free gates remain mandatory; only allowed documentation/scope/result paths change.

**Never:** Do not change `src/`, test code, CMake files, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `AGENTS.md` or shared scripts; do not create `tests/architecture/TESTING.md`; do not invent Tools or Source Interaction suites; do not edit ticket files, mark the ticket done or run `tickets.py mark`; do not alter test registration or run runtime behavior switches.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-07 | CONTENT_PARITY | Pre-split `TESTING.md` vs split documents | Every pre-split command, suite, CTest name, selector, path, fixture, guard/isolation command and native instruction exists in the index or a guide | Missing item keeps T1/G1/L1 blocked until restored |
| REQ-07 | ANCHORS | Inbound `TESTING.md#suites-and-commands` and `TESTING.md#test-file-layout` references | Both target headings exist in the new central index | Unresolved anchor fails the documentation check |
| REQ-07 | EMPTY_MODULES_AND_GUI | Tools and Source Interaction have no registered suites; GUI desktop suite remains in `src/space-view-test.cpp` | Minimal guides state owner, coverage boundary and gates without invented suites; GUI guide documents the current desktop suite | Invented suite or stale GUI description fails inspection |
| REQ-07 | MIGRATION_MAP | Pre-split section list vs new locations | Result records a pre-split section-to-new-location map and parity evidence | Unmapped section keeps the split unverified |
| REQ-08 | OWNERSHIP_AND_SCOPE | Ownership table and changed-path diff | One owner per guide; diff contains only allowed docs, scope record and story result | Forbidden path or drifting owner keeps T1/G1/L1 blocked until reverted |
| REQ-08 | SHARED_HOTSPOTS | Attempt to edit source, tests, CMake, allowlist, inventory, `AGENTS.md`, script or add `tests/architecture/TESTING.md` | Protected paths stay unchanged; no new architecture test guide exists | Scope check fails and change must be reverted |
| REQ-09 | CHANGE_TRIGGERS | Module-private, shared API/value, shared-fixture and global shared-file changes | Each guide's "When to run" table maps to required suites or Integration decision; central index states shared-contract gate rule without weakening gates | Missing table or weakened gate keeps the split blocked |
| REQ-06 | FAILURE_BLOCK | Missing-reference trial copy or forbidden-path trial | Parity/scope check fails and T1/G1/L1 remain blocked until restored/reverted; executable/CMake/test-command changes require P4 rerun first | Failed check blocks acceptance |
| INV-1..5 | NO_BEHAVIOR_CHANGE | Documentation-only diff | Runtime behavior, test registration and existing gates remain unchanged | Any protected-path change fails scope review |

</intent-contract>

## Code Map

- `TESTING.md` -- current monolithic guide (73 lines at `ef820a9`): build options, canonical desktop/Qt-free gates, nine-suite table, desktop Qt suite/native commands, shared fixture and I1/I2 evidence mappings, shared test conventions. Must become the Integration-owned central index and keep both inbound anchors.
- `tests/simulation/TESTING.md`, `tests/interaction/TESTING.md`, `tests/gui/TESTING.md`, `tests/tools/TESTING.md`, `tests/source-interaction/TESTING.md` -- new module-owned guides (none exist yet; `tests/tools/` has only placeholder `CMakeLists.txt`, `tests/source-interaction/` does not exist).
- `tests/simulation/CMakeLists.txt` -- registers six Simulation suites (`chaos-simulation`, `-roles`, `-startup`, `-schedule`, `-state`, `-snapshot`) from `tests/simulation/{geometry,roles,startup,schedule,state,snapshot}-test.cpp`; shared fixture `tests/simulation/fixtures.h`.
- `tests/interaction/CMakeLists.txt` -- registers `chaos-interaction-camera`, `chaos-interaction-input`, `chaos-interaction-session` from `tests/interaction/{camera,input,session}-test.cpp`.
- `src/gui/CMakeLists.txt` -- registers desktop Qt suite `space-view` and `space-view-dpr2` from `src/space-view-test.cpp`, and builds `chaos-session-probe` from `src/main.cpp` with `CHAOS_SESSION_PROBE=1`.
- `tests/architecture/inventory.md` -- authoritative owner of guard details, exception inventory and receipts; link only, never change.
- `tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` -- new trusted scope record (base `ef820a948222272270ad998d110f1bac3b82a6b2`, allowed paths only `TESTING.md`, the five guides, this result and the scope record).
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-split-test-documentation-by-owner-result.md` -- this plan/result; only the parent workflow writes it.

## Tasks & Acceptance

**Execution:**
- [x] `TESTING.md` -- replace with the Integration-owned central index covering build options, canonical desktop and Qt-free gates, suite/command roster, shared conventions, shared-fixture rules and owner, native GUI serialization, guard/isolation entry commands linking `tests/architecture/inventory.md`, ownership and hotspot map, shared-contract/fixture/global-file gate rule and links to the five guides; keep `## Suites and commands` and add `## Test file layout` -- REQ-07/REQ-08/REQ-09.
- [x] `tests/simulation/TESTING.md` -- create Simulation-owned guide with owned behaviors/files, six suites and CTest names, test files, direct/focused commands, fixture use reference, coverage boundary, outside-module checks and "When to run" table -- REQ-07/REQ-09.
- [x] `tests/interaction/TESTING.md` -- create Interaction-owned guide with three suites/CTest names, test files, direct/focused commands, inherited I1/I2 evidence mappings with Qt residuals, coverage boundary, outside-module checks and "When to run" table -- REQ-07/REQ-09.
- [x] `tests/gui/TESTING.md` -- create GUI-owned guide documenting the current desktop Qt suite in `src/space-view-test.cpp`, `space-view`/`space-view-dpr2`, focused and DPR 2 commands, legacy Qt checks, native X11 check, coverage boundary, outside-module checks and "When to run" table -- REQ-07/REQ-09.
- [x] `tests/tools/TESTING.md` and `tests/source-interaction/TESTING.md` -- create minimal module-owned guides stating owner, planned/no registered suites, coverage boundary, gates and "When to run" table without inventing tests -- REQ-07/REQ-09.
- [x] `tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` -- create trusted scope record for only the allowed documentation, scope and result paths -- REQ-08.
- [x] This result file -- parent records the pre-split-to-new-location migration map, parity/anchor/scope/trial evidence, review triage and Auto Run Result -- REQ-06/REQ-07/REQ-08.

**Acceptance Criteria:**
- REQ-07: WHEN the pre-split `TESTING.md` inventory is compared with the new index and five guides, the split documents shall contain every pre-split command, suite, CTest name, selector, path, fixture, guard/isolation command and native GUI instruction, and the result shall map every pre-split section to its new location.
- REQ-07: WHEN repository references to `TESTING.md#suites-and-commands` and `TESTING.md#test-file-layout` are resolved against the new index, both anchors shall resolve to headings.
- REQ-07: WHEN each module guide is inspected against the current CTest roster and source layout, the guide shall describe only that module's owned suites and files, Tools and Source Interaction shall state gates without invented suites, and GUI shall document the desktop suite while it remains in `src/space-view-test.cpp`.
- REQ-08: WHEN the ownership table and changed-path diff are inspected, each document shall name one owner, only allowed documentation/scope/result paths shall have changed, shared hotspots and `AGENTS.md`/inventory/allowlist/scripts shall be unchanged, and no `tests/architecture/TESTING.md` shall exist.
- REQ-09: WHEN each guide's "When to run" table and the central shared gate rule are inspected, module-private, shared API/value, shared-fixture and global shared-file changes shall map to required suites or an Integration decision, and the mandatory full desktop and Qt-free gates shall remain unchanged.
- REQ-06: WHEN a pre-split item is removed in an isolated trial or a forbidden path is changed, the parity or scope check shall fail and the result shall record T1/G1/L1 as blocked until restoration/reversion; executable, CMake or test-command changes shall require a P4 rerun before release.

## Implementation Notes

### Implementation (2026-12-29)

- Replaced `TESTING.md` with the Integration-owned central index: build options, canonical desktop/Qt-free gates and iteration selector, guard/integration/isolation commands linking `tests/architecture/inventory.md`, suite roster, `## Test file layout` and `## Suites and commands` anchors, shared fixtures, shared gate rule (gates remain mandatory until separate test-optimization acceptance), ownership/hotspot map with owner-only edit and approval rule, shared conventions, and links to the five module guides.
- Created `tests/simulation/TESTING.md`, `tests/interaction/TESTING.md`, `tests/gui/TESTING.md`, `tests/tools/TESTING.md` and `tests/source-interaction/TESTING.md` with module-owned suites/files, direct/focused commands, coverage boundary, outside-module checks and "When to run" tables. Interaction inherited both I1/I2 evidence mappings with Qt residuals; Tools and Source Interaction stay minimal with no invented suites; GUI documents the desktop suite while it remains in `src/space-view-test.cpp`.
- Created trusted scope `tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` (base `ef820a948222272270ad998d110f1bac3b82a6b2`; allowed paths: `TESTING.md`, the five guides, the scope record and this result).
- Commits: `c7b5143` (split and scope), `e298945` (inventory link in central index), `36adb02` (gate-boundary, owner-approval and trigger wording clarifications), `46e5dea` (review fix to Tools directory state wording).
- Protected paths unchanged; `tests/architecture/TESTING.md` does not exist; ticket files untouched.

### Follow-up review patch (2026-12-29)

- Reworded `tests/gui/TESTING.md` shared public API/value "When to run" row, module-private row and Outside-module checks so focused GUI parity selectors are never offered as an alternative to the mandatory gates: the full desktop suite and Qt-free core gate are required on the final code state per the central index.
- Re-ran `python3 tests/architecture/test_guards.py --root .` (125 passed, 0 failed) and `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` (`LOCAL VERIFICATION PASSED`); pre-split parity recheck found 0 missing of 126 backticked units and all pre-split headings preserved; all `TESTING.md#` references still target the two existing headings.

### Pre-split section-to-new-location map

| Pre-split `TESTING.md` section | New location(s) |
| --- | --- |
| Build options | `TESTING.md#build-options` |
| Suites and commands (canonical desktop/Qt-free gates, iteration selector, guard/integration commands, roster and direct-run command) | `TESTING.md#suites-and-commands`; module suite tables and direct/focused commands in `tests/simulation/TESTING.md#suites-and-commands`, `tests/interaction/TESTING.md#suites-and-commands`, `tests/gui/TESTING.md#current-desktop-qt-suite`, `tests/tools/TESTING.md`, `tests/source-interaction/TESTING.md` |
| Desktop Qt suite, focused/DPR 2 commands and native GUI instructions | `TESTING.md#suites-and-commands` and `tests/gui/TESTING.md#current-desktop-qt-suite`, `#native-x11-check` |
| Evidence mappings — `fixtures.h` schema/usage | `TESTING.md#shared-fixtures`; `tests/simulation/TESTING.md#fixture-use`; `tests/interaction/TESTING.md#fixture-use` |
| Evidence mappings — I1 S0-intent replay mapping | `tests/interaction/TESTING.md#evidence-mappings` (with Qt residuals retained) |
| Evidence mappings — I2 S0/S4 evidence mapping and no-desktop-switch note | `tests/interaction/TESTING.md#evidence-mappings` (with Qt residuals retained) |
| Conventions — oracle rule, geometry/roles/startup ownership, AD-18 ownership | `TESTING.md#conventions` |
| Conventions — GUI test placement and layout/native-check rule | `tests/gui/TESTING.md#conventions` and `#native-x11-check` |

### Verification performed (2026-12-29, final docs commit `46e5dea`)

- `python3 tests/architecture/test_guards.py --root .`: 125 passed, 0 failed.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-4-split-test-documentation-by-owner.json`: `LOCAL VERIFICATION PASSED` (live guards, 125/125 fixtures, trusted scope check).
- Pre-split parity extraction from `git show ef820a948222272270ad998d110f1bac3b82a6b2:TESTING.md` against the central index and five guides: 126/126 backticked commands/suites/CTest/selectors/paths/fixtures/guard/isolation/native units present; all 5 pre-split headings present across the split; every required command literal found.
- Inbound anchor check (`git grep -n 'TESTING\.md#' HEAD` at `46e5dea`): 7 matching lines / 9 occurrences; every actual link targets `#suites-and-commands` or `#test-file-layout`, and both headings exist in the new index (0 unresolved).
- Isolated missing-reference trial (removing the `background drag` row from a trial copy of the Interaction guide): parity check reported `PARITY FAILED: 3 missing pre-split item(s)` and exited 1; T1/G1/L1 remain blocked until restored (ticket gate files untouched).
- Isolated forbidden-path trial (detached worktree at `46e5dea` plus untracked `src/forbidden-trial.txt`): `guard.py scope` reported `out-of-scope-path` and exited 1; T1/G1/L1 remain blocked until reverted.
- Changed paths since baseline (including this result): `TESTING.md`, the five `tests/<module>/TESTING.md` guides, `tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` and this result; protected-path diff (`src`, CMake, allowlist, guard/scripts, inventory, `AGENTS.md`) is clean and no `tests/architecture/TESTING.md` exists.
- Matrix coverage: CONTENT_PARITY/ANCHORS by parity+anchor checks; EMPTY_MODULES_AND_GUI, MIGRATION_MAP, OWNERSHIP_AND_SCOPE, SHARED_HOTSPOTS, CHANGE_TRIGGERS and NO_BEHAVIOR_CHANGE by inspection plus clean protected diff; FAILURE_BLOCK by both isolated trials and unchanged T1/G1/L1 gate records.
- Documentation-only change: per repository rule the full desktop suite and integration were not rerun; no executable, CMake or test-command changed, so the P4 receipt stays valid and no P4 rerun is triggered.

## Plan Change Log

## Review Triage Log

### 2026-12-29 — Review pass
- verdicts: 2 findings — high 0, medium 0, low 2, false 0, maybe-false 0
- findings:
  - `[low]` `[patch]` (quick) `tests/tools/TESTING.md` claimed `tests/tools/` contains only the placeholder `CMakeLists.txt`, which is false once this guide exists there — reworded to state that alongside this guide the directory contains only the placeholder `CMakeLists.txt` (commit `46e5dea`).
  - `[low]` `[patch]` (quick) result evidence claimed 14 repository `TESTING.md#` references — corrected to the tracked count at `46e5dea` (`git grep -n 'TESTING\.md#' HEAD`: 7 matching lines / 9 occurrences), all linking to the two existing anchors with 0 unresolved.

### 2026-12-29 — Review pass
- verdicts: 1 findings — high 0, medium 1, low 0, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` (quick) `tests/gui/TESTING.md` shared public API/value "When to run" row and Outside-module checks offered focused GUI parity selectors as an alternative ("or") to the mandatory full desktop suite and omitted the mandatory Qt-free core gate, contrary to REQ-09 and the central shared gate rule — rewrote the shared API/value row, Outside-module checks and module-private row to require the full desktop suite and the Qt-free core gate on the final code state per the central index.

## Design Notes

- Central index owns shared contract: build options, canonical gates/iteration command, shared conventions, shared-fixture rules and Simulation test-owner assignment, native GUI serialization, guard/inventory links, ownership table, gate rule and links to all five module guides. Module guides own only their module's suites/files/commands/coverage boundaries and "When to run" table; they reference shared rules instead of overriding them.
- Section mapping: Build options -> central; Suites and commands gates/roster -> central plus each module guide's suite rows and direct/focused commands; shared `fixtures.h` mapping -> central; I1 and I2 evidence-mapping tables -> Interaction guide (with Qt residual column); oracle and AD-18 ownership conventions -> central; GUI layout/native-change convention -> GUI guide. Add `## Test file layout` to `TESTING.md` with paths to guides so the existing `#test-file-layout` inbound reference resolves.
- Content parity is checked by extracting pre-split headings, backticked commands/suites/paths/identifiers and headings from `git show <base>:TESTING.md` and asserting each unit exists in the new central/guide set; an isolated trial omitting one mapped item must fail. Guides stay concise and do not duplicate the full shared rules.
- Scope record uses base `ef820a948222272270ad998d110f1bac3b82a6b2`; because the guard trusts the first commit adding the scope file, commit docs and scope before running local verification, then keep result updates as a record-only commit. Documentation-only change does not rerun the full desktop suite or integration.

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` -- expected: existing guard fixtures pass unchanged.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` -- expected: `LOCAL VERIFICATION PASSED` (guards, fixtures, trusted scope check) on the clean committed documentation change.
- Temporary extraction/parity check outside the repo over `git show ef820a9:TESTING.md` and the split documents -- expected: zero missing pre-split units on the real split; isolated trial with one row removed reports a missing item and blocks T1/G1/L1.
- Repository search for `TESTING.md#` plus heading lookup -- expected: every reference to `#suites-and-commands` and `#test-file-layout` resolves.
- Changed-path listing and protected-file diff against `ef820a9` -- expected: only `TESTING.md`, the five guides, scope record and this result changed; forbidden-path trial fails scope check and remains blocked.

**Manual checks:**
- Inspect the ownership table, each guide's "When to run" table, shared gate rule, minimal Tools/Source Interaction guides and the migration map in this result.

## Auto Run Result

Status: built

Summary of implemented change: Split the monolithic `TESTING.md` into an Integration-owned central index and five module-owned guides (`tests/simulation/TESTING.md`, `tests/interaction/TESTING.md`, `tests/gui/TESTING.md`, `tests/tools/TESTING.md`, `tests/source-interaction/TESTING.md`) with explicit ownership, shared fixtures/gate rules, native GUI serialization, guard/inventory links, preserved inbound anchors (`#suites-and-commands`, `#test-file-layout`) and module "When to run" tables. Tools and Source Interaction guides are minimal with no invented suites; GUI documents the current `src/space-view-test.cpp` desktop suite; Interaction retains I1/I2 evidence mappings with Qt residuals. Added the trusted documentation-only scope record and recorded the migration map and verification evidence in this result. A follow-up review pass corrected the GUI guide so focused parity selectors never replace the mandatory full desktop suite and Qt-free core gate. No ticket files were edited and the ticket status remains orchestrator-owned.

Files changed:
- `TESTING.md` — Integration-owned central index and shared test contract.
- `tests/simulation/TESTING.md` — Simulation-owned guide for six pure suites, fixture use, coverage boundary and triggers.
- `tests/interaction/TESTING.md` — Interaction-owned guide for three suites, I1/I2 evidence mappings, fixtures, coverage boundary and triggers.
- `tests/gui/TESTING.md` — GUI-owned guide for the current desktop Qt suite, focused/DPR 2 commands, legacy checks, native X11 gate and triggers.
- `tests/tools/TESTING.md` — minimal Tools-owned guide with planned gates and no invented suites.
- `tests/source-interaction/TESTING.md` — minimal Source Interaction-owned guide with planned gates and no invented suites.
- `tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` — trusted scope record for the allowed documentation, scope and result paths.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-split-test-documentation-by-owner-result.md` — plan, migration map, verification evidence, review triage and result.

Review findings breakdown: first pass 2 findings — high 0, medium 0, low 2, false 0, maybe-false 0; patched 2 (both low), deferred 0, rejected 0. Follow-up pass 1 finding — high 0, medium 1, low 0, false 0, maybe-false 0; patched 1 (medium), deferred 0, rejected 0. Total patched by verdict: high 0, medium 1, low 2. Follow-up review recommendation: false (follow-up pass patched no high finding).

Verification performed: first pass at docs commit `46e5dea`: `python3 tests/architecture/test_guards.py --root .` 125/125 passed, `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` passed (`LOCAL VERIFICATION PASSED`), pre-split parity 126/126 backticked units and 5/5 headings, tracked anchor search resolved to the two existing headings, isolated missing-reference trial failed parity with 3 missing items (exit 1), isolated forbidden-path trial failed with `out-of-scope-path` (exit 1), changed-path/protected-path diff clean and no `tests/architecture/TESTING.md`. Follow-up review pass after the GUI guide patch: `python3 tests/architecture/test_guards.py --root .` 125/125 passed, `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-4-split-test-documentation-by-owner.json` passed (`LOCAL VERIFICATION PASSED`), pre-split parity recheck 0 missing of 126 backticked units, and `TESTING.md#` references still resolve to `## Suites and commands` and `## Test file layout`. Documentation-only change; per repository rule the full desktop suite and integration were not rerun, and no P4 rerun is triggered because no executable, CMake or test-command changed.

Residual risks: T1, G1 and L1 remain blocked until the program owner records acceptance of the 13.4 split alongside P4 in the gate records; module guide content should be reconciled if the later GUI source relocation or T1/L1 suite registration changes the documented file/suite layout.

