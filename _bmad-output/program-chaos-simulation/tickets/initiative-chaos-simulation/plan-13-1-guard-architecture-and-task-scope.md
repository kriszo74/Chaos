---
title: 'Guard architecture and task scope'
type: feature
ticket: '13.1'
created: '2026-12-28'
status: built
baseline_revision: '69d0ffcef355d585fede8fb15e40b37c601aed2c'
route: oneshot
route_source: pinned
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
deferred: []
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-06, INV-1, INV-2, INV-3, INV-4, INV-5

**Problem:** The repository has no version-controlled guard for the five-module dependency boundary, public header closure or write scope, and no recorded inventory assigning the existing broad exports and desktop/test bridges to P2–P3.

**Approach:** Add one integration-owned allowlist, deterministic Python graph/header/scope checks with positive and negative fixtures under `tests/architecture/`, and tracked local/integration/isolation-matrix commands. Record current violations as approved temporary exceptions owned by their modules with removal triggers and expiry; fail every unapproved, expired or unused exception.

</intent-contract>

## Code Map

- `CMakeLists.txt`, `src/*/CMakeLists.txt`, `tests/*/CMakeLists.txt` — existing targets, exports, links and CTest registrations the guard must inspect without changing production ownership.
- `src/simulation/*`, `src/interaction/*`, `src/gui/CMakeLists.txt`, legacy `src/*.h/*.cpp` — current include graph, bridge files and broad `src/` exports to inventory.
- `tests/simulation/`, `tests/interaction/` — named test consumers and shared fixture access to inventory as test-only exceptions.

## Tasks & Acceptance

**Execution:**
- [x] `tests/architecture/allowlist.json` — version allowlist of modules, targets, paths, edges, exports, required suites and exceptions (owner, approver, expiry, removal trigger).
- [x] `tests/architecture/guard.py` — implement graph/configure, header/resolved-include/closure/declaration and git scope checks with report fields `target`, `source`, `resolved destination`, `rule`.
- [x] `tests/architecture/test_guards.py` + `tests/architecture/fixtures/` — prove positive legal `FrameView` reader (compiles without P3 facade) and negative link, cycle, unknown target, foreign source, include root/usage, Qt-in-pure, missing suite, direct/resolved/relative/symlink include, value operation leak, internal public closure, qualified ref, forward declaration, scope edit/delete/rename/untracked and exception cases.
- [x] `tests/architecture/CMakeLists.txt` + root registration — register architecture guard suite in CTest without Qt.
- [x] `tests/architecture/scopes/` + `run-local-verification.sh` + `run-integration-check.sh` + `run-isolation-matrix.sh` — tracked local, integration and matrix invocations; record both runs.
- [x] `tests/architecture/inventory.md`, `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` — inventory existing bridges/test exceptions with owners/corrections/triggers and document commands.

**Acceptance Criteria:**
- REQ-01: All module paths, targets, direct edges, exports and exceptions are defined only by the tracked allowlist, and local/integration/matrix commands plus the violation inventory are tracked.
- REQ-02: Each specified positive fixture passes and each negative fixture is rejected with target, source, resolved destination and rule; scope rejects unauthorized committed/local edits, deletions and both rename sides while allowing assigned paths.
- REQ-06: Any failing required guard/fixture or unapproved, expired or unused exception exits non-zero and keeps T1/G1 blocked.

## Implementation Notes

- Oneshot route: the story is one cohesive, testable guard subsystem with clear acceptance and no cross-layer UI decision.
- Implemented `tests/architecture/allowlist.json` as the single policy for module paths, targets, direct edges, approved exports, required suites and owner-approved temporary exceptions (owner, approved_by, expiry, removal trigger).
- Implemented `tests/architecture/guard.py` with CMake model graph checks (links, cycles, unknown targets, foreign sources, include-root/usage checks, Qt in pure targets, required suites), header checks (direct/resolved includes with relative paths and symlinks, public/value closure, qualified references, forward declarations, standalone public-header compile) and git scope checks (base-to-HEAD, staged, unstaged, untracked, deletions and both rename sides). Violations report rule, target, source and resolved destination; exceptions reject unapproved, expired and unused entries.
- Added 49 positive/negative fixtures in `tests/architecture/test_guards.py` and static legal FrameView reader fixtures under `tests/architecture/fixtures/`; registered `chaos-architecture-guards` through `tests/architecture/CMakeLists.txt` and root `CMakeLists.txt`.
- Recorded the baseline production bridge, Interaction facade operation leak and named test-only exceptions in `tests/architecture/inventory.md`; added tracked scope `tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json`, `run-local-verification.sh`, `run-integration-check.sh`, `run-isolation-matrix.sh`, `isolation-matrix.json` and `isolation_matrix.py`; documented commands in `TESTING.md`, `AGENTS.md` and `bmad-maintenance.md`.
- Surprise: the local Qt toolchain is under `build/toolchain/Qt/6.12.1/gcc_64` (as `src/compile.sh` sets), not ambient; the isolation matrix now adds that `CMAKE_PREFIX_PATH` for the GUI row. Planned tools/source-interaction matrix rows remain explicit `SKIP` entries until T1/L1 land.
- Verification (2026-12-28, candidate `69d0ffc` + P1 working tree):
  - `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` passed (guards, 49/49 fixtures, scope check).
  - `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` passed (local verification; isolation matrix product-only builds clean and simulation 6/6, interaction 3/3, GUI 2/2 suites; planned rows skipped).
  - Qt-free `build/chaos-core` configure/build/CTest passed 10/10 suites including `chaos-architecture-guards`.
  - Desktop `./src/compile.sh`, full build, `ctest -N` registration (12 suites) and focused `chaos-architecture-guards` passed; full desktop Qt suites passed in the isolated GUI matrix row.
  - T1 and G1 ticket entries retain their P4 shared-prerequisite proof gates in `unknown`; failed guards/fixtures or invalid exceptions exit non-zero.
  - Review-patch verification (2026-12-28): reran `python3 tests/architecture/test_guards.py --root .`, `run-local-verification.sh` (49/49 fixtures), `ctest --test-dir build/chaos-core -R '^chaos-architecture-guards$' --output-on-failure` (1/1 passed, 17.01 s) and `run-integration-check.sh` (local verification, all active isolation rows and planned-row skip; `INTEGRATION CHECK PASSED`).

## Plan Change Log

## Review Triage Log

### 2026-12-28 — Review pass
- verdicts: 38 findings — high 3, medium 29, low 5, false 1, maybe-false 0
- findings:
  - `[high]` `[patch]` (blind-hunter) scope allows the mutable scope/policy paths and trusts a worktree scope record — scope now loads a committed HEAD record when tracked and a committed trusted-scope self-expansion fixture proves rewritten scopes cannot widen access; P1 bootstrap integration scope remains an approved trusted record.
  - `[medium]` `[patch]` (blind-hunter) tools isolation row lists `chaos-headless` without the `cli` module — matrix row now stages `simulation`, `tools` and `cli`.
  - `[medium]` `[patch]` (blind-hunter) live test pinned TODAY — live repository check now uses the real current date; fixed fixture cases keep `TODAY`.
  - `[low]` `[patch]` (blind-hunter) documented 35 fixtures versus 37 cases — docs and plan now record the final 49-case fixture count.
  - `[false]` `[reject]` (blind-hunter) current public roots are future paths and legacy leak is not machine-detected — P1 acceptance explicitly requires inventorying the existing façade leak and recording violations for P2–P3; the guard proves the closure rules on independent public/value fixtures and P3/P4 prove the real facade.
  - `[medium]` `[patch]` (blind-hunter) type ownership `setdefault` depends on traversal order — type owners are now sets collected in sorted file order and forward declarations consider every foreign owner deterministically.
  - `[medium]` `[patch]` (blind-hunter) cycle dedup is not rotation-canonical — cycles are rotated to their minimum node before deduplication.
  - `[medium]` `[patch]` (blind-hunter) fixtures lack used-exception and unauthorized test-target branches — added approved-used-exception, mismatched-exception and test-target link fixtures.
  - `[medium]` `[patch]` (blind-hunter) production code can include test fixtures without violation — added `forbidden-test-include` check and fixture.
  - `[medium]` `[patch]` (blind-hunter) allowlist schema is silently defaulted — added explicit schema validation, duplicate-edge/visibility checks and invalid-schema fixture.
  - `[medium]` `[patch]` (blind-hunter) CMake parser ignores control flow/generator expressions — generator expressions are unwrapped/failed closed for sources, links, includes and usage requirements; conservative static analysis across conditional branches stays intentional and is noted as a residual risk.
  - `[medium]` `[patch]` (blind-hunter) public-header compile has ambient compiler, no timeout and ignores usage requirements — compiler honors `CXX`, compile has 30 s timeout, passes approved exported definitions/options and uses consumer-only include roots.
  - `[high]` `[patch]` (edge-case-hunter) exception fields accept empty lists/whitespace — required exception strings/match entries are validated as non-empty and whitespace is rejected with a fixture.
  - `[medium]` `[patch]` (edge-case-hunter) git ls-files failure silently skips untracked detection — non-zero `ls-files` now emits `scope-check-failure`.
  - `[low]` `[reject]` (edge-case-hunter) static CMake parser treats all conditional branches active — current repository CMake uses only unconditional/option branches, conservative treatment catches potential forbidden edges in any configuration, and isolation matrix runs real configurations; a CMake evaluator is disproportionate here.
  - `[medium]` `[patch]` (edge-case-hunter) include roots using generator expressions bypass checks — `$<BUILD_INTERFACE:...>`/`$<LINK_ONLY:...>` are unwrapped and unresolved generators remain visible to the unapproved-root check.
  - `[medium]` `[patch]` (edge-case-hunter) generator-expression sources are skipped — sources are normalized/unwrapped and unresolved forms fail ownership instead of disappearing.
  - `[medium]` `[patch]` (edge-case-hunter) include parser sees includes inside block comments — added comment-preserving C scanner and commented-include positive fixture.
  - `[medium]` `[patch]` (edge-case-hunter) macro include bypasses literal inspection — computed/macro includes are rejected as unresolved with a fixture.
  - `[medium]` `[patch]` (edge-case-hunter) namespace alias hides qualified references — alias declarations naming foreign modules are rejected with a fixture.
  - `[medium]` `[patch]` (edge-case-hunter) multi-root DFS reports duplicate cycles — canonical rotation deduplicates cycles.
  - `[low]` `[reject]` (edge-case-hunter) non-pure GUI public header compile may lack Qt include paths — no non-pure public header exists in P1; GUI public headers and their declared Qt usage roots belong to the future GUI migration, and the compile hook only checks policy-defined public roots.
  - `[medium]` `[patch]` (edge-case-hunter) unknown `--row` selects zero rows and prints PASS — unknown row IDs now fail with exit 2; planned rows fail when their product targets appear.
  - `[medium]` `[patch]` (edge-case-hunter) configure/build have no timeout — added finite configure (120 s), build (600 s) and ctest (1200 s) timeouts.
  - `[medium]` `[patch]` (edge-case-hunter) live test hardcodes TODAY — fixed live test to use actual current date.
  - `[high]` `[patch]` (edge-case-hunter claim) whitespace/empty exception fields accepted — same strict exception validation patch as above.
  - `[medium]` `[patch]` (verification-gap) value-closure fixture passed through callable scan rather than non-value-header check — fixture now uses a data-only non-value header and asserts the non-value-header detail.
  - `[medium]` `[patch]` (verification-gap) no exception metadata mismatch fixture — added mismatch fixture asserting unsuppressed violation plus unused exception.
  - `[medium]` `[patch]` (verification-gap) live CTest pinned date missed expired exceptions — live test now runs without `--today`.
  - `[medium]` `[patch]` (verification-gap) no pure-module Qt include fixture — added `<QString>` pure-source fixture.
  - `[medium]` `[patch]` (verification-gap) isolation matrix assertions untested — added clean-row acceptance and unexpected-suite rejection fixture using a temporary CMake row.
  - `[medium]` `[patch]` (intent-alignment) trusted scope/policy authority mutable — committed HEAD scope loading and trusted-scope fixture applied; bootstrap untracked integration scope remains the explicitly trusted record.
  - `[medium]` `[patch]` (intent-alignment) CMake/I/O surfaces static and matrix config duplicates policy targets — generator expressions, schema validation and planned-target activation checks added; matrix rows are staging configuration verified against the allowlist; static conservative model noted as residual risk.
  - `[low]` `[patch]` (intent-alignment) header checks regex/fixture-based and legacy façade leak not live — comment/macro/alias/test-only fixes added; current legacy leak stays recorded in inventory for P3 and fixtures prove policy closure rules.
  - `[medium]` `[patch]` (intent-alignment) report-field assertions weak and fixture count mismatch — rejection fixture now validates target/source/destination fields on every emitted violation line; counts updated to 49.
  - `[medium]` `[patch]` (intent-alignment) isolation matrix works on working tree, planned rows skip, matrix untested — added planned-row activation guard, unknown-row failure, fix tools/cli row, add matrix fixture; working-tree candidate is explicitly recorded in verification record.
  - `[medium]` `[patch]` (intent-alignment) T1/G1 blocking only prose and live date pinned — live expiry now runtime-observed; failure exit and retained P4 gate records are verified and recorded.
  - `[low]` `[patch]` (repo-rules) `bmad-maintenance.md` still described only nine-suite Qt-free gate — updated roster text to include `chaos-architecture-guards`.

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` — expected: all positive/negative fixtures and live graph/header checks pass.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` — expected: guards and scope pass for the working tree.
- `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` — expected: guards, fixtures and isolation matrix pass for the candidate revision.
- `ctest --test-dir build/chaos-core -R '^chaos-architecture-guards$' --output-on-failure` — expected: registered guard suite passes in the Qt-free build.

## Auto Run Result

Status: built
- Summary: Added the integration-owned architecture/task-scope guard system: one allowlist with approved edges, exports, required suites and owned/expiring exceptions; graph/configure, header/resolved-include/closure/declaration and git scope checks; legal `FrameView` reader fixtures; fixture proof corpus; tracked local, integration and isolation-matrix invocations; and the P1 violation/test-exception inventory.
- Files changed:
  - `tests/architecture/allowlist.json` — single policy and exception register.
  - `tests/architecture/guard.py` — graph, header and scope guard implementation.
  - `tests/architecture/test_guards.py` + `tests/architecture/fixtures/*` — 49 positive/negative fixtures including legal FrameView readers.
  - `tests/architecture/CMakeLists.txt` + `CMakeLists.txt` — Qt-free `chaos-architecture-guards` CTest registration.
  - `tests/architecture/isolation-matrix.json` + `isolation_matrix.py` — staged module-isolation matrix.
  - `tests/architecture/run-local-verification.sh`, `run-integration-check.sh`, `run-isolation-matrix.sh`, `tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` — tracked invocations and trusted scope.
  - `tests/architecture/inventory.md`, `TESTING.md`, `AGENTS.md`, `bmad-maintenance.md` — baseline violation inventory, test-exception owners/triggers and command documentation.
- Review findings breakdown: 38 findings — 35 patched (high 3, medium 29, low 3), 0 deferred, 3 rejected (`false`: current public roots are future paths and legacy façade leak is deliberately an inventory item for P3–P4; `low`: static CMake conditional analysis is intentionally conservative and a full evaluator is disproportionate; `low`: non-pure GUI public-header Qt compile path is unreachable in P1 and belongs to future GUI migration). Patched counts by verdict: high 3, medium 29, low 3.
- Follow-up review recommendation: true — specific unverified residual risks: (1) P1's bootstrap untracked scope record and its recorded base remain trusted inputs; a worker with OS write access to that record could still re-anchor it (committed HEAD scope records are now protected and proved by fixture); (2) the CMake graph model remains a conservative static interpreter for conditional branches rather than a configured-CMake evaluator, though actual configured builds and tests run in the isolation matrix.
- Verification performed (2026-12-28, candidate `69d0ffc` + working tree): `python3 tests/architecture/test_guards.py --root .` passed 49/49; `run-local-verification.sh ...` passed (guards, 49/49 fixtures, scope); `ctest --test-dir build/chaos-core -R '^chaos-architecture-guards$' --output-on-failure` passed 1/1 in 17.01 s; `run-integration-check.sh ...` passed local verification plus isolation matrix rows simulation-qt-free (6/6), interaction-qt-free (3/3), gui-without-tools (2/2) and planned-row skips; earlier Qt-free core gate passed 10/10 and desktop build/registration included the new suite.
- Residual risks: trusted bootstrap scope/base assumptions above; T1/G1 remain blocked by their retained P4 proof gate entries until P4 records the integrated candidate proof.
