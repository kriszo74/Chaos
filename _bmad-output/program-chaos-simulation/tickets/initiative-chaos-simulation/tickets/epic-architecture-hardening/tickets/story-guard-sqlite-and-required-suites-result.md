---
title: 'Guard SQLite and required suites'
type: feature
ticket: '3'
created: '2027-01-01'
status: done
baseline_revision: 'b94cb3ba65751799794c271144e2c4e4b4ddcaa2'
route: full
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - _bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - TESTING.md
  - tests/architecture/inventory.md
  - tests/tools/TESTING.md
warnings: []
deferred: []
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-08, REQ-09, REQ-10, REQ-11, REQ-12, REQ-13, INV-1, INV-2, INV-3, INV-4, INV-5

**Problem:** The architecture guard ignores SQLite links outside Tools (audit finding 3) and omits the parameter-definitions I/O suite from required Qt-free suites (audit finding 4), so a forbidden storage dependency or a silently removed required suite can pass.

**Approach:** Reject direct SQLite links owned outside Tools across direct-library, package-target, runtime and alias forms while allowing Tools and legitimate transitive static links; add the parameter I/O suite to required suites; add guard fixtures that reject both audited failure modes and compare the policy-required Qt-free suite set with the active Qt-free isolation rows; record guard, Tools-off, isolation and orchestrator-owned full-desktop evidence.

## Boundaries & Constraints

**Always:** INV-1–INV-5 existing simulation and viewer behavior unchanged. Inspect direct links only; the final transitive link closure of static libraries is not a direct API edge. Keep the approved Tools SQLite dependency and existing guard rules, fixtures, isolation rows and tools build working. Record per-case evidence on the final candidate.

**Never:** Do not edit `src/**`, module test suites, `tests/architecture/isolation-matrix.json`, `AGENTS.md`, `TESTING.md`, `REVIEW.md`, `_bmad/custom/rules.toml`, ticket files or other tickets; do not add policy exceptions; do not mark the ticket done; do not run the full desktop suite in the dev session (orchestrator-owned, single run).

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-08, REQ-12 | SQLITE_OUTSIDE_TOOLS | Non-Tools production target directly links `sqlite3`, a SQLite package target, runtime alias/path or `sqlite3-runtime` | Guard rejects the direct link naming target, source and destination | Structured violation |
| REQ-09 | SQLITE_TOOLS | Tools target links SQLite package/runtime/direct forms | Guard and Tools build pass | No error expected |
| REQ-09 | TRANSITIVE_STATIC | Non-Tools target links a static library whose closure links SQLite | Guard accepts; no direct SQLite link violation | No error expected |
| REQ-10, REQ-12 | MISSING_IO_SUITE | Parameter I/O suite registration renamed or removed | Guard reports `missing-required-suite` for `chaos-simulation-parameter-definitions-io` | Missing suite diagnostic |
| REQ-11, REQ-13 | INVENTORY_MATCH | Policy required Qt-free names excluding `chaos-architecture-guards` equal union of active Qt-free row suites | Fixture passes | No error expected |
| REQ-11, REQ-13 | INVENTORY_DRIFT | Add an unmatched name to policy or active Qt-free row in turn | Fixture fails naming the discrepancy | Unmatched names reported |
| REQ-08, REQ-09 | TOOLS_OFF_BUILD | Fresh configure/build with `CHAOS_BUILD_TOOLS=OFF` | No SQLite discovery or SQLite link dependency in products | Build/link inspection |

</intent-contract>

## Code Map

- `tests/architecture/guard.py` -- CMake model/executor (`Target.links`, `BuildModel.aliases`, `handle_command` ~1006–1137) and direct-link checks ~1317–1410. Add alias-chain resolution and SQLite identity detection (package targets, runtime aliases/imported targets, direct library names/paths); reject direct links owned by modules other than `tools` with a new structured rule, inspecting `target.links` only (never transitive closure). Existing required-suite loop ~1561 already reports `missing-required-suite`.
- `tests/architecture/test_guards.py` -- `base_allowlist`/`make_base` ~36–151, `expect_reject`/`expect_pass` ~190, mutation helpers ~243+, isolation fixtures ~1838, live repo ~2918 and registration in `main` ~2950–3343. Add negative SQLite fixtures for each link form, positive Tools and transitive-static fixtures, a parameter-I/O missing-suite negative fixture, and an inventory-consistency fixture (read allowlist and `isolation-matrix.json`, active Qt-free rows = not planned and `qt` false, exclude `chaos-architecture-guards`; positive and both drift directions assert discrepancy names).
- `tests/architecture/allowlist.json` -- `required_test_suites` ~213–229; add `chaos-simulation-parameter-definitions-io`. No schema or exception changes.
- `tests/architecture/scopes/16-3-guard-sqlite-and-required-suites.json` -- trusted scope record (Integration owner, base above) enumerating `guard.py`, `test_guards.py`, `allowlist.json`, `inventory.md`, this scope record, the result file, `deferred-work.md` and `.bmad-loop/operator/16.3.json`; commit before implementation.
- `tests/architecture/inventory.md` -- record the new guard rule, required suite, fixtures and final receipts.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-architecture-hardening/tickets/story-guard-sqlite-and-required-suites-result.md` -- update implementation notes, verification evidence, review triage and Auto Run Result.
- `.bmad-loop/policy.toml` (gitignored local orchestrator config) -- inspect/configure the single full-desktop verify run to preserve fresh detailed CTest and QTest skip evidence before any later CTest invocation; do not run the full suite in this session.

## Tasks & Acceptance

**Execution:**
- [x] `tests/architecture/scopes/16-3-guard-sqlite-and-required-suites.json` -- create and commit the trusted scope record first -- mandatory pre-implementation gate.
- [x] `tests/architecture/guard.py` -- add alias-aware direct SQLite link rejection outside Tools, preserving Tools allowance and direct-only semantics -- REQ-08, REQ-09, REQ-12.
- [x] `tests/architecture/allowlist.json` -- add `chaos-simulation-parameter-definitions-io` to required Qt-free suites -- REQ-10.
- [x] `tests/architecture/test_guards.py` -- add SQLite positive/negative fixtures, missing parameter-I/O suite fixture, and two-way Qt-free suite inventory consistency fixtures; register all cases -- REQ-10, REQ-11, REQ-12, REQ-13.
- [x] `tests/architecture/inventory.md` -- document the new rule, required suite, fixtures and receipts -- Integration record.
- [x] Orchestrator verify configuration -- ensure the single full-desktop run preserves fresh detailed CTest/QTest skip evidence; if it cannot, record the explicit operator gate in the result -- acceptance evidence.
- [x] `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-architecture-hardening/tickets/story-guard-sqlite-and-required-suites-result.md` -- record implementation, Tools-off build, guard fixtures, all five isolation-row outcomes, orchestrator-owned full-desktop evidence status and Auto Run Result -- evidence retention.

**Acceptance Criteria:**
- REQ-08: WHEN a production module other than Tools directly links SQLite, the guard shall reject the dependency.
- REQ-09: The guard and Tools build shall allow the approved Tools SQLite dependency.
- REQ-10: WHEN the parameter-definitions I/O suite is absent from CTest registrations, the guard shall report it as missing.
- REQ-11: The guard fixtures shall compare policy-required Qt-free suite names excluding `chaos-architecture-guards` with the union of active Qt-free isolation-row suite names.
- REQ-13: WHEN either inventory has a name absent from the other, the guard fixtures shall fail with the discrepancy.
- REQ-12: The guard fixtures shall reject the two audited failure modes.
- INV-1–INV-5: Existing simulation and viewer behavior shall remain unchanged.

## Implementation Notes

- Trusted scope record `tests/architecture/scopes/16-3-guard-sqlite-and-required-suites.json` committed first as `857df83`.
- `tests/architecture/guard.py`: added `forbidden-sqlite-link` for direct `target.links` entries owned by modules other than `tools`; alias-chain resolution recognizes `SQLite::SQLite3`/`SQLite3::SQLite3`, `sqlite3-runtime`, alias chains, direct library names (`sqlite3`, `libsqlite3`, versioned `.so*`/`.a`, `-lsqlite3`) and direct paths. Only direct links are checked, so transitive static-library closure stays accepted; Tools keeps its approved links and no exception was added.
- `tests/architecture/allowlist.json`: added `chaos-simulation-parameter-definitions-io` to `required_test_suites`.
- `tests/architecture/test_guards.py`: added nine SQLite link-form negative fixtures, alias-chain and non-Tools test-target negatives, Tools positive and transitive static closure positives, parameter-I/O registered/renamed/removed fixtures, and live plus two-way drift inventory fixtures excluding `chaos-architecture-guards` from the policy side and ignoring planned/Qt rows.
- `.bmad-loop/policy.toml` (gitignored local orchestrator config): the single full-desktop verify command now writes JUnit, preserves a fresh `LastTest.log` as `build/space-view/Testing/full-desktop-lasttest.log`, records revision/status/diff evidence and fails closed unless 25 CTest cases and all 8 QTest suites show zero skips. The dev session did not run the full desktop suite.
- Implementation candidate `6416907431fac18356a016de38a69f56a61cef2f`; record-only follow-up `5d36e19` records the verification receipts in `tests/architecture/inventory.md`. Result file is parent-owned and remains for finalization.
- Pre-review verification on the record state: `run-local-verification.sh` passed 154/154 fixtures and trusted scope; Qt-free selector 16/16 passed; Tools-off Qt-free build 12/12 with no SQLite cache/symbols and no Tools artifacts; Tools-off desktop build produced `chaos` and archives with no SQLite discovery, `DT_NEEDED` or symbols.
- Review patches in `1a3a6c8250817e82a6011490953b909ebd6d8e53`: model imported-target `IMPORTED_LOCATION*` via `set_property`/`set_target_properties` and resolve them in SQLite identity; add imported-location and alias-imported-location negative fixtures plus extended Tools positive coverage; cover every documented SQLite identity form (`-lsqlite3`, `sqlite3_runtime`, platform `.dylib`/`.dll`/`.dll.a`, versioned multi-component `.so`) in negative fixtures; exercise planned-row exclusion with an explicit `planned: true` row carrying an unmatched suite. Inventory wording updated to match.
- Post-patch verification at `1a3a6c8250817e82a6011490953b909ebd6d8e53`: `run-local-verification.sh` passed 164/164 fixtures and trusted scope (`LOCAL VERIFICATION PASSED`); Qt-free selector 16/16 passed; isolation matrix passed all five rows with 7+3+4+1+9 = 24 verified cases. Full desktop suite remains orchestration-owned and was not run by this dev session.
- Follow-up review patches: multi-target `set_property(TARGET a b PROPERTY ...)` now records imported locations and interface links for every target; `IMPORTED_IMPLIB`/`IMPORTED_IMPLIB_*` and Windows `sqlite3.lib`/`libsqlite3.lib` forms are recognized; unresolved imported locations/interface links fail closed for non-Tools modules; imported targets record `INTERFACE_LINK_LIBRARIES` (via `set_target_properties`, `set_property` and `target_link_libraries`) and resolve forwarded SQLite links. Fixtures added for each case (171 total).

## Plan Change Log

## Review Triage Log

### 2027-01-01 — Review pass
- verdicts: 3 findings — high 0, medium 1, low 2, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` REQ-08 bypass through imported targets: `add_library(storage-runtime UNKNOWN IMPORTED)` with `IMPORTED_LOCATION /usr/lib/x86_64-linux-gnu/libsqlite3.so.0` linked by a non-Tools target was accepted because the executor discarded imported locations — patched in `1a3a6c8250817e82a6011490953b909ebd6d8e53` by modeling `IMPORTED_LOCATION*` via `set_property`/`set_target_properties` and resolving imported locations in SQLite identity, with negative imported-location and alias-imported-location fixtures and extended Tools positive coverage.
  - `[low]` `[patch]` REQ-11 planned-row exclusion was not exercised: all live rows are `planned: false` and the ignored-row mutation only hit a `qt: true` row — patched in `1a3a6c8` with an explicit `planned: true` fixture row carrying an unmatched suite that must be ignored.
  - `[low]` `[patch]` documented SQLite link forms lacked negative fixtures (`-lsqlite3` and other implemented variants such as `sqlite3_runtime`, platform `.dylib`/`.dll`/`.dll.a` and multi-component versioned `.so`) — patched in `1a3a6c8` by covering every implemented SQLite identity form in the negative fixture loop and keeping the inventory wording accurate.

### 2027-01-01 — Review pass
- verdicts: 4 findings — high 0, medium 3, low 1, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` multi-target `set_property(TARGET a b PROPERTY IMPORTED_LOCATION ...)` recorded the imported location only under the first target, accepting a non-Tools link to the second — verified in `guard.py` `set_property` branch (`args[1]` only); patched to iterate all target names between `TARGET` and `PROPERTY` and added the `mut_sqlite_multi_target_set_property` fixture.
  - `[low]` `[patch]` Windows/MSVC `sqlite3.lib`/`libsqlite3.lib` forms and `IMPORTED_IMPLIB` were not recognized, accepting a non-Tools direct or imported SQLite dependency — verified regex suffix set and executor property handling lacked them; patched the regex, modeled `IMPORTED_IMPLIB`/`IMPORTED_IMPLIB_*`, extended the negative link-form loop and Tools positive fixture, and added `mut_sqlite_imported_implib`.
  - `[medium]` `[patch]` imported locations were never checked for unresolved CMake variables/generator expressions, so an imported target whose location was `${SQLITE_LIBRARY}` bypassed REQ-08 — verified `lookup` preserves unresolved sources and imported locations were not checked; patched to fail closed on unresolved imported locations/interface links for non-Tools modules and added `mut_sqlite_imported_location_unresolved` (Tools remains exempt for its unmodeled `find_library` runtime location in live `src/tools/CMakeLists.txt`).
  - `[medium]` `[patch]` imported interface wrappers (`INTERFACE IMPORTED` with `INTERFACE_LINK_LIBRARIES sqlite3`) forwarded SQLite without a violation because imported targets returned early and interface links were discarded — verified `add_library`/`target_link_libraries`/property handlers; patched to track imported targets and `INTERFACE_LINK_LIBRARIES` via all three command forms and resolve them in SQLite identity; added `mut_sqlite_imported_interface_property` and `mut_sqlite_imported_interface_target_link`.

## Design Notes

- SQLite identity covers package targets (`SQLite::SQLite3`, `SQLite3::SQLite3`), runtime/imported aliases such as `sqlite3-runtime` and any alias chain resolving to those, direct library names (`sqlite3`, `libsqlite3`, versioned `libsqlite3.so*`/`.a`) and direct absolute library paths. Only `target.links` entries are checked; linked static libraries/usage roots are not walked for this rule, so a non-Tools static target that indirectly closes over SQLite is not rejected.
- Tools owns the only allowed SQLite links. Violations use a distinct structured rule (for example `forbidden-sqlite-link`) carrying target, CMake source line/file and destination so existing exception and formatting machinery applies without adding an exception.
- Inventory consistency compares set equality, not just missing items, and reports both sides' unmatched names. Active Qt-free rows are `planned == false` and `qt == false`; planned rows and GUI/Qt rows are excluded; `chaos-architecture-guards` is excluded from the policy side only.
- Do not add root-document edits; record any proposed central-doc change in the result.

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` -- expected: all existing and new guard fixtures pass, including SQLite positive/negative, missing I/O suite and inventory drift fixtures.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/16-3-guard-sqlite-and-required-suites.json` -- expected: `LOCAL VERIFICATION PASSED`.
- `tests/architecture/run-isolation-matrix.sh` -- expected: `Isolation matrix PASSED` with all five rows and per-case verified counts.
- Fresh Tools-off configure/build (`-DCHAOS_BUILD_TOOLS=OFF`, with GUI/host-appropriate options and Qt-free testing mode as needed), inspect cache and built binaries/libraries -- expected: no SQLite discovery or SQLite link dependency; record commands and outcomes.
- `cmake --build build/space-view --parallel 3` and `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: build succeeds and Qt-free selector passes.
- Full desktop suite (`ctest --test-dir build/space-view --output-on-failure`) -- orchestration-owned single run on the final candidate; result cites orchestrator verify log/journal with separate CTest and QTest skip evidence; dev session must not run it.

## Operator Confirmation

None required. No acceptance criterion requires an external human action outside the repository; the configured orchestrator verify owns the single full desktop run and records separate CTest/QTest skip evidence.

## Auto Run Result

Status: built

- Summary: Follow-up review pass on the built 16.3 candidate. The architecture guard still rejects direct SQLite links outside Tools and keeps the approved Tools dependency and transitive static closure accepted; this pass closed four review findings in the new SQLite detection: multi-target `set_property` imported-location/interface propagation, Windows `sqlite3.lib`/`libsqlite3.lib` and `IMPORTED_IMPLIB` forms, fail-closed unresolved imported locations/interface links for non-Tools modules, and forwarded SQLite links through imported `INTERFACE` targets. The required parameter I/O suite and two-way Qt-free suite inventory fixtures remain in place.
- Files changed:
  - `tests/architecture/guard.py` — multi-target property handling, `IMPORTED_IMPLIB*` and `.lib` recognition, imported interface link modeling and resolution, fail-closed unresolved imported entries for non-Tools.
  - `tests/architecture/test_guards.py` — added seven fixtures (multi-target `set_property`, `IMPORTED_IMPLIB`, unresolved imported location, two imported-interface forms, and two `.lib` link forms) plus Tools positive coverage; 171 fixtures total.
  - `tests/architecture/inventory.md` — updated rule and fixture description and verification receipts.
  - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-architecture-hardening/tickets/story-guard-sqlite-and-required-suites-result.md` — plan, triage log and Auto Run Result.
- Review findings breakdown: 4 findings — 4 patched (3 medium, 1 low), 0 deferred, 0 rejected, 0 false, 0 maybe-false; no high findings. Follow-up review recommendation: false.
- Verification performed:
  - `python3 tests/architecture/test_guards.py --root .`: 171 passed, 0 failed.
  - `tests/architecture/run-local-verification.sh tests/architecture/scopes/16-3-guard-sqlite-and-required-suites.json`: `LOCAL VERIFICATION PASSED` (guards, 171/171 fixtures and trusted 16.3 scope).
  - `tests/architecture/run-isolation-matrix.sh`: `Isolation matrix PASSED` at `21d4ce15453d1667714cf41650dbaf06d6248fdc` with all five rows and 7 + 3 + 4 + 1 + 9 = 24 verified cases (guard-only review patches do not change the staged production state).
  - `cmake --build build/space-view --parallel 3` and `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure`: build succeeded and 16/16 Qt-free suites passed.
  - Tools-off artifacts in `build/chaos-tools-off-16-3` and `build/chaos-gui-tools-off-16-3` inspected: no SQLite cache entries, `DT_NEEDED` entries or symbols (production sources untouched by this review pass).
  - Full desktop suite (`ctest --test-dir build/space-view --output-on-failure`) remains orchestration-owned and was not run by this dev session; the local verify configuration preserves fresh JUnit/LastTest.log detail and fails closed on missing/skipped cases.
- Residual risks: the single orchestration-owned full desktop gate and its separate CTest/QTest skip evidence remain to be captured by the orchestrator verify on the final candidate.

