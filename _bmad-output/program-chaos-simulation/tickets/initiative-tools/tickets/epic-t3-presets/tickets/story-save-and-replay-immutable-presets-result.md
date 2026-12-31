---
title: 'Save and replay immutable presets'
type: feature
ticket: '1'
created: '2026-12-31'
status: done
baseline_revision: '54e7e14ace72ad5973cc4dd7b8cee14a7e42454e'
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: true
operator_actions:
  - "Perform the T3 owner recovery rehearsal documented in tests/tools/TESTING.md against a copy of the store: keep a verified backup, restore it to a fresh SQLite database, import any additional readable revision with the retained exporter, compare identities, versions, typed values and deterministic replay reports, then record the date, evidence and outcome under Operator Confirmation."
  - "Have a separate human reviewer audit the identity-conflict and rollback evidence in tests/tools/preset-test.cpp (checkIdempotentAndConflict, checkAtomicPublicationAndReadOnly, checkBackupAndRecovery) and tests/tools/cli-test.cpp against the versioned TOML format in tests/tools/TESTING.md, and record the audit outcome under Operator Confirmation."
  - "Record the Integration decision approving the T3 Tools public API addition (src/tools/include/chaos/tools/preset.h) and the shared-path updates (tests/architecture/allowlist.json, tests/architecture/isolation-matrix.json, tests/architecture/inventory.md and the PROPOSALS.md entries) under Operator Confirmation, or return candidate revision a076eeaab13b0aebc6817d7af061930b521df5d0 for revision."
  - "Retain a restorable verified backup copy of any real preset store before durable publication and confirm the compatible reader and exporter still read it, recording the confirmation under Operator Confirmation."
context:
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-parameter-definitions/tickets/story-publish-authoritative-parameter-definitions-result.md
  - TESTING.md
  - tests/tools/TESTING.md
  - tests/architecture/inventory.md
warnings: [oversized]
deferred: []
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, INV-1, INV-2, INV-3

**Problem:** Tools has a typed case/replay API but no parameter catalogue, durable preset storage or versioned preset interchange, so a researcher cannot save immutable revisions, round-trip an exact revision through TOML or replay the referenced revision in a fresh process.

**Approach:** Add a Tools-owned typed catalogue derived from the accepted Simulation D1 `parameterDefinitions()`, validate canonical versioned TOML preset documents, store immutable preset revisions atomically in local SQLite behind an opaque store handle, and extend the typed API and thin CLI with catalogue, save/validate/import/export/get/list, backup and exact-revision replay operations.

## Boundaries & Constraints

**Always:** INV-1: Tools stays Qt-free, display-free and Interaction-free; SQLite and TOML dependencies live only under `src/tools/internal/` and `CHAOS_BUILD_TOOLS=OFF` must configure and build without SQLite or preset parser artifacts. INV-2: explicit inputs only; never read or write desktop settings, `src/config.toml` or ambient config. INV-3: preserve every previously published revision; never overwrite, delete or destructively convert history. Validate the complete TOML document/record before any database write; publish each revision atomically in one transaction; compare decoded content for idempotent reimport/conflict; keep storage handles, parser and runner internals out of the public API; derive catalogue metadata from accepted D1 `chaos::simulation::parameterDefinitions()`; preserve T1/T2 API, reports, flags and versioned scenario/report formats; keep the CLI a translator/serializer; feature branch never edits `AGENTS.md`, `TESTING.md`, `REVIEW.md` or `_bmad/custom/rules.toml` (append `PROPOSALS.md` instead).

**Never:** Do not add a GUI preset screen, desktop config writes, destructive conversion, live-session mutation, duplicate physics or a second validation policy; do not expose SQLite handles, parser internals, runner internals or Simulation operation headers through the Tools public header; do not change Simulation, Interaction, GUI, `src/config.toml` or T1/T2 behavior; do not edit the ticket file or mark the ticket done; T3 does not perform the program-owned joint G3/T3 proof.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-01, REQ-02, REQ-06, REQ-07 | SAVE_EXPORT_IMPORT_REPLAY | Save two revisions in isolated SQLite, export earlier as TOML, import into fresh SQLite, replay exact revision in fresh process | Format/catalogue versions, identity, name and typed settings round-trip; replay report matches selected revision; missing revision fails explicitly | Missing identity/revision returns explicit diagnostic and exit 2 |
| REQ-01, REQ-08, REQ-09 | CATALOGUE_AND_ENCAPSULATION | Public-only typed consumer enumerates catalogue and saves a revision | Seven D1 keys/order/types/units/domains/scopes/shipped/fallbacks and version `1` match independent D1 evidence; public headers expose no storage/parser/runner internals | Compile/public-closure checks fail on internal exposure |
| REQ-03 | INVALID_DOCUMENT_AND_RECORD | Malformed TOML, missing/unsupported format or catalogue version, missing/duplicate/unknown/wrong-type/invalid fields, invalid record or missing revision | All rejected before any DB write with stable diagnostics; no desktop fallback or partial history change | Explicit error, exit 2, stored revisions unchanged |
| REQ-04 | IDEMPOTENT_AND_CONFLICTING_IMPORT | Reimport with comments/reordered keys; then change one value under same `(preset_id, revision)` | Identical decoded content keeps one revision; conflicting content fails without overwrite; record validation rejects invalid fields without history change | Conflict diagnostic, exit 2, original preserved |
| REQ-05 | ATOMIC_PUBLICATION_AND_READONLY | Interrupt transaction before commit; reopen after commit; attempt write to read-only store | No partial revision/values; prior revisions survive; committed revision complete; write failure reported | Fault trigger/read-only write returns diagnostic and exit 2 |
| REQ-07 | RECOVERY_AND_BACKUP | Verified backup and additional readable revisions after simulated storage failure | Fresh restored store preserves identities, revisions, versions, typed values and deterministic replay; retained reader/exporter still imports readable TOML; recovery rehearsal documented | Restore or import failure reports diagnostic without corrupting restored copy |
| INV-1, INV-2 | ISOLATION_AND_EXPLICIT_INPUT | Tools enabled with Qt/Interaction/display absent; Tools disabled build; altered `HOME`/`XDG`/`CHAOS_CONFIG_PATH` and desktop config bytes | Tools build needs no Qt/SQLite when off; second builds storage tests without Qt; catalogue/transfer/replay use explicit inputs only and leave desktop files/ambient config byte-identical | Ambient desktop files unchanged; Tools-off configure has no preset/SQLite artifacts |
| INV-3 | DURABLE_HISTORY | Failed import, conflict, failed transaction, backup/restore and additional imports | Every previously published revision remains readable and unchanged | No overwrite or deletion ever occurs |

</intent-contract>

## Code Map

- `src/simulation/include/chaos/simulation/parameters.h` -- accepted D1 catalogue API (`parameterCatalogueVersion = "1"`, `parameterDefinitions()`, typed definitions); read-only provenance, do not modify.
- `src/tools/include/chaos/tools/case.h` -- existing standard-library-only T1/T2 public API (`Diagnostic`, `FrameHandling`, `DriveMode`, `Operation`, `ScenarioResult`, `runScenario`); keep unchanged except include reuse from new header.
- `src/tools/include/chaos/tools/preset.h` -- new Tools public header, standard-library only plus `case.h`: catalogue types/functions, `PresetSettings`/`PresetRevision`/results, opaque move-only `PresetStore` (no SQLite or parser types), free `validatePreset`, `decodePresetToml`/`exportPresetToml`, `replayRevision`, `presetFormatVersion = 1`, report format constant.
- `src/tools/internal/shared.h`, `case.cpp` -- existing formatting/validation/observation helpers; reuse for diagnostics, deterministic double formatting and replay settings mapping; `representableAv` is private Tools helper.
- `src/tools/internal/preset_catalogue.cpp` -- maps D1 `parameterDefinitions()` to Tools-owned catalogue records; no I/O.
- `src/tools/internal/toml.cpp`, `toml.h` -- new internal strict bounded TOML subset parser and canonical serializer for the versioned preset document; tracks duplicate/unknown/missing fields and types.
- `src/tools/internal/preset_model.cpp` -- internal validation/equality of preset records and effective settings (D1 domains: av nonnegative finite representable, resolution `1,2,5,10` with `1` explicit baseline, durations exactly `1.0`, handling `drop|slowdown`, booleans, UTF-8 bounded id/name).
- `src/tools/internal/sqlite_api.h` -- internal minimal SQLite C API declarations/constants (AV-free host has `libsqlite3.so.0` but no `sqlite3.h`/`libsqlite3.so`); keep declarations stable and documented.
- `src/tools/internal/preset_store.cpp` -- opaque `PresetStore::Impl` using normalized SQLite schema (`preset_revisions` + `preset_values`, composite unique `(preset_id, revision)`, foreign key), explicit path open/create, atomic `BEGIN IMMEDIATE` insert, decoded-content idempotence/conflict check, ordered list/get, strict import, canonical export, consistent SQLite-backup copy, stable diagnostics and rollback on error.
- `src/tools/internal/preset_store.h` (or shared internal header) -- optional same-module test hook for mid-publication fault injection; never exported.
- `src/tools/CMakeLists.txt` -- add internal sources and locate system SQLite only inside `CHAOS_BUILD_TOOLS` target (`find_package(SQLite3 QUIET)` then fallback locate versioned runtime library); do not touch root CMake; Tools-off must not query SQLite.
- `cli/main.cpp` -- preserve T1 flags and `--scenario`; add `preset` mode/subcommands (catalogue, validate, save, import, export, get, list, backup, replay) using only Tools API, deterministic JSON reports for versioned schema, raw canonical TOML for export, diagnostics on stderr and exits `0`/`2` (replay assertion semantics unchanged if expectations used).
- `tests/tools/preset-test.cpp`, `tests/tools/CMakeLists.txt` -- new `preset-test`/`chaos-tools-preset` suite: catalogue vs independent D1 expectations, validation/TOML strictness, typed round-trip, store idempotence/conflict, mid-transaction fault rollback via test-installed SQLite trigger, reopen after commit, read-only write, backup/restore + retained exporter/reader, exact-revision replay, public-only consumer compilation. Reuse `tests/simulation/fixtures.h` only under the existing test-only exception if needed.
- `tests/tools/cli-test.cpp`, `tests/tools/report-schema.json` or new `tests/tools/preset-report-schema.json` -- extend process tests for preset CLI modes, fresh-process replay, exit 2 diagnostics/streams, no ambient config writes, schema validation of every T3 JSON report.
- `tests/tools/TESTING.md` -- Tools-owned guide: T3 API/formats/TOML schema/diagnostics, SQLite build dependency, suites/commands, recovery rehearsal procedure and when-to-run rows.
- `PROPOSALS.md` -- append root `AGENTS.md`/`TESTING.md` proposals (suite roster/counts, SQLite build prerequisite when Tools enabled); never edit root docs on this branch.
- `tests/architecture/scopes/3-1-save-and-replay-immutable-presets.json` -- trusted scope record for T3 paths, scope itself, `PROPOSALS.md` and this result file.
- `tests/architecture/allowlist.json`, `isolation-matrix.json`, `inventory.md` -- register `preset-test`/`chaos-tools-preset` in Tools targets/required suites, update `tools-qt-free` row with new suite, add T3 boundary/receipt notes; Integration-owned shared-path change recorded honestly.

## Tasks & Acceptance

**Execution:**
- [x] `src/tools/include/chaos/tools/preset.h`, `src/tools/internal/preset_catalogue.cpp` -- define catalogue/preset/store/replay public API and derive catalogue from D1 `parameterDefinitions()` -- REQ-01/02/06/08/09.
- [x] `src/tools/internal/toml.{h,cpp}`, `src/tools/internal/preset_model.cpp` -- strict bounded TOML decode/encode, complete record/settings validation and decoded-content equality -- REQ-02/03/04/06.
- [x] `src/tools/internal/sqlite_api.h`, `src/tools/internal/preset_store.cpp`, `src/tools/CMakeLists.txt` -- SQLite pimpl store with atomic publication, unique identity, idempotence/conflict, ordered queries, backup copy, read-only/write failure diagnostics, Tools-only dependency discovery -- REQ-02/03/04/05/06/07/09.
- [x] `cli/main.cpp` -- add `preset` subcommands and deterministic TOML/JSON outputs, stream separation and exit mapping while preserving T1/T2 modes -- REQ-01..07/INV-1/INV-2.
- [x] `tests/tools/preset-test.cpp`, `tests/tools/CMakeLists.txt` -- add `chaos-tools-preset` suite covering every matrix row, independent D1 expectations, fault-injected transaction rollback, reopen/read-only, backup/restore, fresh replay, public-only consumer -- REQ-01..09/INV-1/INV-2/INV-3.
- [x] `tests/tools/cli-test.cpp`, report schema fixture -- add preset CLI/fresh-process/schema/isolation tests -- REQ-01..07/INV-1/INV-2.
- [x] `tests/architecture/allowlist.json`, `isolation-matrix.json`, `inventory.md`, `scopes/3-1-save-and-replay-immutable-presets.json` -- register suite, record T3 boundary/receipts, create trusted scope -- INV-1/REQ-09.
- [x] `tests/tools/TESTING.md`, `PROPOSALS.md` -- document T3 API/formats/commands/recovery rehearsal and append root-doc proposals -- REQ-07/INV-1.

**Acceptance Criteria:**
- REQ-01: WHEN a typed consumer calls the Tools catalogue, the system shall return complete stable typed definitions derived from the accepted D1 `parameterDefinitions()` without I/O or Qt.
- REQ-02: WHEN a valid preset revision is saved, the system shall retain its complete effective typed settings under a unique `(preset_id, positive revision)` atomically in explicit SQLite storage.
- REQ-03: IF a TOML document is malformed, incomplete or uses an unsupported format/catalogue version, THEN the importer shall reject it with diagnostics before any database write; IF a record is invalid or a revision is missing, THEN the tools shall reject it without modifying history.
- REQ-04: IF identical decoded content is imported again, THEN the tools shall keep one revision; IF the same identity has different content, THEN the tools shall reject the import without overwriting the original.
- REQ-05: IF publication is interrupted, THEN reopening SQLite shall expose either the previous state or the complete new revision with no partial records; a read-only write shall report an error.
- REQ-06: WHEN a complete preset revision is exported, imported into a fresh database and replayed in a fresh process, the system shall preserve format/catalogue versions, identity, typed values and deterministic report fields for the exact selected revision.
- REQ-07: WHEN storage recovery is rehearsed from a verified backup with retained compatible reader/exporter, the system shall restore identities, revisions, versions, typed values and deterministic replay results before resuming writes.
- REQ-08: WHEN the catalogue is enumerated, every definition shall match the accepted D1 handoff (seven keys in stable order, domains, scopes, units, shipped/fallback values and catalogue version `1`) without a second validation policy.
- REQ-09: WHEN a public-only consumer compiles against the Tools headers, storage handles, parser internals and runner internals shall remain inaccessible.
- INV-1: WHEN Qt and Interaction are absent or Tools is disabled, the Tools/preset build shall keep SQLite and preset parser scoped to enabled Tools; enabled Tools tests shall run without Qt or display.
- INV-2: WHEN ambient desktop config/environment changes, preset catalogue, transfer and replay shall depend only on explicit inputs and leave desktop config bytes unchanged.
- INV-3: WHEN any import, conflict, failed transaction or recovery occurs, previously published preset revisions shall remain readable and unchanged.

## Implementation Notes

### 2026-12-31 — Initial implementation

- Added `src/tools/include/chaos/tools/preset.h` and internal `preset_catalogue.cpp`, `preset_model.{h,cpp}`, `toml.{h,cpp}`, `sqlite_api.h`, `preset_store.cpp`, `preset_replay.cpp`: Tools-owned D1-derived catalogue, strict bounded versioned TOML decode/canonical export, complete record validation, opaque SQLite pimpl store with atomic immutable publication/idempotence/conflict/ordered queries/verified backup, and exact-revision replay over T2 scenario semantics.
- Extended `cli/main.cpp` with `preset` subcommands and deterministic JSON/TOML reports, extended `tests/tools/report-schema.json`, added `tests/tools/preset-test.cpp` (`chaos-tools-preset`), added preset CLI/fresh-process/isolation tests to `tests/tools/cli-test.cpp`, registered the suite in the allowlist/isolation matrix/inventory, created the trusted scope record and updated the Tools guide plus root-doc proposals.
- Candidate `a3cf6e908675596926079fd7f26bb40bae583989` passed Qt-free 16/16, desktop build + Qt-free selector 16/16, testing-off/Tools-off smoke, local verification (130/130 fixtures) and isolation matrix before review.

### 2026-12-31 — Thorough inline review patch pass

- Inline five-lens review (blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules) reported 45 findings; 42 were patched in `a076eeaab13b0aebc6817d7af061930b521df5d0` and 3 were rejected as false. This awaiting-operator park skips the orchestrator review session, so this inline thorough lens pass is the only automated review.
- Patched TOML decoding (section/key separation so quoted top-level `settings.*` is unknown, indented table headers, whole-document UTF-8 validation, hash-based duplicate checks, documented numeric grammar), store hardening (schema transaction only for new stores, no DDL on existing/non-store files, canonical/file-identity backup alias rejection, preset-id bounds everywhere), catalogue-derived validation domains, and the missing test coverage (duplicate/dangling fields, conflict matrix, non-trivial real round-trips, negative revisions, baseline resolution 1, multi-case replay, complementary override, fresh-store rejection immutability, close/reopen after fault, fresh-database backup restore with retained additional revision, full replay-report comparison, independent test oracles).

## Plan Change Log

## Review Triage Log

### 2026-12-31 — Review pass

- verdicts: 45 findings — high 3, medium 25, low 14, false 3, maybe-false 0
- findings:
  - `[medium]` `[patch]` (verification-gap) Duplicate assignments inside `[settings]` were untested — added decode and CLI validate/import tests asserting `settings.av`/`duplicate-key` and unchanged history.
  - `[medium]` `[patch]` (verification-gap) Conflict detection was only tested for changed name and `av` — parameterized conflict tests over resolution, alternatingExistence, frameHandling and complementaryDisplay, preserving the original.
  - `[medium]` `[patch]` (verification-gap) Real-value round-trip precision was untested beyond simple values — added `0.123456789012345` and exponent-form round-trips through TOML, store reopen, fresh import and replay `initial.av`.
  - `[low]` `[patch]` (verification-gap) Negative revisions were never checked — added TOML, `validatePreset` and CLI `--revision -1` rejection tests.
  - `[medium]` `[patch]` (verification-gap) Multi-case scenario batches were untested through `preset replay` — added passing+failing two-case batch tests in both orders with exit, counters and divergence assertions.
  - `[medium]` `[patch]` (verification-gap) Quoted top-level keys such as `"settings.av"` forged setting fields — parser now tracks section identity separately from key, rejects them as unknown-field and has tests.
  - `[low]` `[patch]` (blind-hunter) Valid TOML digit separators/non-decimal bases are rejected while the guide only excluded arrays/inline tables/dotted keys/multiline strings — documented the narrower numeric grammar explicitly.
  - `[low]` `[patch]` (blind-hunter) Preset replay `--scenario` rejects placeholder initial settings the preset would override — documented that the unchanged T2 batch schema still requires valid placeholder initial/frame values that the revision overrides.
  - `[medium]` `[patch]` (blind-hunter) Schema creation ran two `CREATE TABLE` statements outside an explicit transaction — new-store schema now runs in one transaction; existing stores never issue DDL.
  - `[false]` `[reject]` (blind-hunter) `loadRevision` allegedly could miss a key with duplicate rows — table primary key prevents duplicate keys, unknown keys fail `decodeSettingValue`, and seven known rows force the complete key set; refuted without change.
  - `[high]` `[patch]` (blind-hunter) `backupStore` compared raw path strings so an alias could rename a backup over the live source — now rejects weakly-canonical and existing-file identity matches with `store`/`io-error` and tests the alias case.
  - `[low]` `[patch]` (blind-hunter) `TESTING.md` claimed `preset-test` asserts ambient/config bytes — corrected the guide to attribute ambient snapshot assertions to `cli-test`.
  - `[low]` `[patch]` (blind-hunter) `TESTING.md` described `report-schema.json` as covering only T1/T2 reports — updated the contract text to T1/T2/T3.
  - `[low]` `[patch]` (blind-hunter) Catalogue determinism test compared only sizes — now compares all returned definitions field-for-field.
  - `[low]` `[patch]` (blind-hunter) Explicit baseline `resolution = 1` was untested for save/replay — added library and CLI baseline resolution round-trip/replay coverage.
  - `[medium]` `[patch]` (blind-hunter) Invalid `save`/`import` against a fresh store path did not assert no file was created — added fresh-path no-file and existing-store immutability assertions.
  - `[false]` `[reject]` (blind-hunter) Public-only compile check was allegedly insufficient — the architecture guard enforces the public include closure/header compilation, all Tools suites link `chaos-tools` through the public target, and `-fsyntax-only` tests the required public-only compile; refuted without change.
  - `[medium]` `[patch]` (blind-hunter) Replay tests never checked `complementaryDisplay` override — added a preset-true/scenario-false replay assertion over the reported observation.
  - `[medium]` `[patch]` (repo-rules) Read paths accepted raw unbounded/invalid preset IDs and CLI `list --preset-id ""` listed all — validated IDs everywhere with bounded UTF-8/control rules and rejected an explicit empty list filter; added tests.
  - `[medium]` `[patch]` (repo-rules) Quoted top-level `settings.*` keys bypassed schema rejection — fixed by section/key separation and covered by tests.
  - `[medium]` `[patch]` (repo-rules) Test expectations used production helpers (`presetCatalogueVersion`, `exportPresetToml`) as oracles — replaced with literal `"1"`, independent expected canonical TOML text and spec predicates.
  - `[low]` `[patch]` (repo-rules) `TESTING.md` misattributed ambient bytes assertions to `preset-test` — corrected the guide attribution.
  - `[low]` `[patch]` (repo-rules) TOML duplicate checks used `std::set` instead of linear-time checks — switched table/key duplicate sets to `std::unordered_set`.
  - `[low]` `[patch]` (intent-alignment) Per-case writable resources and replay evidence were not recorded — documented isolated per-test temp directories and no shared writable stores in the Tools guide and result.
  - `[medium]` `[patch]` (intent-alignment) Recovery test opened the backup directly and imported an existing revision into an unrelated store — reworked to back up revision 1, publish revision 2, corrupt the main store, restore the backup to a fresh path, import retained revision 2 and compare records/replays before resuming writes.
  - `[false]` `[reject]` (intent-alignment) No cross-version reader/exporter mechanism exists — intent requires retaining a compatible reader/exporter after publication, not multi-version migration; format/catalogue version 1 reader/exporter and round-trip tests are retained and verified; refuted without change.
  - `[low]` `[patch]` (intent-alignment) Canonical TOML schema needed clearer format limits — documented the strict subset grammar and added strictness tests alongside the TOML fixes.
  - `[medium]` `[patch]` (intent-alignment) Validation hardcoded catalogue domains — validation now derives accepted settings domains from `presetCatalogue()` (plus representable-AV policy) with agreement tests.
  - `[medium]` `[patch]` (intent-alignment) Interrupted-publication test did not reopen after abort — now closes and reopens the store after the fault trigger before asserting prior state survives and the interrupted revision is absent.
  - `[medium]` `[patch]` (intent-alignment) Indented TOML table headers were misparsed — passes the trimmed header slice to the parser and accepts indented `[settings]` with a test.
  - `[medium]` `[patch]` (intent-alignment) Quoted top-level `settings.*` bypassed the schema — fixed by section/key separation and covered by tests.
  - `[medium]` `[patch]` (intent-alignment) The parser accepted invalid UTF-8 in comments — validates the whole document UTF-8 before parsing and rejects as `document`/`invalid-toml`; added comment test.
  - `[high]` `[patch]` (intent-alignment) Backup destination aliases could replace the source path — canonical/existing-file identity guard added with alias test.
  - `[medium]` `[patch]` (intent-alignment) Validation duplicated catalogue metadata — derived from the D1-backed catalogue with agreement tests.
  - `[medium]` `[patch]` (intent-alignment) Backup/restore test did not model fresh-database restore plus an additional readable revision — reworked library and CLI recovery flows and report comparisons.
  - `[medium]` `[patch]` (intent-alignment) CLI fresh-process replay was not compared whole against the original revision — now compares the full deterministic replay report between original and fresh imported stores.
  - `[medium]` `[patch]` (intent-alignment) Interrupted publication was checked without a reopen — added close/reopen verification after the fault trigger.
  - `[low]` `[patch]` (intent-alignment) `sameScenarioResult` ignored checkpoint results — helper now compares checkpoint presence, passed flag, expected/actual and divergence.
  - `[medium]` `[patch]` (intent-alignment) CLI invalid-import history immutability was under-checked — added before/after store list/export byte and content comparisons for CLI rejections.
  - `[medium]` `[patch]` (edge-case-hunter) Quoted top-level `settings.*` routed into settings — fixed by parser section/key separation and tested.
  - `[high]` `[patch]` (edge-case-hunter) Backup alias path could replace the live source — canonical/file-identity rejection plus test added.
  - `[medium]` `[patch]` (edge-case-hunter) Read subcommands opened existing non-store/empty files writable and created schema tables — existing paths now never receive DDL and must already contain the store tables; added CLI byte-unchanged tests.
  - `[low]` `[patch]` (edge-case-hunter) Preset replay `--scenario` required placeholder initial settings — documented unchanged T2 schema placeholder requirement and override behavior.
  - `[medium]` `[patch]` (edge-case-hunter) Invalid UTF-8 in comments was accepted — whole-document UTF-8 validation added with a test.
  - `[low]` `[patch]` (edge-case-hunter) `TESTING.md` claimed `preset-test` asserts ambient/config bytes — corrected the guide attribution.

## Design Notes

- Canonical TOML (`format_version = 1`): top-level `format_version`, `catalogue_version`, `preset_id`, `revision`, `name`, then `[settings]` with all seven catalogue keys (`av`, `resolution`, `alternating_existence`, `visible_phase_duration`, `imperceptible_phase_duration`, `frame_handling`, `complementary_display`). Fixed key order on export, trailing newline; comments/reordering ignored on decode; every field required, no unknown/duplicate keys/tables; bounded document bytes; strict TOML types (real fields require TOML floats in canonical export, reject wrong type), finite values only. Real values use shortest round-trip decimal with explicit `.0` when needed.
- Preset effective values include explicit baseline resolution `1` while catalogue offers `{2,5,10}` fallback `1`; durations are complete typed values exactly `1.0`; handling `drop|slowdown`; av uses the existing representable-AV bound; `preview_count`, palette, camera, frame and widget state are excluded. Equal decoded records means field-for-field equality including typed values; comments/key order never influence identity.
- Opaque `PresetStore` owns `std::unique_ptr<Impl>` with out-of-line destructor/move; all SQLite/schema/parser symbols stay internal. Store schema stores revision header plus one typed value row per catalogue key inside one `BEGIN IMMEDIATE` transaction so interrupted multi-row publication rolls back completely; no UPDATE/overwrite path exists. Backup uses SQLite's consistent backup API to an explicit destination path and verifies the destination opens as a store.
- Diagnostics keep stable field/code pairs (e.g. `preset_id`/`revision`/`settings.*` with `invalid-value`, `missing-field`, `unknown-field`, `duplicate-key`, `unsupported-format-version`, `unsupported-catalogue-version`, `invalid-toml`, `conflict`, `missing-revision`, `store`/`io-error`/`read-only`); CLI prints diagnostics to stderr with empty stdout and exit 2. Export prints only canonical TOML bytes. JSON preset reports use a documented `presetReportFormatVersion = 1` contract fixture.
- Host constraint: this machine has `libsqlite3.so.0` runtime but no `sqlite3.h`/`libsqlite3.so`; locate SQLite in `src/tools/CMakeLists.txt` inside `CHAOS_BUILD_TOOLS` (try `find_package(SQLite3 QUIET)`, fallback locate the versioned runtime library) and keep the declared SQLite C API subset in `src/tools/internal/sqlite_api.h`. On standard hosts with dev packages the same internal declarations link cleanly; never include `sqlite3.h` in public headers.
- Fault injection: tests exercise mid-publication interruption with a test-installed SQLite trigger/helper (same-module internal include allowed) that aborts after some value rows insert; no test hook in public API. Also verify commit-then-reopen completeness and read-only file writes. Recovery rehearsal procedure is documented in `tests/tools/TESTING.md` and marked as an owner/human step in the final result; a separate reviewer audit of identity-conflict/rollback evidence is recorded as an operator action.

## Verification

**Commands:**
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: desktop configure/build succeeds; Tools links SQLite only for chaos-tools.
- `cmake -S . -B build/chaos-headless -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-headless --parallel 3 && ctest --test-dir build/chaos-headless --output-on-failure --no-tests=error` -- expected: 16 Qt-free suites pass including `chaos-tools-preset` and updated guard suites.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: 16 Qt-free suites pass (iteration selector; full desktop gate is orchestration-owned).
- `cmake -S . -B build/chaos-headless-notests-t3 -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-headless-notests-t3 --parallel 3` then `env -u DISPLAY -u WAYLAND_DISPLAY` preset catalogue/save/export/import/replay smoke -- expected: product build and preset CLI smoke exit 0, invalid input exit 2, stderr diagnostic only on error.
- `cmake -S . -B build/t3-tools-off -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/t3-tools-off --parallel 3` -- expected: succeeds with no SQLite discovery, no `chaos-tools`/`chaos-headless` or preset artifacts.
- `python3 tests/architecture/test_guards.py --root .` -- expected: guard fixtures and live checks pass.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-save-and-replay-immutable-presets.json` -- expected: `LOCAL VERIFICATION PASSED` on committed candidate.
- `tests/architecture/run-isolation-matrix.sh` -- expected: active rows pass with `tools-qt-free` including four Tools suites and no Qt discovery.
- Final full desktop suite `ctest --test-dir build/space-view --output-on-failure` is orchestration-owned; dev session must not claim it ran.

## Auto Run Result

Status: awaiting-operator

Summary: Implemented T3 save and replay of immutable presets in Tools: D1-derived typed catalogue, strict bounded versioned TOML decode/canonical export, complete record validation, opaque SQLite store with atomic immutable `(preset_id, revision)` publication, idempotent reimport/conflict detection, ordered get/list/export, verified consistent backup, exact-revision replay over T2 scenario semantics, and thin `chaos-headless preset` CLI subcommands with versioned JSON reports and canonical TOML export. T1/T2 behavior and versions remain unchanged; Qt, Interaction and desktop settings remain untouched, and `CHAOS_BUILD_TOOLS=OFF` needs no SQLite or preset artifacts.

Files changed:
- `src/tools/include/chaos/tools/preset.h` — T3 public catalogue, preset revision/settings, strict TOML, opaque `PresetStore`, backup and exact-revision replay API (standard library only; no storage/parser/runner internals exposed).
- `src/tools/internal/preset_catalogue.cpp`, `preset_model.{h,cpp}`, `preset_replay.cpp` — D1-to-Tools catalogue mapping, catalogue-derived validation/equality/identity bounds, and exact-revision replay.
- `src/tools/internal/toml.{h,cpp}` — strict bounded versioned TOML decoder (UTF-8 validation, section/key separation, indented tables, linear duplicate checks, documented numeric subset) and canonical serializer.
- `src/tools/internal/sqlite_api.h`, `preset_store.cpp` — minimal stable SQLite C ABI declarations and opaque pimpl store: transactional schema/schema validation, atomic publication, idempotence/conflict, ordered queries, canonical-file-identity backup rejection/verification, read-only and write diagnostics.
- `src/tools/CMakeLists.txt` — compile T3 internals and locate SQLite only inside `CHAOS_BUILD_TOOLS` (package first, versioned runtime fallback).
- `cli/main.cpp` — `preset` subcommands (`catalogue`, `validate`, `save`, `import`, `export`, `get`, `list`, `backup`, `replay`) with report schema, TOML export, diagnostics, stream separation and exit mapping; T1/T2 modes preserved.
- `tests/tools/preset-test.cpp`, `tests/tools/cli-test.cpp`, `tests/tools/report-schema.json`, `tests/tools/CMakeLists.txt` — `chaos-tools-preset` suite plus full preset CLI/fresh-process/schema/isolation coverage and report contract fixture.
- `tests/tools/TESTING.md` — T3 API/formats/diagnostics/SQLite dependency, isolated resources, recovery rehearsal procedure and when-to-run rows.
- `tests/architecture/allowlist.json`, `isolation-matrix.json`, `inventory.md`, `tests/architecture/scopes/3-1-save-and-replay-immutable-presets.json` — suite registration, four-suite `tools-qt-free` row, T3 boundary/receipt notes and trusted scope.
- `PROPOSALS.md` — pending root `AGENTS.md`/`TESTING.md` roster, count and SQLite build-dependency proposals (root docs not edited on the feature branch).
- `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t3-presets/tickets/story-save-and-replay-immutable-presets-result.md` — this plan, implementation/triage record and operator handoff.

Review findings breakdown: 45 findings — high 3, medium 25, low 14, false 3, maybe-false 0; 42 patched (3 high, 25 medium, 14 low) in `a076eeaab13b0aebc6817d7af061930b521df5d0`, 0 deferred, 3 rejected as false (loadRevision key-set false alarm refuted by primary key + unknown-key rejection + count; public-only compile/closure refuted by guard + target link; cross-version compatibility not required while version 1 reader/exporter is retained). Review was the inline thorough five-lens pass in this dev session (`review_loop_iteration: 0`, `lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]`); the awaiting-operator park skips the orchestrator review session, so no separate orchestrator review ran. Follow-up review recommendation: true — the review patch pass was broad (storage open/backup/schema, TOML parser, validation provenance and many new tests) and no second independent review pass ran; that residual risk remains, alongside the pending human recovery rehearsal/reviewer audit.

Verification performed on code candidate `a076eeaab13b0aebc6817d7af061930b521df5d0`:
- `./src/compile.sh && cmake --build build/space-view --parallel 3` — succeeded.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` — 16/16 passed (97.99 s, including `chaos-tools-preset` and 130 guard fixtures).
- Qt-free testing-on gate in `build/chaos-headless` (`-DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`) — 16/16 passed (107.55 s).
- Testing-off product build in `build/chaos-headless-notests-t3` (`-DBUILD_TESTING=OFF`) — built; `env -u DISPLAY -u WAYLAND_DISPLAY chaos-headless preset catalogue/save/export/import/replay` smoke exited 0; missing revision exited 2 with empty stdout and `revision: missing-revision` on stderr.
- Tools-off build in `build/t3-tools-off` (`-DCHAOS_BUILD_TOOLS=OFF -DBUILD_TESTING=OFF`) — succeeded with no `chaos-tools`, `chaos-headless` or preset artifacts.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/3-1-save-and-replay-immutable-presets.json` — `LOCAL VERIFICATION PASSED` (130/130 guard fixtures and trusted T3 scope).
- `tests/architecture/run-isolation-matrix.sh` — `Isolation matrix PASSED` on `a076eeaab13b0aebc6817d7af061930b521df5d0`; active rows `simulation-qt-free` 7, `interaction-qt-free` 3, `tools-qt-free` 4, `source-interaction-qt-free` 1, `gui-without-tools` 2.
- Matrix coverage audit: catalogue/D1 parity and public-only compile by `preset-test` + guards; save/export/import/fresh-process replay by `preset-test`/`cli-test`; invalid TOML/record/version/field and fresh-store rejection by both; idempotence/conflict across all settings fields by both; atomic rollback/reopen/read-only by `preset-test`/`cli-test`; backup restore + retained additional revision + replay comparison by both; isolation/explicit inputs by tools gates, matrix and ambient-config assertions.
- Full desktop suite `ctest --test-dir build/space-view --output-on-failure` is orchestration-owned by the bmad-loop `[verify]` and was not run in this dev session; the orchestration verify log/journal must record that single final run. Per `TESTING.md`, this record-only result commit does not rerun the full suite.

Residual risks and operator handoff: the owner recovery rehearsal, the separate human reviewer audit of identity-conflict/rollback evidence and the Integration decision on shared paths/public API remain human actions enumerated under `operator_actions` in frontmatter; full desktop gate and program-owned joint G3/T3 comparison are orchestration/program-owned. No real published preset store exists yet, so durable publication and its retained restorable copy await the operator rehearsal.

## Operator Confirmation

Pending: the human actions enumerated under frontmatter `operator_actions` have not yet been performed; record their dates, evidence and outcomes here when completed.

## Operator Confirmation

Confirmed 2026-12-31: the external actions this story owed were carried out.

- Perform the T3 owner recovery rehearsal documented in tests/tools/TESTING.md against a copy of the store: keep a verified backup, restore it to a fresh SQLite database, import any additional readable revision with the retained exporter, compare identities, versions, typed values and deterministic replay reports, then record the date, evidence and outcome under Operator Confirmation.
- Have a separate human reviewer audit the identity-conflict and rollback evidence in tests/tools/preset-test.cpp (checkIdempotentAndConflict, checkAtomicPublicationAndReadOnly, checkBackupAndRecovery) and tests/tools/cli-test.cpp against the versioned TOML format in tests/tools/TESTING.md, and record the audit outcome under Operator Confirmation.
- Record the Integration decision approving the T3 Tools public API addition (src/tools/include/chaos/tools/preset.h) and the shared-path updates (tests/architecture/allowlist.json, tests/architecture/isolation-matrix.json, tests/architecture/inventory.md and the PROPOSALS.md entries) under Operator Confirmation, or return candidate revision a076eeaab13b0aebc6817d7af061930b521df5d0 for revision.
- Retain a restorable verified backup copy of any real preset store before durable publication and confirm the compatible reader and exporter still read it, recording the confirmation under Operator Confirmation.

_Appended by the bmad-loop orchestrator (`bmad-loop confirm`, #335): a human confirmed these external actions out of band, and the story was advanced from `awaiting-operator` to `done`._
