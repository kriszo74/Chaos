---
title: 'Establish an independent model boundary'
type: feature
ticket: '1'
created: '2026-12-29'
status: done
baseline_revision: '3c296735ab8a0f81576c610ebedd01143f386a60'
route: full
route_source: auto
risk: high
review: thorough
review_source: pinned
lenses_ran: [blind-hunter, edge-case-hunter, verification-gap, intent-alignment, repo-rules]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - '_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md'
  - '_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md'
  - 'TESTING.md'
  - 'tests/source-interaction/TESTING.md'
  - 'tests/architecture/inventory.md'
warnings: [oversized]
deferred:
  - summary: >-
      tests/gui/TESTING.md still describes the full desktop run as including "ten Qt-free suites".
    evidence: |-
      Pre-existing stale count at baseline 3c296735ab8a0f81576c610ebedd01143f386a60 (eleven Qt-free tests existed before L1; twelve after L1). The GUI-owned guide is outside the trusted L1 scope and no source or test defect results from the stale prose; update it with GUI owner approval.
    location: >-
      tests/gui/TESTING.md:29
    severity: low
operator_actions:
  - 'Record the Integration decision approving the L1 shared root CMake registration, new public boundary and allowlist/isolation-matrix/central-documentation updates.'
  - 'Record the program owner acceptance of the L1 target revision fb562c115d07955d0cc27f81b406117d43ad18e9 and its isolation evidence for the L2 handoff.'
  - 'Confirm the separate reviewer inspection of the isolated build and reverse-dependency negative proof before accepting the L1 handoff.'
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06; INV-1, INV-2

**Problem:** The five-module build has no source-interaction target, public boundary or independent test, so Simulation cannot later consume an isolated model-facing leaf and the architecture guards have no live target proving independence from other Chaos modules and Qt.

**Approach:** Add `src/source-interaction/` with the Qt-free static target `chaos-source-interaction`, a namespace-only public boundary header, its private compilation unit and one independent module test. Register the target/test, activate the allowlist and isolation-matrix row, add reverse include/link and legal-consumer guard evidence, update the test roster docs, and record the isolated candidate and L2 handoff receipt.

## Boundaries & Constraints

**Always:** INV-1: the module shall not depend on other Chaos modules or Qt; it has no outgoing production edges. INV-2: Simulation remains the only run-state writer; this module exposes no state, time, persistence or presentation. Keep the public boundary free of any model, scientific law, registry, plugin loader or fictitious/empty payload. Keep `BUILD_TESTING` independent of product targets and keep all existing module/desktop behavior unchanged.

**Never:** Do not implement a model, interaction law, history-dependent behavior, payload input/output type, registry or dummy symbol; do not link `chaos-source-interaction` to Simulation or any other Chaos/Qt target; do not add reverse include permission or widen allowed edges; do not change Simulation/Interaction/GUI sources or tests; do not edit ticket files, mark the ticket done, or close the initiative. Integration approval/acceptance for shared root registration and the new public boundary remains an operator action, not fabricated evidence.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, REQ-03 | PRODUCT_ONLY_ISOLATION | Fresh staged `source-interaction` row with `CHAOS_BUILD_GUI=OFF`, `BUILD_TESTING=OFF`, Qt discovery disabled | `chaos-source-interaction` static archive builds; no test executable and no CTest registration | Any other Chaos provider, Qt discovery or test artifact fails the isolation gate |
| REQ-01, REQ-03, REQ-04 | TESTING_ISOLATION | Fresh staged `source-interaction` row with `BUILD_TESTING=ON`, Qt discovery disabled | Target, public consumer and `source-interaction-test` build/run; only `chaos-source-interaction` suite is registered and passes | Any missing/extra suite or other-module dependency fails the row |
| REQ-02, REQ-03 | BOUNDARY_CONSUMER | Consumer includes `chaos/source_interaction/boundary.h` using only target usage requirements | Header compiles standalone and under a linked CMake consumer; `chaos::source_interaction` namespace is available; no model/law/registry/payload exists | Missing include root or non-independent header fails consumer compilation/guard |
| REQ-05 | REVERSE_INCLUDE | Negative fixture adds a source-interaction source including a Simulation header | Architecture guard rejects it with `forbidden-direct-include` | A passing reverse include fixture fails the guard suite |
| REQ-05 | REVERSE_LINK | Negative fixture links `chaos-source-interaction` privately to `chaos-simulation` | Architecture guard rejects it with `forbidden-direct-link` | A passing reverse link fixture fails the guard suite |
| REQ-06 | HANDOFF | Isolated target revision passes all checks | Result records full revision, commands, isolation and guard evidence for L2; Integration/owner acceptance is tracked as an operator action | Missing evidence keeps the handoff/operator action open |
| INV-1, INV-2 | REGRESSION | Existing Simulation, Interaction, architecture and desktop suites | Existing suites keep passing; no new module writes Simulation state; production dependency graph has no Source Interaction outgoing edge | Any regression or graph edge blocks completion |

</intent-contract>

## Code Map

- `CMakeLists.txt` -- root registration: add `src/source-interaction` before Simulation and `tests/source-interaction` under `BUILD_TESTING`.
- `src/source-interaction/CMakeLists.txt` -- define static target `chaos-source-interaction` from the private boundary unit; export only `src/source-interaction/include`; `cxx_std_17`; no links or Qt.
- `src/source-interaction/include/chaos/source_interaction/boundary.h` -- minimal public boundary: include guard/pragma once, namespace `chaos::source_interaction`, documentation comment only; no model, law, registry or payload declarations.
- `src/source-interaction/internal/boundary.cpp` -- private translation unit including the public boundary so the static target has a verifiable build artifact; no behavior or symbols beyond the empty namespace.
- `tests/source-interaction/CMakeLists.txt` -- add executable `source-interaction-test` linked only to `chaos-source-interaction`; register CTest `chaos-source-interaction`.
- `tests/source-interaction/source-interaction-test.cpp` -- independent module test including the public boundary and proving namespace/header availability; check style matches plain Qt-free suites.
- `tests/source-interaction/TESTING.md` -- replace planned state with active suite, direct/focused commands, coverage boundary and gates.
- `tests/architecture/allowlist.json` -- set source-interaction `planned: false`, add test target `source-interaction-test`, add required suite `chaos-source-interaction`; keep no outgoing edge and `value_header_roots: []`.
- `tests/architecture/isolation-matrix.json` -- activate `source-interaction-qt-free`: `planned: false`, `test_modules: [source-interaction]`, product `chaos-source-interaction`, test target `source-interaction-test`, suite `chaos-source-interaction`.
- `tests/architecture/test_guards.py` -- keep reverse-link fixture, add reverse-include rejection fixture, and add a live source-interaction boundary reader compile/link check; update fixture count expectations only if asserted.
- `tests/architecture/fixtures/current/source_interaction_boundary_reader.cpp` -- new legal consumer fixture including only the public boundary and exercising the namespace using only the target's declared usage root.
- `tests/architecture/inventory.md` -- record active source-interaction policy, reverse fixture evidence and the L1 receipt/operator-held acceptance.
- `tests/architecture/scopes/1-1-establish-an-independent-model-boundary.json` -- trusted scope for source/test, root CMake, integration docs/policy/fixtures and this result file.
- `TESTING.md`, `AGENTS.md` -- update roster counts (twelve Qt-free tests / 14 total), suite table and module-boundary documentation for the new module.
- `_bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/tickets/epic-source-interaction-boundary/tickets/story-establish-an-independent-model-boundary-result.md` -- this plan, implementation evidence, review triage, L2 handoff and final Auto Run Result.

## Tasks & Acceptance

**Execution:**
- [x] `src/source-interaction/include/chaos/source_interaction/boundary.h` and `src/source-interaction/internal/boundary.cpp` -- add the minimal namespace-only public boundary and private compilation unit with no model/law/registry/payload declarations -- REQ-02/REQ-03/INV-1.
- [x] `src/source-interaction/CMakeLists.txt` -- define Qt-free static target `chaos-source-interaction`, export only the public include root, use `cxx_std_17`, and add no Chaos/Qt links -- REQ-01/REQ-02/REQ-03/INV-1.
- [x] `CMakeLists.txt` and `tests/source-interaction/CMakeLists.txt` -- register `src/source-interaction` and its independent test executable/CTest case under `BUILD_TESTING` -- REQ-01/REQ-03/REQ-04.
- [x] `tests/source-interaction/source-interaction-test.cpp` -- include the public boundary and verify the module-local header/namespace contract without other Chaos modules -- REQ-02/REQ-03/REQ-04.
- [x] `tests/architecture/allowlist.json`, `tests/architecture/isolation-matrix.json`, `tests/architecture/test_guards.py` and `tests/architecture/fixtures/current/source_interaction_boundary_reader.cpp` -- activate the module/test/suite policy, add reverse include rejection and live boundary-consumer fixtures while retaining reverse link rejection, and prove no outgoing dependency -- REQ-01/REQ-03/REQ-04/REQ-05/INV-1.
- [x] `tests/source-interaction/TESTING.md`, `TESTING.md`, `AGENTS.md`, `tests/architecture/inventory.md` and `tests/architecture/scopes/1-1-establish-an-independent-model-boundary.json` -- document the active suite/roster, record trusted scope and guard evidence, and state the pending Integration/owner acceptance without fabricating it -- REQ-06.
- [x] Result file -- record the full candidate revision, verification commands/results, review triage, L2 handoff evidence and operator actions; finalize frontmatter status per the workflow/operator rule without marking the ticket done -- REQ-06.

**Acceptance Criteria:**
- REQ-01: WHEN a fresh Qt-disabled configuration builds the product targets, the system shall produce `chaos-source-interaction` with no link or include dependency on any other Chaos module or Qt.
- REQ-02: WHEN the public boundary is inspected and compiled, it shall expose only the `chaos/source_interaction` boundary header/namespace and shall contain no model, scientific law, registry, plugin loader or fictitious payload.
- REQ-03: WHEN only the source-interaction module and its public consumer are staged with Qt discovery disabled and all other Chaos modules absent, the target and consumer shall configure and build using only the target's declared include/usage requirements.
- REQ-04: WHEN the isolated module build runs with testing enabled, `source-interaction-test` shall build and pass as CTest `chaos-source-interaction`, with no other module test required.
- REQ-05: WHEN a reverse Source Interaction include of a Simulation header or a reverse link to Simulation is introduced, the architecture checks shall reject it with `forbidden-direct-include` or `forbidden-direct-link`.
- REQ-06: WHEN the isolated candidate passes, the result shall record the full revision, commands and isolation evidence for the L2 handoff, while Integration/owner acceptance is recorded as an explicit operator action if not yet granted.
- INV-1: WHEN the production graph and sources are inspected, Source Interaction shall have no outgoing dependency on another Chaos module or Qt and no Simulation state access.
- INV-2: WHEN existing Qt-free and desktop suites run, Simulation shall remain the only run-state writer and existing results shall remain unchanged.

## Implementation Notes

### L1 implementation (2026-12-29)

- Baseline: `3c296735ab8a0f81576c610ebedd01143f386a60`. Implementation commit `1a7bd7d94cbf825d04e43282b0b954e24d73a8e8`; initial receipt commit `41b5ff64abdfe7ffeee2358f08990161c63f57c6`; review-patch commit `fb562c115d07955d0cc27f81b406117d43ad18e9`. Ticket files were not edited.
- Target and boundary: added `src/source-interaction/CMakeLists.txt` defining the pure C++17 static library `chaos-source-interaction` with only `src/source-interaction/include` exported and no Chaos/Qt links. `chaos/source_interaction/boundary.h` declares only the `chaos::source_interaction` namespace; `internal/boundary.cpp` includes it to produce a real archive without behavior, model, law, registry or payload.
- Module test: added `tests/source-interaction/CMakeLists.txt` and `source-interaction-test.cpp`; the test includes the boundary, enforces C++17 through `static_assert`, checks namespace availability and links only `chaos-source-interaction`. Root `CMakeLists.txt` registers the module and test under `BUILD_TESTING`; CTest suite `chaos-source-interaction` runs independently.
- Policy and fixtures: activated `source-interaction` in `tests/architecture/allowlist.json` (including `source-interaction-test` and required suite, no outgoing edge, empty `value_header_roots`), activated `source-interaction-qt-free` in `tests/architecture/isolation-matrix.json`, retained the reverse-link fixture and added private-source and exported-public-header reverse-include fixtures plus a live boundary reader compiled, linked and run with only the approved include root and exact single-header `-MM` closure. Inventory records the L1 receipt; trusted scope is `tests/architecture/scopes/1-1-establish-an-independent-model-boundary.json`.
- Docs: updated `TESTING.md`, `AGENTS.md`, `tests/source-interaction/TESTING.md` and `tests/architecture/inventory.md` for the active suite, roster counts (twelve Qt-free / 14 total), commands, coverage boundary and pending Integration/owner acceptance.
- Review patches (`fb562c1`): removed the tautological test assertion in favor of a C++17 contract/namespace compile check; corrected the boundary-reader comment; fixed roster wording and added desktop commands; strengthened live policy assertions (pure, public header root, empty value roots, test target, required suite); added the public-header reverse-include fixture; changed scope `approved_by` to explicit pending wording; updated inventory to 128 fixtures and recorded the pending governance status honestly.
- Operator-held acceptance: Integration/owner approval of shared root registration, the new public boundary and policy/docs plus L2 handoff acceptance is not granted by automation; it is captured in `operator_actions` and the `awaiting-operator` status.

### L1 handoff receipt for L2 (2026-12-29)

- Final reviewed implementation candidate: `fb562c115d07955d0cc27f81b406117d43ad18e9` (baseline `3c296735ab8a0f81576c610ebedd01143f386a60`; implementation `1a7bd7d94cbf825d04e43282b0b954e24d73a8e8`; receipt `41b5ff64abdfe7ffeee2358f08990161c63f57c6`; review patches `fb562c115d07955d0cc27f81b406117d43ad18e9`).
- Isolated target evidence: `source-interaction-qt-free` product-only build (`BUILD_TESTING=OFF`, Qt discovery disabled) clean, no test artifacts/registrations; testing build (`BUILD_TESTING=ON`) registers and passes only `chaos-source-interaction`; target has no outgoing Chaos/Qt dependency.
- Reverse-edge evidence: existing reverse link fixture (`forbidden-direct-link`) and new reverse include fixtures for private source and exported public header (`forbidden-direct-include`) pass; live boundary reader compiles/links/runs with only `src/source-interaction/include` and exact one-header closure.
- Handoff status: evidence is recorded for Simulation/L2; Integration/owner acceptance and separate reviewer confirmation remain explicit operator actions, not fabricated.

## Plan Change Log

## Review Triage Log

### 2026-12-29 — Thorough review pass
- verdicts: 21 findings — high 0, medium 4, low 10, false 7, maybe-false 0
- findings:
  - `[false]` `[reject]` (blind-hunter) Implementation Notes, Plan Change Log, Review Triage Log empty and `lenses_ran` empty — rejected as review-stage state: this finalization fills triage/notes/result and sets `lenses_ran`; no code defect or deviation.
  - `[false]` `[reject]` (blind-hunter) Verification section has expected commands but no actual results, candidate revision, handoff evidence, operator actions or Auto Run Result — rejected as plan-stage state: finalization adds actual verification, candidate/handoff receipt, operator_actions and Auto Run Result; `baseline_revision` is intentionally the starting revision.
  - `[false]` `[reject]` (blind-hunter) `ticket: '1'` conflicts with scope `1.1`, `deferred: []` omits operator action, `warnings: [oversized]` unexplained — rejected: plan template uses the entry id (`1`) while scope uses the story ref (`1.1`); external acceptance belongs in `operator_actions`; `oversized` is the machine-readable plan-size warning.
  - `[false]` `[reject]` (blind-hunter) Execution checkboxes unchecked — rejected: checkboxes tick at finalization after implementation/review verification; all execution rows are now complete.
  - `[low]` `[patch]` (blind-hunter) `source-interaction-test.cpp` is vacuous (`EXPECT(true)`, unused namespace, unreachable failure) — patched: removed dead failure machinery and added a real `static_assert(__cplusplus >= 201703L, ...)` contract plus namespace include/alias check.
  - `[low]` `[patch]` (blind-hunter) boundary-reader comment overstates that it exercises the namespace — patched comment to state it verifies header compilation and namespace availability under the target usage root only.
  - `[low]` `[patch]` (blind-hunter) `TESTING.md` calls `source-interaction-test` one of ten behavior suites — patched to nine behavior suites, `chaos-source-interaction`, parameter I/O and architecture guards.
  - `[low]` `[patch]` (blind-hunter) Source Interaction guide omits desktop commands and overstates checks — patched to add desktop direct/CTest commands and describe build/run accurately.
  - `[low]` `[patch]` (blind-hunter) `test_guards.py` live check misses `public_header_roots`, empty `value_header_roots`, test target and required suite assertions — patched to assert all listed policy fields in the live policy check.
  - `[low]` `[reject]` (blind-hunter) reverse-include fixture duplicates setup and expected rejection lacks source — rejected: 17-line fixture follows existing fixture style and a shared helper would add indirection; `expect_reject` already validates non-empty source/destination fields and the rule/header assertion proves the reverse include rejection.
  - `[low]` `[patch]` (blind-hunter) no negative fixture for a Simulation include inside the exported public boundary header itself — patched: added `mut_reverse_model_public_header_include` expecting `forbidden-direct-include` on the Simulation header; inventory updated.
  - `[medium]` `[patch]` (blind-hunter) scope `approved_by` embeds pending acceptance in an approval string — patched: scope now says `pending operator/Integration confirmation; no approval claimed`, notes retain pending status and final plan records operator_actions/awaiting-operator (shared pending-governance entry).
  - `[medium]` `[patch]` (intent-alignment) REQ-06 divergence between accepted revision and candidate evidence/acceptance left open — patched: candidate revision, commands and evidence are recorded and acceptance is tracked as explicit operator_actions with awaiting-operator status (shared pending-governance entry; no approval fabricated).
  - `[low]` `[patch]` (intent-alignment) REQ-04 module test body tautological while independence lives in harness — patched with the row 5 test fix; independence remains proven at build/guard surface by the isolation row and guard fixtures.
  - `[false]` `[reject]` (intent-alignment) REQ-02/03 namespace-only boundary exposes no operations/types and absence is not runtime-tested — rejected: intent forbids model/law/payload, so namespace-only is the defensible minimal boundary; absence is inspected in source/target and header closure, and inventing an API would violate the intent.
  - `[false]` `[reject]` (intent-alignment) REQ-05 guard rules unchanged, reverse link reuses existing fixture and fixtures are synthetic — rejected: existing graph/header rules already reject reverse include/link; the three fixture families prove both directions (private/public header include and link), so no guard-rule change is required.
  - `[false]` `[reject]` (intent-alignment) INV-2 proof is indirect via unchanged graph and existing suites — rejected: this module has no state writer, the production graph has no outgoing edge, Simulation sources are unchanged and existing S4/desktop suites pass; no new behavior test is required.
  - `[low]` `[patch]` (repo-rules) `source-interaction-test.cpp` violates oracle convention with tautological `EXPECT` — patched with the row 5 test fix.
  - `[low]` `[defer]` (repo-rules) `tests/gui/TESTING.md` still says "ten Qt-free suites" — deferred: pre-existing stale count at baseline and GUI-owned guide outside trusted L1 scope; recorded in frontmatter `deferred`.
  - `[medium]` `[patch]` (repo-rules) new public header requires an Integration decision not yet granted — patched: scope approved_by is explicitly pending and operator_actions/awaiting-operator record the owed approval without fabrication (shared pending-governance entry).
  - `[medium]` `[patch]` (repo-rules) global shared files require Integration decision/owner approval — patched: same pending-governance handling records the owed approval in scope notes, operator_actions and awaiting-operator status (shared pending-governance entry).

## Design Notes

- Minimal boundary choice: `chaos/source_interaction/boundary.h` declares only the module namespace and a comment marking the future model boundary. Defining a payload/input/output/version API now would be speculative or a dummy payload, which the story forbids; future approved models add their own public values.
- The static target needs one private translation unit (`internal/boundary.cpp`) so product-only isolation can verify a real archive and exported include root without introducing behavior or symbols.
- Independence is enforced twice: the live guard policy has no outgoing edge from `source-interaction`, and the activated isolation row stages only `src/source-interaction` and `tests/source-interaction` with Qt discovery disabled; reverse include/link negative fixtures prove the guard actually rejects both directions.
- Shared root CMake, allowlist, isolation matrix, central docs and new public boundary require Integration/owner acceptance under repo policy; the agent implements and commits the evidence, then leaves that acceptance as an operator action rather than inventing approval.

## Verification

**Commands:**
- `tests/architecture/run-isolation-matrix.sh --row source-interaction-qt-free` -- expected: product-only build clean, `chaos-source-interaction` archive present, no tests with `BUILD_TESTING=OFF`; 1 suite (`chaos-source-interaction`) passes with testing on and Qt disabled.
- `python3 tests/architecture/test_guards.py --root .` -- expected: live graph/header guards, reverse include/link rejection fixtures and current boundary reader pass.
- `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` -- expected: 12/12 Qt-free suites pass.
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: desktop targets build with the new target/test registered.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: 12/12 Qt-free suites pass during iteration.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` -- expected: 14/14 suites pass on final code state, both DPRs and no skips.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/1-1-establish-an-independent-model-boundary.json` and `tests/architecture/run-integration-check.sh tests/architecture/scopes/1-1-establish-an-independent-model-boundary.json` -- expected: `LOCAL VERIFICATION PASSED` / `INTEGRATION CHECK PASSED` on the clean committed candidate with all isolation rows active except planned Tools.

### Verification performed (2026-12-29)

- Final code candidate `fb562c115d07955d0cc27f81b406117d43ad18e9`: full desktop gate `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` passed 14/14 suites in 675.17 s (both DPR suites, no skips); Qt-free core gate configured/built with `CHAOS_BUILD_GUI=OFF`, `BUILD_TESTING=ON`, Qt discovery disabled and passed 12/12 suites; desktop iteration selector passed 12/12; `tests/architecture/isolation-matrix.sh --row source-interaction-qt-free` passed product-only build clean and 1 suite.
- Clean-candidate integration at `fb562c1`: `run-integration-check.sh tests/architecture/scopes/1-1-establish-an-independent-model-boundary.json` passed local verification (`128/128` guard fixtures, trusted scope) and isolation rows `simulation-qt-free` (7 suites), `interaction-qt-free` (3 suites), `source-interaction-qt-free` (1 suite), `gui-without-tools` (2 suites) with `tools-qt-free` skipped as planned; `INTEGRATION CHECK PASSED`.
- Protected paths `src/simulation`, `src/interaction`, `src/gui`, `src/*.cpp`, `src/*.h` and `src/config.toml` were clean against baseline `3c296735ab8a0f81576c610ebedd01143f386a60`; no ticket file was edited.

## Auto Run Result

Status: awaiting-operator

Summary of implemented change: Added the independent Qt-free `chaos-source-interaction` static target with a namespace-only `chaos/source_interaction/boundary.h` public boundary, private boundary compilation unit and module-local `source-interaction-test` / `chaos-source-interaction` CTest suite. Registered the module/test in root CMake under `BUILD_TESTING`, activated the allowlist and `source-interaction-qt-free` isolation row, added reverse include (private source and exported public header) and reverse link guard fixture evidence plus a live boundary consumer, updated the test roster/boundary documentation and recorded the L1 handoff evidence for L2. Review patches removed the tautological test assertion, strengthened policy assertions and negative fixtures, corrected docs/scope wording and deferred one pre-existing GUI-guide count. Integration/owner acceptance and separate-reviewer confirmation remain owed operator actions; no ticket was marked done.

Files changed:
- `src/source-interaction/CMakeLists.txt`, `src/source-interaction/include/chaos/source_interaction/boundary.h`, `src/source-interaction/internal/boundary.cpp` — pure target, minimal public namespace boundary and private compilation unit.
- `CMakeLists.txt`, `tests/source-interaction/CMakeLists.txt`, `tests/source-interaction/source-interaction-test.cpp` — root/module test registration and independent module test.
- `tests/architecture/allowlist.json`, `tests/architecture/isolation-matrix.json`, `tests/architecture/test_guards.py`, `tests/architecture/fixtures/current/source_interaction_boundary_reader.cpp`, `tests/architecture/scopes/1-1-establish-an-independent-model-boundary.json` — active policy/isolation row, guard fixtures, live reader and trusted scope.
- `tests/source-interaction/TESTING.md`, `TESTING.md`, `AGENTS.md`, `tests/architecture/inventory.md` — active suite/commands, roster counts, boundary rules and L1 receipt/pending status.
- `_bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/tickets/epic-source-interaction-boundary/tickets/story-establish-an-independent-model-boundary-result.md` — plan, implementation notes, review triage, verification and L2 handoff/operator actions.

Review findings breakdown: 21 findings — high 0, medium 4, low 10, false 7, maybe-false 0. Patched entries: test boundary contract/comment fixes, roster/guide command corrections, stronger live policy assertions, exported-public-header reverse-include fixture, explicit pending scope wording and operator_actions/awaiting-operator tracking (one medium pending-governance entry plus low patch entries). Deferred: 1 low pre-existing `tests/gui/TESTING.md` stale "ten Qt-free suites" count (GUI-owned, outside L1 scope). Rejected: 7 false findings refuted (unfinished review-stage plan sections, template id/ref distinctions, namespace-only boundary/minimal reading, existing reverse-edge guard rules, indirect INV-2 proof) plus 1 low cosmetic fixture-helper duplication finding. Follow-up review recommendation: false — no high finding was patched and only one grouped medium pending-governance entry was patched; no unverified code risk remains beyond the recorded operator acceptance and pre-existing GUI guide deferral.

Verification performed: full desktop gate 14/14 (675.17 s) at `fb562c1`; Qt-free core gate 12/12; iteration selector 12/12; `source-interaction-qt-free` product-only clean + 1 suite; `run-local-verification.sh` 128/128 fixtures + trusted scope; clean-candidate `run-integration-check.sh` `INTEGRATION CHECK PASSED` (simulation 7, interaction 3, source-interaction 1, gui-without-tools 2 suites; tools planned skip). Protected Simulation/Interaction/GUI sources and `src/config.toml` unchanged.

Residual risks: Integration/owner decision and acceptance of the new shared public boundary, root registration and policy/docs are pending (operator actions); separate reviewer confirmation is pending; pre-existing `tests/gui/TESTING.md` roster count is deferred to the GUI owner. The boundary intentionally has no model, law, payload or runtime behavior to test yet.

Operator actions:
- Record the Integration decision approving the L1 shared root CMake registration, new public boundary and allowlist/isolation-matrix/central-documentation updates.
- Record the program owner acceptance of the L1 target revision fb562c115d07955d0cc27f81b406117d43ad18e9 and its isolation evidence for the L2 handoff.
- Confirm the separate reviewer inspection of the isolated build and reverse-dependency negative proof before accepting the L1 handoff.

## Operator Confirmation

Confirmed 2026-12-30: the external actions this story owed were carried out.

- Record the Integration decision approving the L1 shared root CMake registration, new public boundary and allowlist/isolation-matrix/central-documentation updates.
- Record the program owner acceptance of the L1 target revision fb562c115d07955d0cc27f81b406117d43ad18e9 and its isolation evidence for the L2 handoff.
- Confirm the separate reviewer inspection of the isolated build and reverse-dependency negative proof before accepting the L1 handoff.

_Appended by the bmad-loop orchestrator (`bmad-loop confirm`, #335): a human confirmed these external actions out of band, and the story was advanced from `awaiting-operator` to `done`._
