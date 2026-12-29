---
title: 'Isolate approved simulation values'
type: feature
ticket: '2'
created: '2026-12-29'
status: blocked
baseline_revision: 2273ab7bc69d69ea6bca015dd8fa3c8d76e66f51
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: true
context:
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md
warnings: []
deferred:
  - summary: >-
      The P2 scope record's allowed_paths are broader than the files changed
      (src/interaction/** and tests/architecture/**).
    evidence: |-
      The trusted first commit a7886be fixed those patterns; narrowing them in a
      follow-up commit is rejected by the exact-pattern trusted-scope check as
      untrusted-scope-rewrite. The integration owner can tighten the scope policy
      or supersede the scope record in P4 without changing P2.
    location: >-
      tests/architecture/scopes/13-2-isolate-approved-simulation-values.json
    severity: medium
operator_actions:
  - "Review the dated P2 shared-contract proposal in Implementation Notes and record the Simulation provider owner's approval of the value/operation/private split, the 13-type value set and removal of the completed simulation-broad-src-export exception."
  - "Record the Interaction module owner's approval of values-only session.h, operations confined to session.cpp, and retaining the approved Simulation values root through P3."
  - "Record the GUI module owner's approval of mechanical include-path relocation of the temporary desktop bridge and test access only."
  - "Record the Simulation and Interaction test owners' approval of the include-only test source updates."
  - "If any approval is declined, reject this candidate and perform the recorded rollback, keeping T1 and G1 blocked until an approved candidate passes."
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
blocked_at: "2026-12-29"
blocked_reason: "awaiting operator: Review the dated P2 shared-contract proposal in Implementation Notes and record the Simulation provider owner's approval of the value/operation/private split, the 13-type value set and removal of the completed simulation-broad-src-export exception.; Record the Interaction module owner's approval of values-only session.h, operations confined to session.cpp, and retaining the approved Simulation values root through P3.; Record the GUI module owner's approval of mechanical include-path relocation of the temporary desktop bridge and test access only.; Record the Simulation and Interaction test owners' approval of the include-only test source updates.; If any approval is declined, reject this candidate and perform the recorded rollback, keeping T1 and G1 blocked until an approved candidate passes."
---

<intent-contract>

## Intent

**Traces:** REQ-03, REQ-04, REQ-06, INV-2, INV-3, INV-4

**Problem:** P1's inventory records `chaos-simulation` exporting all of `src/` and mixing observation values with operations, so consumers cannot receive approved values without seeing commands, validation, classification, startup parsing, schedules or private implementation.

**Approach:** Split approved Simulation values into a data-only include root, keep operations in the public include root and implementation private under `internal/`, switch existing consumers and guard exceptions to the new paths, and record the proposal, approvals, P2 receipt and rollback rehearsal.

## Boundaries & Constraints

**Always:** Preserve `sourceX = AV·t` (INV-2), distance-as-delay shell radii (INV-3) and held endpoint at frame 600 (INV-4). Keep value definitions and consumer behavior unchanged; keep `EmissionClock` as the live desktop owner. Remove `simulation-broad-src-export` only with the replacement exports.

**Never:** Do not publish the P3 Interaction façade or remove `interaction-broad-src-export`; do not switch GUI to `Session`; do not change `src/config.toml`, T1/G1 gate entries or ticket files; do not change architecture or add permissions beyond the P2 value-root export.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-03 | DATA_ONLY_COMPILE | Compile using only `src/simulation/values/include` | All 13 approved value types compile with unchanged definitions; no operation or private header needed | Compilation fails on missing values |
| REQ-03 | OPERATION_LEAK | Value header exposes `classify`, `parseStartup`, a command or `FrameSchedule` | Guard rejects the closure | Non-zero exit; starts stay closed |
| REQ-03 | PRIVATE_LEAK | Public/value header includes an `internal/` header | Guard rejects the closure | Non-zero exit |
| REQ-04 | RELOCATED_CONSUMERS | Run S4 fixtures and affected consumer suites | Geometry, roles, snapshots, startup, schedule and desktop behavior match independent expectations | Any mismatch fails the gate |
| REQ-04 | CONTRACT_APPROVAL | Inspect dated P2 proposal | Consumers, semantics, compatibility, tests and rollback listed; provider and consumer approvals recorded before implementation (architecture unchanged) | Missing approval is an operator action, never fabricated |
| REQ-06 | CHECK_FAILURE | Negative fixture or live check fails | Check exits non-zero; T1/G1 retain P4 gate | Keep starts closed |
| REQ-06 | ROLLBACK | Rehearse failed relocation on isolated candidate | Prior definitions and includes restored together; consumers build again | Revert together |

</intent-contract>

## Code Map

- `src/simulation/{geometry,roles,snapshot,schedule,startup,simulation}.{h,cpp}` -- mixed headers/implementation to split and relocate.
- `src/simulation/CMakeLists.txt` -- replace `src/` export with `src/simulation/include` and `src/simulation/values/include`; compile internal sources.
- `src/interaction/{session.h,session.cpp,CMakeLists.txt}` -- `session.h` needs values only; `session.cpp` keeps operations; export values root until P3.
- `src/emission.{h,cpp}`, `src/main.cpp`, `src/space-view.cpp`, `src/space-view-test.cpp`, `tests/simulation/*.cpp`, `tests/interaction/input-test.cpp` -- consumers updating includes only; `src/run-controls.h` stays.
- `tests/architecture/allowlist.json`, `inventory.md`, `test_guards.py`, `fixtures/current/` -- remove completed exception, update relocated destinations, add live value-only fixture and P2 receipt.
- `tests/architecture/scopes/`, `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` -- trusted P2 scope and boundary documentation.

## Tasks & Acceptance

**Execution:**
- [x] `src/simulation/values/include/chaos/simulation/values/{geometry,roles,snapshot,startup}.h` -- move all 13 approved values intact to data-only headers; keep `Frame` constants with `Frame`/`WaveGeometry`; remove `classify` from values -- REQ-03.
- [x] `src/simulation/include/chaos/simulation/{geometry,roles,snapshot,schedule,startup,simulation}.h` + `src/simulation/internal/*.cpp` -- keep operations public and implementation private -- REQ-03.
- [x] `src/simulation/CMakeLists.txt` -- compile internal sources; export only operational and value roots -- REQ-03.
- [x] `src/interaction/{session.h,session.cpp,CMakeLists.txt}` -- values in header, operations in implementation, values root exported temporarily alongside `src` -- REQ-04.
- [x] `src/emission.h`, `src/emission.cpp`, `src/main.cpp`, `src/space-view.cpp`, `src/space-view-test.cpp`, `tests/simulation/*.cpp`, `tests/interaction/input-test.cpp` -- update includes only; preserve behavior and desktop writer -- REQ-04.
- [x] `tests/architecture/allowlist.json`, `inventory.md`, `test_guards.py`, `fixtures/current/data_only_value_reader.cpp` -- remove completed exception, update relocated exceptions, add live value-only compile check and P2 receipt -- REQ-03, REQ-06.
- [x] `tests/architecture/scopes/13-2-isolate-approved-simulation-values.json`, `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` -- record trusted P2 scope and boundary documentation -- REQ-06.
- [x] `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-isolate-approved-simulation-values-result.md` -- record dated proposal (consumers, semantics, compatibility, tests, rollback, architecture unchanged), approval status/operator actions, rollback rehearsal, P2 receipt and affected consumers -- REQ-04, REQ-06.

**Acceptance Criteria:**
- REQ-03: WHEN compiling with only `src/simulation/values/include`, the system shall expose all approved value types with unchanged definitions and no operational or private declarations in closure.
- REQ-03: WHEN each public or value header compiles alone, it shall compile with only declared `chaos-simulation` usage requirements.
- REQ-03: WHEN a value header is used, closure shall expose no path back to live mutable simulation state.
- REQ-04: WHEN S4 snapshot/state/roles/startup/schedule suites and affected consumers run, observable behavior shall remain unchanged.
- REQ-04: WHEN the implementation record is inspected, it shall contain the dated proposal, recorded provider/consumer approvals before implementation, and a P2 receipt naming affected consumers for P3.
- REQ-06: WHEN a forbidden operation or private header leaks into values, the guard shall fail non-zero and keep T1/G1 blocked.
- REQ-06: WHEN failed relocation is rehearsed, previous definitions and matching includes shall be restored together and consumers shall build again.

## Implementation Notes

### P2 proposal (dated 2026-12-29)

**Consumers and affected paths:**

- **Simulation provider:** `src/simulation/values/include/chaos/simulation/values/` (new data-only root), `src/simulation/include/chaos/simulation/` (operational headers, including `classify` in operation `snapshot.h`), `src/simulation/internal/` (private implementations), and `src/simulation/CMakeLists.txt`.
- **Interaction consumer:** `src/interaction/session.h` includes only the value headers (`chaos/simulation/values/snapshot.h`, `chaos/simulation/values/startup.h`); `src/interaction/session.cpp` includes operational `chaos/simulation/schedule.h` and `chaos/simulation/simulation.h`; `src/interaction/CMakeLists.txt` adds the approved `src/simulation/values/include` value root now and retains it through P3 alongside the legacy broad `src` root, which P3 removes.
- **GUI desktop bridge consumer:** include-only path updates in `src/emission.h`, `src/emission.cpp`, `src/main.cpp`, `src/space-view.cpp` and `src/space-view-test.cpp`; `src/run-controls.h` stays unchanged.
- **Test consumers:** include-only updates in `tests/simulation/{geometry,roles,startup,schedule,state,snapshot}-test.cpp` and `tests/interaction/input-test.cpp`; shared `tests/simulation/fixtures.h` is unchanged.
- **Integration policy/documentation:** `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, `tests/architecture/test_guards.py`, `tests/architecture/fixtures/current/data_only_value_reader.cpp`, `tests/architecture/scopes/13-2-isolate-approved-simulation-values.json`, `TESTING.md`, `AGENTS.md` and `bmad-maintenance.md`.

**Semantics:** The 13 approved observation value types (`Frame`, `WaveGeometry`, `SourceRole`, `ShellRole`, `RunPhase`, `SourcePhase`, `Snapshot`, `Classification`, `FrameHandling`, `SimulationConfig`, `DisplaySettings`, `StartupSettings`, `StartupDiagnostic`) keep their definitions unchanged and move intact into data-only headers; `framesPerSecond` and `finalFrame` stay with `Frame`/`WaveGeometry`. Operational declarations (`simulationGeometry`, `sourceRole`, `shellRole`, `shellRoles`, `classify`, `FrameSchedule`, `StartupParseResult`/`parseStartup`, commands, `validate`, `Simulation`) stay in the public operation root; `classify` is removed from the value closure. Implementations live privately under `src/simulation/internal/`.

**Compatibility:** The change is an include relocation only: `sourceX = AV·t` (INV-2), distance-as-delay shell radii (INV-3), the held endpoint at frame 600 (INV-4) and all consumer behavior stay unchanged. `chaos-simulation` exports only `src/simulation/include` and `src/simulation/values/include`; the completed `simulation-broad-src-export` exception is removed only together with those replacement exports. `chaos-interaction` keeps its legacy `src` export and adds the approved value root, which it retains through P3; `interaction-broad-src-export` stays until P3 removes the broad `src` root. `EmissionClock` remains the sole live desktop run owner; no GUI-to-`Session` switch, no new dependency edge and no `src/config.toml`, T1/G1 gate or ticket change is made.

**Tests:** Guard positive/negative fixtures (including the live value-only compile-and-run of `data_only_value_reader.cpp` with only `src/simulation/values/include`, split-root operation/private negative fixtures, standalone public/value header compile, value closure operation/private rejection and relocated exceptions), S4 simulation suites, interaction suites, Qt-free core gate, desktop build/CTest including both DPRs, architecture isolation matrix, and an isolated rollback rehearsal.

**Rollback:** Revert the relocation as one unit: restore the prior flat `src/simulation/*.{h,cpp}` definitions, the previous `chaos-simulation`/`chaos-interaction` CMake exports, every affected consumer/test include and the matching allowlist exceptions (`simulation-broad-src-export` and relocated bridge/test paths). No runtime state or durable data exists to migrate; the rehearsal below restores definitions and includes together and rebuilds affected consumers.

**Architecture:** Unchanged. AD-19 option B and the public/internal header contract (adopted 2026-12-28) already require data-only Simulation values, a separate value include root and private internal implementation. P2 implements that contract and adds only the approved P2 value-root export to Interaction, retained through P3; no architecture-owner approval is required.

### Shared-contract approval status (pending operator action, 2026-12-29)

The dated proposal above was prepared before the implementation change, but the required human provider and consumer approvals are not yet recorded. No approval identity has been fabricated; this implementation is staged for operator approval and the following approvals remain owed:

- **Provider — Simulation module owner:** approval owed for the P2 value/operation/private split, the 13-type value set, the operation-root relocation and removal of the completed `simulation-broad-src-export` exception.
- **Consumer — Interaction module owner:** approval owed for values-only `session.h`, operations confined to `session.cpp`, and retaining the approved `src/simulation/values/include` export through P3 while P3 removes the broad `src` export and publishes the façade re-exports.
- **Consumer — GUI module owner:** approval owed for mechanical include-path relocation of the temporary desktop bridge and test access only; behavior, desktop writer and bridge exceptions otherwise stay unchanged.
- **Consumer — Simulation and Interaction test owners:** approval owed for include-only updates to the named simulation and interaction test sources; shared test fixtures stay test-only and unchanged.
- **Architecture owner:** not required; architecture is unchanged (see above).

Until the operator records these approvals (or rejects this candidate and performs the documented rollback), the shared-contract approval acceptance criterion remains open.

### Rollback rehearsal (2026-12-29)

- Created an isolated worktree at candidate `c871582d8b825ec383caff80c427fdf74eea8c0a` in `/tmp/opencode/chaos-rollback-rehearsal-review` without touching the main working tree.
- Ran `git revert --no-commit c871582d8b825ec383caff80c427fdf74eea8c0a b0b8b23bae083d1873025b9afca6f626342d8056 a7886bebb108e139b41f7cccc111eab0f08962c7` so prior flat definitions, CMake exports, matching includes, allowlist and guards were restored together.
- Fresh Qt-free `cmake -S . -B build-rollback -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`, build and `ctest --test-dir build-rollback --output-on-failure --no-tests=error` passed 10/10 suites in 35.40 s.
- Fresh desktop configure/build (`build-gui`, `CMAKE_PREFIX_PATH=/home/kriszo/workspaces/chaos-simulation/build/toolchain/Qt/6.12.1/gcc_64`) built `chaos`, `space-view`, `space-view-test` and `chaos-session-probe`; `LD_LIBRARY_PATH=/home/kriszo/workspaces/chaos-simulation/build/toolchain/runtime/usr/lib/x86_64-linux-gnu ./build-gui/space-view-test geometryDerivation -platform offscreen` passed (3 passed, 0 failed).
- Removed the isolated worktree with `git worktree remove --force /tmp/opencode/chaos-rollback-rehearsal-review`.

### P2 receipt (2026-12-29)

- Baseline: `2273ab7bc69d69ea6bca015dd8fa3c8d76e66f51`.
- Implementation candidate revision: `c871582d8b825ec383caff80c427fdf74eea8c0a` (initial P2 implementation `a7886bebb108e139b41f7cccc111eab0f08962c7` plus thorough-review fixes; later commits only update records). Verification passed at the candidate revision; provider and consumer approval remain pending operator action.
- Value root for P3: `src/simulation/values/include/chaos/simulation/values/` with data-only `geometry.h`, `roles.h`, `snapshot.h` and `startup.h`; operation root `src/simulation/include/chaos/simulation/`; private implementation `src/simulation/internal/`; `chaos-simulation` exports exactly the two public roots.
- **Affected consumers for P3:** `src/interaction/session.h` and `session.cpp`, `src/interaction/CMakeLists.txt`, `tests/interaction/session-test.cpp`, `src/space-view-test.cpp` and the desktop bridge consumers listed in the proposal when P3/G1/G2 update them, plus `tests/architecture/allowlist.json` (remove `interaction-broad-src-export`, update Interaction exception paths/destinations), `tests/architecture/fixtures/current/legal_frame_view_reader.cpp`, and the P3 isolated-façade reader fixture. P3 must publish the façade under `src/interaction/include/chaos/interaction/`, re-export only approved values (using Interaction names where GUI needs them), propagate only the approved values root, and remove the broad `src` export.

### Verification performed (pre-commit working tree, 2026-12-29)

- `python3 tests/architecture/guard.py check --root . --allowlist tests/architecture/allowlist.json --today 2026-12-29` — `OK: architecture guards passed`; live public/value header compile and value-closure checks included.
- `python3 tests/architecture/test_guards.py --root .` — `105 passed, 0 failed` at initial implementation (`109 passed, 0 failed` after thorough-review fixes), including the live data-only value-root compile-and-run check and split-root negative fixtures.
- Qt-free core gate (`cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error`) — built cleanly; 10/10 suites passed in 38.52 s.
- Desktop gate (`./src/compile.sh && cmake --build build/space-view --parallel 3 && ctest --test-dir build/space-view --output-on-failure`) — built all targets; 12/12 suites passed in 500.54 s (including both `space-view` and `space-view-dpr2` and `chaos-architecture-guards`).
- `git diff --exit-code 2273ab7bc69d69ea6bca015dd8fa3c8d76e66f51 -- src/config.toml` — clean (no output).

### Post-commit verification (2026-12-29, revision `a7886bebb108e139b41f7cccc111eab0f08962c7`)

- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-2-isolate-approved-simulation-values.json` — `LOCAL VERIFICATION PASSED` (live guards, 105/105 fixtures, trusted P2 scope).
- `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-2-isolate-approved-simulation-values.json` — `INTEGRATION CHECK PASSED` at clean candidate `a7886be`: local verification; isolation matrix `simulation-qt-free` (product-only build clean, 6 suites), `interaction-qt-free` (product-only build clean, 3 suites), `gui-without-tools` (product-only build clean, 2 suites); planned `tools-qt-free` and `source-interaction-qt-free` rows skipped as expected.

### Thorough-review fixes (2026-12-29, revision `c871582d8b825ec383caff80c427fdf74eea8c0a`)

- Removed the unused `<vector>` include from the data-only value geometry header.
- Compiled and ran `tests/architecture/fixtures/current/data_only_value_reader.cpp` with only `-I src/simulation/values/include`; added static assertions for all 13 types' member types, default member initializers and enumerator values plus runtime default-state checks.
- Added split-root positive and negative guard fixtures for `src/simulation/include` plus `src/simulation/values/include`: operation header leak, value-header operation declaration, and private `internal/` include are each rejected.
- Corrected wording in `AGENTS.md`, `TESTING.md`, `bmad-maintenance.md`, `tests/architecture/inventory.md` and this result so the approved value root is retained through P3; only the broad `src` root is replaced by the P3 façade.
- Re-ran `python3 tests/architecture/test_guards.py --root .` (109 passed, 0 failed), local verification with the trusted P2 scope (`LOCAL VERIFICATION PASSED`), the Qt-free core gate (10/10 suites in 42.04 s), and the full desktop gate (`./src/compile.sh && cmake --build build/space-view --parallel 3 && ctest --test-dir build/space-view --output-on-failure`: 12/12 suites passed in 501.65 s).

## Plan Change Log

## Review Triage Log

### 2026-12-29 — Review pass
- verdicts: 24 findings — high 3, medium 8, low 3, false 10, maybe-false 0
- findings:
  - `[high]` `[patch]` (blind-hunter) approval condition unmet while tasks are ticked and receipt recorded — recorded honest pending approval state, operator actions and `awaiting-operator` status; no approval fabricated.
  - `[false]` `[reject]` (blind-hunter) scope `approved_by` pending text accepted by guard — scope guard checks only a non-empty structural provenance field, not a verified human identity (P1 precedent); the text explicitly says pending and does not claim approval.
  - `[medium]` `[defer]` (blind-hunter) scope `allowed_paths` broader than changed files — trusted first commit `a7886be` fixed the patterns and the exact-pattern trusted-scope check rejects narrowing as `untrusted-scope-rewrite`; recorded in `deferred` for integration-owner/P4 tightening.
  - `[false]` `[reject]` (blind-hunter) interaction value root in `approved_exports` lacks expiry — the approved Simulation values root is the durable AD-19 re-export path retained through P3 (shown in the P1 legal fixture); only the broad `src` root is a temporary exception.
  - `[medium]` `[patch]` (blind-hunter) value reader compiled only with `-fsyntax-only` — now compiled and executed as an executable with only the values include root; command outcome checked.
  - `[medium]` `[patch]` (blind-hunter) reader does not check all defaults/types/enums — added static assertions for member types, default initializers and enumerators plus runtime default `Snapshot`/`Classification`/`StartupDiagnostic` checks.
  - `[medium]` `[patch]` (blind-hunter) no negative fixture for real split roots — added split-root baseline plus three negative fixtures for operation header, operation declaration and private internal include.
  - `[false]` `[reject]` (blind-hunter) `interaction/session.h` values-only closure is not checked — `test_current_legal_reader` compiles a consumer including `interaction/session.h` with only `-I src` and `-I src/simulation/values/include` (no operation root), while live guard checks direct internal includes and the session suite runs.
  - `[false]` `[reject]` (blind-hunter) duplicated values include root vs INTERFACE target — the architecture permits propagation via a header-only target, and the P1 legal FrameView fixture uses the same direct approved Interaction export root; no defect.
  - `[low]` `[patch]` (blind-hunter) unused `<vector>` in value geometry header — removed.
  - `[medium]` `[patch]` (blind-hunter) docs say P3 removes the value root — corrected docs and result wording: the approved value root is retained; P3 removes the broad `src` root and publishes façade re-exports.
  - `[false]` `[reject]` (blind-hunter) "Never ticket files" conflicts with result file — no existing ticket or plan file changed; the new result record is the required implementation artifact and is explicitly scoped.
  - `[low]` `[patch]` (blind-hunter) rollback rehearsal evidence ephemeral — re-ran an isolated worktree revert/build/CTest and desktop rehearsal and recorded exact commands, outputs and cleanup.
  - `[high]` `[patch]` (verification-gap) implementation committed before approvals while guard accepts pending `approved_by` — approval gap is now explicit under `awaiting-operator` and `operator_actions`; scope guard is structural, not an approval oracle (refuted part noted).
  - `[high]` `[patch]` (intent-alignment) governance approval surface remains open for candidate revision — staged-candidate record, `awaiting-operator` status and operator approval actions added without fabricating approval.
  - `[false]` `[reject]` (intent-alignment) scope `approved_by` pending text accepted by guard — same structural-provenance refutation as the blind-hunter row; no false approval is claimed.
  - `[false]` `[reject]` (intent-alignment) architecture approval handled only by assertion — AD-19 and the public/internal header contract were adopted 2026-12-28; the P1 legal fixture already approved the Interaction values root, so no architecture change occurs.
  - `[false]` `[reject]` (intent-alignment) consumer header closure not inspected until P3 — current narrow-root reader compile, guard direct-include checks and session tests cover the P2 boundary; P3 owns the public façade closure.
  - `[medium]` `[patch]` (intent-alignment) negative fixtures were pre-existing only — split-root negative fixtures now exercise the real separate value root layout.
  - `[medium]` `[patch]` (intent-alignment) definitions checked only by representative sample — added compile-time checks for all member types, defaults and enumerators.
  - `[false]` `[reject]` (intent-alignment) behavior preservation evidence is inherited — the change is include relocation only and does not alter behavior code; rerunning the independent S4 fixture matrices and affected consumer suites is the specified check.
  - `[false]` `[reject]` (intent-alignment) T1/G1 gate entries are prose only — inspected both ticket entries: both still carry the P4 shared-prerequisite `unknown` gate, and the story boundary forbids editing them.
  - `[low]` `[patch]` (intent-alignment) rollback narrative lacks exact commands — exact isolated worktree revert, build, CTest and focused desktop test commands/results recorded.
  - `[medium]` `[patch]` (intent-alignment) P2 receipt conditional on approval — receipt now labels the implementation as a candidate with acceptance pending operator action, and operator actions require approval or rejection/rollback.

## Design Notes

- Value headers: `chaos/simulation/values/geometry.h` (`Frame`, `framesPerSecond`, `finalFrame`, `WaveGeometry`), `roles.h` (`SourceRole`, `ShellRole`), `snapshot.h` (`RunPhase`, `SourcePhase`, `Snapshot`, `Classification`), `startup.h` (`FrameHandling`, `SimulationConfig`, `DisplaySettings`, `StartupSettings`, `StartupDiagnostic`).
- Operation headers mirror `geometry.h`, `roles.h`, `snapshot.h` (`classify` inline, includes operation `roles.h`), `schedule.h`, `startup.h`, `simulation.h`; implementations move to `src/simulation/internal/`.
- Add approved values root to `chaos-interaction` so session consumers resolve values without operation roots; the value root is retained through P3 while P3 replaces the broad `src` root with the façade re-exports.
- Guard live fixture compiles and runs with only the values root; negative fixtures (including split-root operation/private cases) prove leakage rejection. Rollback reverts the relocation together; no runtime switch exists.

## Auto Run Result

Status: awaiting-operator
Summary: P2 isolates the 13 approved Simulation observation values in data-only headers under `src/simulation/values/include/chaos/simulation/values/`; operations remain under `src/simulation/include/chaos/simulation/`, implementation moves private under `src/simulation/internal/`, consumers move to the new roots, and guard policy, fixtures, docs, rollback rehearsal and P2 receipt are updated. Provider and consumer approvals remain owed by the operator (see `operator_actions` frontmatter); no approval was fabricated.
Files changed:
- `src/simulation/` — value, operation and internal source/header split and CMake roots.
- `src/interaction/`, `src/emission.{h,cpp}`, `src/main.cpp`, `src/space-view.cpp`, `src/space-view-test.cpp`, `tests/simulation/`, `tests/interaction/input-test.cpp` — include-only consumer updates; Interaction exports approved values root.
- `tests/architecture/{allowlist.json,inventory.md,test_guards.py,fixtures/current/data_only_value_reader.cpp,scopes/13-2-isolate-approved-simulation-values.json}` — policy, live compile-and-run fixture, split-root negatives, scope and receipt.
- `AGENTS.md`, `TESTING.md`, `bmad-maintenance.md`, this result plan — boundary documentation and review/verification records.
Review findings breakdown: 24 findings — 3 high, 8 medium, 3 low, 10 false; 13 patched entries (including high findings corrected through honest awaiting-operator/operator_actions records and medium/low fixture, docs and evidence patches), 1 medium deferred (broad P2 scope patterns), 10 rejected false findings documented in the triage log. Follow-up review recommendation: true (patched high findings require operator approval confirmation; remaining unverified risk is the owed provider/consumer approval plus the deferred broad P2 scope patterns).
Verification performed: `test_guards.py` 109/109 passed (including live data-only compile-and-run and split-root negatives); `run-local-verification.sh` passed (`LOCAL VERIFICATION PASSED`); Qt-free core gate 10/10 suites passed (42.04 s); desktop gate built all targets and 12/12 suites passed (501.65 s, both DPRs); isolated rollback rehearsal reverted all P2 commits together, passed 10/10 Qt-free suites and focused desktop `geometryDerivation` (3 passed); `git diff --exit-code 2273ab7bc69d69ea6bca015dd8fa3c8d76e66f51 -- src/config.toml` clean; T1/G1 gates inspected and still blocked by their P4 `unknown` entries. The integration check is run on the clean finalized candidate before HALT.
Residual risks: provider and consumer contract approvals are not yet recorded; P2 scope allowed_paths remain broader than the changed files (deferred to integration owner/P4); P3 must publish the Interaction façade under `src/interaction/include/chaos/interaction/`, retain approved value re-exports, and remove only the broad `src` root.

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` -- expected: all fixtures pass including live value-only compile and live guards.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-2-isolate-approved-simulation-values.json` -- expected: `LOCAL VERIFICATION PASSED` after commit.
- `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-2-isolate-approved-simulation-values.json` -- expected: `INTEGRATION CHECK PASSED` on clean candidate.
- `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` -- expected: 10 suites pass.
- `./src/compile.sh && cmake --build build/space-view --parallel 3 && ctest --test-dir build/space-view --output-on-failure` -- expected: desktop and Qt-free suites pass.
- Isolated rollback rehearsal restoring prior headers/includes together -- expected: affected consumers build and suites pass.
- `git diff --exit-code 2273ab7bc69d69ea6bca015dd8fa3c8d76e66f51 -- src/config.toml` -- expected: no output.
