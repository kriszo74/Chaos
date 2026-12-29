---
title: 'Guard architecture and task scope'
type: feature
ticket: '1'
created: '2026-12-28'
status: done
baseline_revision: 9daf2950b5426f68f6e98a36433a033c24d1875d
route: oneshot
route_source: pinned
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: false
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
- Added 104 positive/negative fixtures in `tests/architecture/test_guards.py` and static legal FrameView reader fixtures under `tests/architecture/fixtures/`; registered `chaos-architecture-guards` through `tests/architecture/CMakeLists.txt` and root `CMakeLists.txt`.
- Recorded the baseline production bridge, Interaction facade operation leak and named test-only exceptions in `tests/architecture/inventory.md`; added tracked scope `tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json`, `run-local-verification.sh`, `run-integration-check.sh`, `run-isolation-matrix.sh`, `isolation-matrix.json` and `isolation_matrix.py`; documented commands in `TESTING.md`, `AGENTS.md` and `bmad-maintenance.md`.
- Surprise: the local Qt toolchain is under `build/toolchain/Qt/6.12.1/gcc_64` (as `src/compile.sh` sets), not ambient; the isolation matrix now adds that `CMAKE_PREFIX_PATH` for the GUI row. Planned tools/source-interaction matrix rows remain explicit `SKIP` entries until T1/L1 land.
- Verification (2026-12-28, candidate `69d0ffc` + P1 working tree):
  - `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` passed (guards, 104/104 fixtures, scope check).
  - `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` passed (local verification; isolation matrix product-only builds clean and simulation 6/6, interaction 3/3, GUI 2/2 suites; planned rows skipped).
  - Qt-free `build/chaos-core` configure/build/CTest passed 10/10 suites including `chaos-architecture-guards`.
  - Desktop `./src/compile.sh`, full build, `ctest -N` registration (12 suites) and focused `chaos-architecture-guards` passed; full desktop Qt suites passed in the isolated GUI matrix row.
  - T1 and G1 ticket entries retain their P4 shared-prerequisite proof gates in `unknown`; failed guards/fixtures or invalid exceptions exit non-zero.
  - Review-patch verification (2026-12-28): reran `python3 tests/architecture/test_guards.py --root .`, `run-local-verification.sh` (104/104 fixtures), `ctest --test-dir build/chaos-core -R '^chaos-architecture-guards$' --output-on-failure` and `run-integration-check.sh` (clean candidate revision; local verification, all active isolation rows and planned-row skip).
  - Follow-up thorough-review pass (2026-12-29): fixed the trusted-scope anchor (first commit in HEAD history adding the scope path), required top-level allowlist keys/types/overlap/exception-kind validation, CMake fail-closed unresolved variables/genex plus foreach/GLOB/aux/ALIAS/IMPORTED/legacy add_test handling, public-edge and production-to-test link checks plus test source ownership, full qualified-reference/alias matching, value-closure callable scanning, read/compiler failure reporting, isolation config schema/coverage validation, active-row CLI fixtures, clean-tree integration check and CMake build of the legal FrameView fixture. Blocked on module-owner approval of the temporary exceptions (see Auto Run Result).
  - Resumed review pass (2026-12-29): baseline `9daf2950b5426f68f6e98a36433a033c24d1875d` records the human-confirmed module-owner approvals for every scoped exception, resolving the prior blocking condition; reran all verification commands at that candidate and recorded the resumed baseline and results in `tests/architecture/inventory.md`.
  - Follow-up thorough-review pass (2026-12-29, HEAD `f5249663bc35ccbc88ba9bcb1e089f827fdc020a`): five lenses ran on the follow-up diff (plan/inventory record only); all 15 findings were rejected as plan-only or already-resolved provenance and no code change was required. Reran guards/fixtures (104/104), local verification, integration check in a clean detached worktree at `f524966` with the local Qt prefix, and the Qt-free `chaos-architecture-guards` CTest (1/1); all passed.

## Plan Change Log

## Review Triage Log

### 2026-12-28 — Review pass
- verdicts: 38 findings — high 3, medium 29, low 5, false 1, maybe-false 0
- findings:
  - `[high]` `[patch]` (blind-hunter) scope allows the mutable scope/policy paths and trusts a worktree scope record — scope now loads a committed HEAD record when tracked and a committed trusted-scope self-expansion fixture proves rewritten scopes cannot widen access; P1 bootstrap integration scope remains an approved trusted record.
  - `[medium]` `[patch]` (blind-hunter) tools isolation row lists `chaos-headless` without the `cli` module — matrix row now stages `simulation`, `tools` and `cli`.
  - `[medium]` `[patch]` (blind-hunter) live test pinned TODAY — live repository check now uses the real current date; fixed fixture cases keep `TODAY`.
  - `[low]` `[patch]` (blind-hunter) documented 35 fixtures versus 37 cases — docs and plan record the fixture count; the current count is maintained in Implementation Notes and inventory.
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
  - `[medium]` `[patch]` (intent-alignment) report-field assertions weak and fixture count mismatch — rejection fixture validates target/source/destination fields on every emitted violation line; the current fixture count is maintained in Implementation Notes and inventory.
  - `[medium]` `[patch]` (intent-alignment) isolation matrix works on working tree, planned rows skip, matrix untested — added planned-row activation guard, unknown-row failure, fix tools/cli row, add matrix fixture; working-tree candidate is explicitly recorded in verification record.
  - `[medium]` `[patch]` (intent-alignment) T1/G1 blocking only prose and live date pinned — live expiry now runtime-observed; failure exit and retained P4 gate records are verified and recorded.
  - `[low]` `[patch]` (repo-rules) `bmad-maintenance.md` still described only nine-suite Qt-free gate — updated roster text to include `chaos-architecture-guards`.

### 2026-12-29 — Review pass
- verdicts: 40 findings — high 6, medium 22, low 7, false 5, maybe-false 0
- findings:
  - `[high]` `[patch]` (blind-hunter) trusted scope record loaded relative to the worktree `base` or oldest commit in that range — trusted record now loads from the first commit in HEAD history adding the scope path, base comes from the trusted record, and base/ticket tampering fixtures pass.
  - `[false]` `[reject]` (blind-hunter) scope allows `tests/architecture/**` and a task can edit `allowlist.json` — story 13.1 is the integration-owned policy change, its scope record explicitly assigns policy paths, and allowed-path expansion is separately rejected by `untrusted-scope-rewrite`; future task scopes do not inherit this scope.
  - `[low]` `[patch]` (blind-hunter) documented 49 fixtures versus 72 actual cases — current docs and plan record the final 104-case fixture count.
  - `[low]` `[reject]` (blind-hunter) declared public header roots do not exist yet and schema does not validate root existence — P1 acceptance explicitly records future public roots and proves closure on fixtures; adding a planned-root existence schema would add a policy surface beyond this ticket and P2/P3 prove the real roots.
  - `[false]` `[reject]` (blind-hunter) legacy facade leak is prose only with no machine exception — carried from prior row 5/34: P1 records the existing leak for P3 and proves the closure rules on independent fixtures.
  - `[high]` `[patch]` (blind-hunter) CMake model fails open on unknown variables and unmodeled GLOB/aux/ALIAS/IMPORTED constructs — unknown variables are preserved and flagged as `unresolved-cmake-variable`, standard current-dir variables resolve, GLOB/GLOB_RECURSE and aux_source_directory expand, ALIAS targets resolve, IMPORTED/option keywords are skipped, and fixtures cover fail-closed cases.
  - `[medium]` `[patch]` (blind-hunter) qualified-reference and namespace-alias regexes handle only two components — full qualified paths including spaces and leading `::` are matched and reported, with prefix-aware exception matching and values-namespace fixtures.
  - `[medium]` `[patch]` (blind-hunter) header reads and compiler launch failures are swallowed or crash — read failures emit `source-read-failure`, compile catches `OSError`/invalid `CXX` shlex splits, and a missing-compiler fixture proves a structured violation without traceback.
  - `[medium]` `[patch]` (blind-hunter) legal FrameView fixture CMake lacks C++17 and its CMake build is untested — fixture declares C++17 and the test configures, builds and runs the fixture executable.
  - `[low]` `[reject]` (blind-hunter) active isolation rows do not include allowlist dependency closure (`source-interaction`) — `allowed_edges` declares permitted edges rather than current links; the planned `source-interaction` row activates when L1 lands and the planned-row guard fails as soon as those targets exist.
  - `[medium]` `[patch]` (blind-hunter) isolation matrix config lacks schema/owner/field-type/coverage validation — `config_policy_errors` now validates schema, owner, row types, module/target references and full module/target coverage with CLI fixtures.
  - `[low]` `[reject]` (blind-hunter) staged isolation project generates a synthetic CMakeLists instead of using the root CMake — staged subset builds are the isolation mechanism; active rows mirror the current root settings and the real desktop/core gates still run the root build.
  - `[medium]` `[patch]` (blind-hunter) allowlist schema defaults missing required keys to empty, does not validate exception kind or overlapping source paths — required top-level keys now fail schema validation, exception kind is enumerated, module path/source-glob overlap is rejected, and fixtures cover each.
  - `[medium]` `[patch]` (blind-hunter) graph checks allow PUBLIC-declared edges with PRIVATE links, production-to-test links and foreign test-target sources — all three are rejected with fixtures, including alias-resolved links.
  - `[medium]` `[patch]` (blind-hunter) partial `graph`/`headers` commands skip metadata/expiry validation for out-of-domain exceptions — all exceptions are validated and expired before domain filtering; domain-only matching/unused reporting is tested.
  - `[medium]` `[patch]` (blind-hunter) many negative branches lack fixtures and rejection assertions accept empty fields — added schema/kind/overlap, CMake variable/genex, foreach, ALIAS/IMPORTED, old `add_test`, scope tamper/uncommitted, resolved-include, values-namespace, callable and subcommand fixtures, and rejection asserts non-empty target/source/destination.
  - `[false]` `[reject]` (blind-hunter) `review_loop_iteration: 0` is stale after one review pass — the counter increments only on `bad_plan` loopbacks, and none occurred; zero is correct.
  - `[high]` `[patch]` (edge-case-hunter) scope file absent at base lets the first added commit self-approve widened paths — the trusted anchor is now the first commit in HEAD history that added the scope path, worktree base/ticket tampering and committed rewrites are rejected; the P1 introduction commit remains the reviewed bootstrap record.
  - `[medium]` `[patch]` (edge-case-hunter) missing `required_test_suites`/`exceptions`/`approved_exports` keys are silently defaulted — all documented top-level keys are required, with missing-key fixture.
  - `[medium]` `[patch]` (edge-case-hunter) wrong allowlist field types crash with traceback — schema violations now stop before graph/header evaluation, with wrong-type fixture.
  - `[medium]` `[patch]` (edge-case-hunter) missing/empty/non-executable `CXX` or wrapper arguments crash — `shlex.split`, `OSError` handling and missing-compiler fixture applied.
  - `[high]` `[patch]` (edge-case-hunter) unset CMake variable disappears from the model — unresolved variables remain visible and emit structured violations for links, sources, includes and exported usage, with fixtures.
  - `[medium]` `[patch]` (edge-case-hunter) `foreach` implicit ITEMS and RANGE forms are skipped — both forms are modeled, with link-generation fixtures.
  - `[medium]` `[patch]` (edge-case-hunter) ALIAS/IMPORTED libraries become false sources/targets — ALIAS entries resolve links to their target, IMPORTED entries are skipped, option keywords are filtered, and fixtures cover both.
  - `[medium]` `[patch]` (edge-case-hunter) legacy `add_test(name command)` signature is not recorded — legacy signature registers the suite and has a positive fixture.
  - `[medium]` `[patch]` (edge-case-hunter) qualified references with spaces around `::` and leading-scope aliases bypass detection — regexes accept optional whitespace/leading `::` and fixtures cover both.
  - `[medium]` `[patch]` (edge-case-hunter) value-closure callable scan misses declarations after `{`/`;` and constructors/destructors — scanner now covers statement boundaries, defaulted/deleted destructors and same-line operations with fixtures.
  - `[medium]` `[patch]` (edge-case-hunter) type ownership misses `alignas`/attribute-prefixed types — type index accepts attribute/alignas prefixes and aligned forward-declaration fixture is rejected.
  - `[medium]` `[patch]` (edge-case-hunter) any local `q*.h` header is falsely treated as Qt — pure-module Qt check now requires the include not to resolve to a local project header; local `queue.h` fixture passes.
  - `[low]` `[patch]` (edge-case-hunter) staged tools row does not copy shared simulation fixtures — shared `tests/simulation` fixture tree is copied for any staged test row without registering its CMake.
  - `[high]` `[patch]` (edge-case-hunter claim) first scope-introduction commit can self-approve — same trusted-anchor fix and tamper fixtures as the earlier scope finding; bootstrap introduction remains the reviewed record.
  - `[medium]` `[patch]` (verification-gap) no scope fixture for base/ticket tampering — added committed-forbidden base-rewrite and ticket-rewrite fixtures asserting `untrusted-scope-rewrite` and `out-of-scope-path`.
  - `[medium]` `[patch]` (verification-gap) isolation matrix CLI never runs an active passing/failing row — added active-row CLI fixture that passes a clean project and fails on unexpected suite.
  - `[low]` `[patch]` (verification-gap) duplicate exception IDs have no fixture — added duplicate-ID fixture asserting `unapproved-exception`.
  - `[medium]` `[patch]` (verification-gap) `graph`/`headers` subcommands and domain exception filtering are untested — added mixed-domain exception fixture covering both subcommands and expired out-of-domain rejection.
  - `[false]` `[reject]` (intent-alignment) real-repository public/value closure does not run while fixtures prove it — carried from prior rows 5/34: the repository still has no public value roots until P2/P3, P1 records the existing leak and fixtures prove the policy closure; P3/P4 prove the live facade.
  - `[medium]` `[patch]` (intent-alignment) integration check labels HEAD but verifies a dirty worktree — `run-integration-check.sh` now refuses a non-clean worktree before running guards/matrix, and the verification-script fixture commits its stub files.
  - `[false]` `[reject]` (intent-alignment) T1/G1 blocking relies on exit codes and ticket P4 gate records rather than a repository hook — the story assumes no existing CI workflow; required tracked commands fail non-zero and the T1/G1 entries retain their P4 proof gate records.
  - `[low]` `[reject]` (intent-alignment) isolation matrix uses generated staging and skips planned rows — staged subset builds are intentional, planned rows cannot build absent modules and fail activation as soon as targets exist; active rows are verified.
  - `[high]` `[patch]` (intent-alignment) every allowlist exception is approved by integration owner despite the invariant that module owners approve their scoped exceptions — action blocked: recording truthful module-owner approvals requires a human decision; the worker cannot self-approve exceptions or fabricate module-owner sign-off. HALT blocked pending module-owner approvals.

### 2026-12-29 — Review pass
- verdicts: 14 findings — high 0, medium 0, low 7, false 7, maybe-false 0
- findings:
  - `[low]` `[reject]` (blind-hunter) verification record removed without replacement — plan-only mid-review snapshot: this pass reruns verification and step-04 finalization rewrites `## Auto Run Result`; no code defect or deviation.
  - `[false]` `[reject]` (blind-hunter) unresolved blocking condition silently erased — commit `9daf295` updates every allowlist exception to human-confirmed module-owner approval; the blocking condition is resolved in the classified baseline.
  - `[false]` `[reject]` (blind-hunter) review audit trail deleted — the historical `## Review Triage Log` and implementation notes remain; only the transient Auto Run Result was removed and it is restored at finalization.
  - `[low]` `[reject]` (blind-hunter) baseline revision change unexplained and unverified — `9daf295` is current HEAD at the resumed step-03 containing the confirmed approvals; all verification commands were rerun against it and the final result records that; plan-only.
  - `[low]` `[reject]` (blind-hunter) metadata formatting drift — the unquoted `baseline_revision` hex string parses as a YAML string (it contains letters) and changes no behavior; plan formatting only.
  - `[low]` `[reject]` (edge-case-hunter) status in-review while implementation notes/triage still say blocked — the prior triage row is historical and retained; commit `9daf295` confirms approvals; the resumed implementation note and final Auto Run Result record resolution; plan-only.
  - `[low]` `[reject]` (edge-case-hunter) Auto Run Result removed while implementation notes reference it — same transient mid-review state as the first row; finalization restores the section and reference; no code defect.
  - `[low]` `[patch]` (edge-case-hunter) baseline_revision `9daf295` conflicts with inventory/notes baseline `69d0ffc` — added the resumed 2026-12-29 verification record at `9daf295` to `tests/architecture/inventory.md` and appended a resumed implementation note so both baselines now distinguish initial implementation from the resumed review candidate.
  - `[false]` `[reject]` (intent-alignment) diff touches only metadata and no checker/policy/fixture tests — expected for a resumed pass: implementation, policy, fixtures and prior review fixes are committed in baseline `9daf295`, and verification reruns all tests against that tree; no code change was needed.
  - `[false]` `[reject]` (intent-alignment) approval provenance remains an editable allowlist string the checker cannot verify — commit `9daf295` records human-confirmed module-owner approvals for every scoped exception; the checker enforces non-empty/well-formed `approved_by` and rejects malformed or overbroad entries, while identity attestation belongs to version-controlled human review rather than a machine oracle.
  - `[false]` `[reject]` (intent-alignment) T1/G1 blocking relies on exit codes and P4 gate records rather than a repository hook — carried: prior triage row 160; the story assumes no existing CI workflow, required commands fail non-zero, and the T1/G1 ticket entries retain their verified P4 gate records.
  - `[low]` `[reject]` (intent-alignment) REQ-01 record-both-runs removed and Implementation Notes line 72 dangles — step-04 finalization restores `## Auto Run Result` with fresh local and integration run records; plan-only transient, no code defect.
  - `[false]` `[reject]` (intent-alignment) public/value closure proof is fixture-only — carried: prior triage rows 5/34/158; the repository has no public/value roots until P2/P3, P1 records the leak and fixtures prove the closure policy, and P3/P4 prove the live façade.
  - `[false]` `[reject]` (intent-alignment) baseline shift hides implementation from the diff — baseline `9daf295` is current HEAD for a resumed pass and already contains the implementation and confirmed approvals; the diff records workflow state and verification reran against that baseline, so there is no defect.

### 2026-12-29 — Review pass
- verdicts: 15 findings — high 0, medium 0, low 10, false 5, maybe-false 0
- findings:
  - `[low]` `[reject]` (blind-hunter) verification/Auto Run Result summary missing from the snapshot — carried: plan-only mid-review snapshot; the transient section was reset before this follow-up pass and step-04 finalization rewrites `## Auto Run Result` with this pass's local and integration records; no code defect or deviation.
  - `[low]` `[reject]` (blind-hunter) Verification section lists only expected outputs and the resumed entry omits direct test_guards/graph/header results — carried: `## Verification` is the tracked command roster by design and the inventory resumed record plus the restored Auto Run Result carry outcomes; this pass reran all four commands (104/104 fixtures, local verification, integration check, chaos-architecture-guards 1/1); no code defect.
  - `[low]` `[reject]` (blind-hunter) Auto Run Result deletion removed residual risks, files-changed and review-breakdown sections — carried: same transient reset; finalization restores the section including residual risks and this pass's breakdown; historical triage rows and implementation notes remain; no code defect.
  - `[low]` `[reject]` (blind-hunter) Implementation Notes and Plan Change Log cross-references to Auto Run Result dangle in the snapshot — carried: transient mid-review state; finalization restores `## Auto Run Result`, clearing the dangling reference; plan-only, no code defect.
  - `[false]` `[reject]` (blind-hunter) human-confirmed approvals lack an approver-exception mapping or evidence — carried from the prior approval-provenance row: `tests/architecture/allowlist.json` records `owner` and `approved_by` per exception (Simulation/Interaction/GUI module owner, human-confirmed 2026-12-29) with removal triggers, and commit `9daf295` records the attestation; personal identity attestation belongs to version-controlled human review, not a machine oracle.
  - `[low]` `[reject]` (blind-hunter) blocked_at/blocked_reason removed without resolved_at/resolved_by — plan-only metadata with no schema field for resolution markers; git history retains the prior blocked fields and commit `9daf295` plus the inventory resumed record document the resolution; no code defect or deviation.
  - `[low]` `[reject]` (blind-hunter) historical high-severity blocked triage row is not marked superseded — carried: triage rows are a historical audit log and stay as written; the resumed implementation note, latest triage entry, inventory verification record and Auto Run Result record resolution by commit `9daf295`; plan-only.
  - `[low]` `[reject]` (blind-hunter) resumed verification entry omits reproducibility environment and Qt settings disappeared — the Qt toolchain path remains documented in the implementation notes and `isolation_matrix.py` applies `CHAOS_QT_PREFIX`/the default `build/toolchain` prefix automatically; the entry ties runs to candidate `9daf295` and exact commands; documentation-only nit with no behavior defect.
  - `[low]` `[reject]` (edge-case-hunter) unquoted baseline_revision could parse as a number — carried: the current hash `9daf2950b5426f68f6e98a36433a033c24d1875d` contains letters and parses as a YAML string; no behavior change; plan formatting only.
  - `[low]` `[reject]` (edge-case-hunter) removed Auto Run Result leaves Implementation Notes line 72 reference orphaned — carried: transient mid-review snapshot; finalization restores `## Auto Run Result` with fresh run records; no code defect.
  - `[false]` `[reject]` (intent-alignment) baseline shift to `9daf295` hides implementation and approval changes from the diff — carried: `9daf295` is the resumed baseline containing the implementation and human-confirmed approvals; this follow-up changes only workflow state and verification reruns against that baseline, so there is no code defect.
  - `[false]` `[reject]` (intent-alignment) approval provenance remains an editable JSON string the checker cannot verify — carried: commit `9daf295` records human-confirmed module-owner approvals per exception in the allowlist; the checker enforces well-formed `owner`/`approved_by` entries, while identity attestation belongs to version-controlled human review rather than a machine oracle.
  - `[low]` `[reject]` (intent-alignment) Auto Run Result removal leaves the story artifact less complete in the snapshot — carried: transient reset before the follow-up pass; finalization restores `## Auto Run Result`; plan-only, no code defect.
  - `[false]` `[reject]` (intent-alignment) this diff does not touch T1/G1 blocking or the guard code; REQ-06 behavior lives in the baseline — carried: required tracked commands fail non-zero and the T1/G1 entries retain their verified P4 gate records; the follow-up pass changes workflow state and re-verifies the baseline; no defect.
  - `[false]` `[reject]` (intent-alignment) the diff does not itself exercise fixture/test coverage — carried: expected for a follow-up pass; implementation, policy and fixtures are committed in baseline `9daf295` and this pass reran all required verification (104/104 fixtures, local verification, integration check, chaos-architecture-guards 1/1); no defect.

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` — expected: all positive/negative fixtures and live graph/header checks pass.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` — expected: guards and scope pass for the working tree.
- `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` — expected: guards, fixtures and isolation matrix pass for the candidate revision.
- `ctest --test-dir build/chaos-core -R '^chaos-architecture-guards$' --output-on-failure` — expected: registered guard suite passes in the Qt-free build.

## Auto Run Result

Status: built

Summary: Follow-up thorough-review pass on the P1 guard subsystem and plan result at baseline `9daf2950b5426f68f6e98a36433a033c24d1875d` (HEAD `f5249663bc35ccbc88ba9bcb1e089f827fdc020a`). The guard implementation, allowlist, fixtures, tracked invocations, inventory and human-confirmed module-owner exception approvals were already committed in the baseline/prior pass; this pass ran all five review lenses on the follow-up diff, triaged 15 findings as plan-only or already-resolved provenance with no code defect, reran every required verification command successfully, and restored the final result record with `status: built`.

Files changed:
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-guard-architecture-and-task-scope-result.md` — appended follow-up review triage log and implementation note, restored `## Auto Run Result`, left plans/deferred ledger unchanged, and set `status: built`.
- `tests/architecture/inventory.md` — already updated in the resumed baseline commit `f524966` with the 2026-12-29 `9daf295` verification record; no further edits in this pass.

Review findings breakdown:
- Review pass: 15 findings — high 0, medium 0, low 10, false 5, maybe-false 0.
- Patched: 0 entries (high 0, medium 0, low 0).
- Deferred: 0 entries (deferred ledger unchanged).
- Rejected: 15 entries:
  - blind-hunter snapshot missing Auto Run Result/verification summary — plan-only transient reset; finalization restores the section with fresh records; no code defect.
  - blind-hunter Verification only expected outputs / resumed entry omits direct test results — command roster by design; inventory and restored result record outcomes; all four commands reran and passed.
  - blind-hunter deletion removed residual risks/files changed/review breakdown — transient reset; restored in this result; no code defect.
  - blind-hunter dangling Auto Run Result references — cleared by the restored section; plan-only.
  - blind-hunter approvals lack approver-exception mapping — allowlist records `owner`/`approved_by` per exception and `9daf295` records the attestation; personal identity attestation belongs to version-controlled human review.
  - blind-hunter blocked metadata removed without resolved_at — plan metadata only; git history retains it and commit `9daf295` plus inventory record the resolution.
  - blind-hunter historical blocked triage row not marked superseded — audit log retained; later notes/triage/inventory/result record the resolution.
  - blind-hunter reproducibility environment/Qt settings missing — Qt toolchain path remains in implementation notes and the isolation matrix resolves the prefix automatically; record ties runs to the candidate revision.
  - edge-case unquoted baseline_revision could parse numeric — hash contains letters and parses as a YAML string; formatting only.
  - edge-case removed result leaves dangling line 72 reference — transient snapshot; restored in finalization.
  - intent-alignment baseline shift hides implementation — baseline already contains the implementation and human-confirmed approvals; follow-up changes workflow state only and re-verifies against it.
  - intent-alignment approval provenance editable JSON string — checker validates well-formed entries; identity attestation lives in version-controlled human review rather than a machine oracle.
  - intent-alignment result removal leaves artifact incomplete — transient reset; restored.
  - intent-alignment T1/G1 blocking not touched / behavior lives in baseline — required commands fail non-zero and T1/G1 entries retain their verified P4 gate records.
  - intent-alignment diff does not exercise fixtures/tests — expected for a follow-up pass; baseline contains the implementation and fixtures, and all required verification reran green.
- Follow-up review recommendation: false — follow-up pass patched no high/medium/low entries; work has converged.

Verification performed (2026-12-29):
- `python3 tests/architecture/test_guards.py --root .` — 104 passed, 0 failed.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` — aggregate guards, 104/104 fixtures and scope check passed; `LOCAL VERIFICATION PASSED`.
- `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-1-guard-architecture-and-task-scope.json` — passed in a clean detached worktree at HEAD `f5249663bc35ccbc88ba9bcb1e089f827fdc020a` with `CHAOS_QT_PREFIX` pointing at the local Qt toolchain: local verification plus active isolation rows `simulation-qt-free` (6 suites), `interaction-qt-free` (3 suites) and `gui-without-tools` (2 suites); planned rows `tools-qt-free` and `source-interaction-qt-free` skipped; `INTEGRATION CHECK PASSED`.
- `ctest --test-dir build/chaos-core -R '^chaos-architecture-guards$' --output-on-failure` — 1/1 passed.
- Earlier resumed verification at candidate `9daf295` remains recorded in `tests/architecture/inventory.md`; T1 and G1 ticket entries still retain their P4 gate in `unknown`.

Residual risks:
- P1 public/value closure and standalone public-header compile rules are proven on fixtures; live public/value roots arrive in P2/P3 and the live isolated façade is proved by P3/P4.
- Module-owner approvals are tracked policy attestations; they are not cryptographically machine-verified identities.
- The required integration check remains a tracked candidate command rather than an existing CI workflow hook, as the story assumes no existing CI workflow.
- Planned isolation rows `tools-qt-free` and `source-interaction-qt-free` remain `SKIP` until T1/L1 land.

