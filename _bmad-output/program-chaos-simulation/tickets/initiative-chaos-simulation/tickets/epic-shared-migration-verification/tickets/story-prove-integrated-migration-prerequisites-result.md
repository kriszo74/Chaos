---
title: 'Prove integrated migration prerequisites'
type: feature
ticket: '3'
created: '2026-12-29'
status: done
baseline_revision: 'bdc7e222b0335d5ada1da6da359c604e1b623d8b'
route: full
route_source: auto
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
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-05, REQ-06, INV-1, INV-2, INV-3, INV-4, INV-5

**Problem:** The accepted P1–P3 candidate must be proved together on one recorded revision: named test-only consumers must be isolated without losing assertions or selectors, product targets must build without tests, and the guards, isolation matrix and complete desktop gate must all pass before T1, G1 or L1 can later release. No P4 proof record or trusted 13.3 scope exists yet.

**Approach:** Harden the guard so test-only exceptions can match only test consumers and add fixtures proving they grant no production access, add the trusted 13.3 scope record, then run the production-only, Qt-free, desktop, focused-selector, guard and isolation-matrix gates on one clean candidate revision. Record the date, full revision, P3 receipt and results in the result and integration inventory, demonstrate the blocking failure cases, and leave T1/G1/L1 entry and story gates blocked until 13.4 is accepted.

## Boundaries & Constraints

**Always:** Preserve INV-1–5 and all production behavior; keep every named test selector and fixture; keep test-only access confined to test sources/targets and reject unapproved, expired, unused or production-matching exceptions; record full canonical revisions; T1, G1 and L1 entry and story gates remain blocked until both P4 and 13.4 are accepted.

**Never:** Do not switch the desktop writer, implement Tools or L1, change `src/config.toml`, alter production behavior, edit any ticket/story file, mark ticket 13.3 done, or clear the 13.4-dependent gates; leave later-ticket work to 13.4/program owner.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-05 | TEST_CONSUMERS | Named test-only exceptions and production violation with matching test-only exception | Live exceptions identify only test consumers; guard fixture does not suppress the production violation and reports the exception unused | Non-zero fixture result; production access stays denied |
| REQ-05 | PRODUCTION_BUILD | Fresh configure with `BUILD_TESTING=OFF` | Product targets build; no test programs, probe or CTest registrations exist | Any test artifact or registration fails the gate |
| REQ-05 | INTEGRATED_GATES | Clean recorded revision | Local verification, isolation matrix, Qt-free core, complete desktop gate and named focused selectors pass on the same revision | Any failed or missing suite/selector keeps starts blocked |
| REQ-05 | EVIDENCE | Passing P4 candidate | Date, full revision, P3 receipt link, checks and gate state recorded in result and inventory | Missing evidence leaves gates blocked |
| REQ-06 | FAILED_CHECK | Missing P3 receipt or failing guard/scope/isolation check | Required command exits non-zero and T1/G1/L1 entry and story gates remain blocked | Block clearance |
| REQ-06 | UNAVAILABLE_CHECK | Simulated unavailable required gate in isolated candidate | Integration sequence fails and gates remain blocked | Block clearance |
| REQ-06 | UNAPPROVED_EXCEPTION | Unapproved/expired/unused or production-matching exception fixture | Guard exits non-zero and gates remain blocked | Block clearance |
| INV-1..5 | BEHAVIOR | Full desktop and Qt-free gates | Existing view, motion, delay, held endpoint and control checks pass unchanged | Any regression fails the gate |

</intent-contract>

## Code Map

- `tests/architecture/guard.py` -- exception application and violation helpers; enforce test-only exceptions only on test consumers and keep production violations reported.
- `tests/architecture/test_guards.py` -- fixture runner; add production-matching test-exception rejection fixture and live test-consumer isolation check; keep existing fixture count updated.
- `tests/architecture/allowlist.json` -- current policy; no permission broadening; inspect test-only exceptions and named selectors.
- `tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json` -- new trusted scope from baseline `bdc7e222b0335d5ada1da6da359c604e1b623d8b` for `tests/architecture/**` and this result.
- `tests/architecture/{isolation-matrix.json,isolation_matrix.py,run-local-verification.sh,run-integration-check.sh,run-isolation-matrix.sh}` -- run production-only and integrated matrix checks.
- `tests/architecture/inventory.md` -- record the P4 proof, exception isolation rule, checked gates and failure simulations.
- `src/space-view-test.cpp`, `tests/interaction/input-test.cpp`, `tests/interaction/session-test.cpp`, `tests/simulation/fixtures.h` -- named test consumers, selectors and shared fixture to verify unchanged.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-prove-integrated-migration-prerequisites-result.md` -- plan, review triage, verification and P4 receipt.
- `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t1-headless/tickets/story-run-one-explicit-headless-case.md` and entry; GUI G1 and Source Interaction L1 entry/story files -- read-only gate inspection; never edit.

## Tasks & Acceptance

**Execution:**
- [x] `tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json` -- create trusted scope record -- REQ-05/REQ-06.
- [x] `tests/architecture/guard.py` -- restrict exception kinds to matching consumer kind and add test-consumer classification -- REQ-05/REQ-06.
- [x] `tests/architecture/test_guards.py` -- add production-matching test-exception rejection fixture and live test-only consumer/selector isolation coverage -- REQ-05/REQ-06.
- [x] Run and record P4 checks on one clean recorded revision: production-only desktop build, Qt-free core, complete desktop gate (both DPRs and required CTest names), focused named selectors, local verification, integration/isolation matrix and guard fixtures -- REQ-05/REQ-06/INV-1..5.
- [x] Simulate failing guard/unapproved exception and unavailable required gate in isolated candidates; inspect T1/G1/L1 entry and story gates remain blocked -- REQ-06.
- [x] `tests/architecture/inventory.md` -- record P4 proof, date/revision, P3 receipt, commands/results and failure simulations -- REQ-05/REQ-06.
- [x] This result file -- record verification evidence, review triage, P4 receipt and Auto Run Result -- REQ-05/REQ-06.

**Acceptance Criteria:**
- REQ-05: WHEN named test-only consumers are inspected, the system shall keep their exceptions confined to test sources/targets and preserve their named selectors and assertions.
- REQ-05: WHEN a fresh production build runs with `BUILD_TESTING=OFF`, the enabled product targets shall build with no test programs, probe or test registrations.
- REQ-05: WHEN the integrated candidate is verified, local guards, scope guard, isolation matrix, Qt-free core and complete desktop gate shall pass on the same recorded revision with both DPR suites.
- REQ-05: WHEN the P4 evidence is inspected, it shall name the date, full revision, P3 receipt and passing checks before any T1/G1/L1 gate clearance.
- REQ-06: WHEN a required check fails, an exception is unapproved or a required gate is unavailable, the system shall keep T1, G1 and L1 starts blocked.
- INV-1..5: WHEN the full gates run, existing view, moving source, distance-as-delay, held endpoint and viewer-control checks shall pass unchanged.

## Implementation Notes

### P4 implementation (2026-12-29)

- Hardened `tests/architecture/guard.py`: `test-only-exception` entries now match only violations whose target is a declared test target or whose source is a test source (`tests/**` or a module `test_source_paths` match), and `temporary-production-exception` entries match only production consumers. A source shared by production and probe targets keeps production classification.
- Added guard fixtures in `tests/architecture/test_guards.py`: positive named test-consumer suppression, negative production-matching test exception and test-matching production exception, and a live check that every test-only exception names only test targets/sources, cannot match a production event, and that named desktop/interaction selectors and shared fixture markers remain present (117 fixtures).
- Created trusted scope `tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json` from baseline `bdc7e222b0335d5ada1da6da359c604e1b623d8b` (allowed paths: `tests/architecture/**` and this result).
- Recorded the P4 proof in `tests/architecture/inventory.md` at candidate `7ef5bfbbff279561e2e30dd666bde76584bdb569`: local verification (117/117), fresh Qt-free core 10/10, fresh production-only desktop `BUILD_TESTING=OFF` build with 0 tests, complete desktop gate 12/12 with both DPRs, focused named selectors at both DPRs, integration check (isolation rows simulation 6, interaction 3, GUI 2; planned rows skipped), and isolated failure simulations (test exception on production, unapproved exception, unavailable Qt gate). T1, G1 and L1 entry/story Unknown gates remain blocked by the combined P4+13.4 condition.
- Separate record-only commit `b46a43a3dd7fbd711c8ab3e000e6e9a60eecb12e` holds the inventory receipt; review patches followed in `6902d07f0fff5793ea89ff1a8f91fec3ef05faa6` and `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99` (122 fixtures).
- Review-patched final candidate `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99`: legacy `consumer_target` fallback fixed so untargeted test sources do not become production consumers; mandatory allowlist on `exception_matches`; test-only exceptions must name a test source/target in validation; independent live oracle and non-vacuous production events; shared-source, untargeted-test-source and undeclared-target fixtures; strengthened selector/fixture assertion consumption checks; full P3 receipt path and unchanged-ticket scope evidence in inventory. Verification performed listed below.

### Follow-up review fixes (2026-12-29)

- Normalized test source paths in `is_test_source_path` with `norm_rel` and rejected absolute or escaping paths; added undeclared-target, traversal-source and mandatory-allowlist-argument fixtures.
- Added a declared test target to the shared-source fixture so the source belongs to both production and test targets; the independent live oracle now derives glob matching from the documented `*`/`**` spec rather than `fnmatch`; the live selector check strips C++ comments and strings before matching.
- Reconciled the policy schema paragraph in `tests/architecture/inventory.md`, recorded concrete T1/G1/L1 gate inspection paths/fields/values and command, replaced abbreviated revision strings with full canonical IDs, parameterized machine-specific build paths, mapped failing-check coverage and updated the failure-simulation evidence.

## Plan Change Log

## Review Triage Log

### 2026-12-29 — Review pass
- verdicts: 27 findings — high 0, medium 7, low 11, false 9, maybe-false 0
- findings:
  - `[low]` `[patch]` (blind-hunter) P3 receipt missing full path/revision — inventory now records the full result path and full `8f5b9dc68fca9abb61664e6e164e6b230af167bf` revision; result records the receipt link and candidate.
  - `[low]` `[patch]` (blind-hunter) result Verification listed only expected outputs — added concrete date/revision/command/result evidence below and to the Auto Run Result/inventory.
  - `[false]` `[reject]` (blind-hunter) unchecked checkboxes/triage empty/missing Auto Run Result — those are review-phase plan state filled by the workflow Finalize step; no code defect.
  - `[medium]` `[patch]` (blind-hunter) live production event fixed unrelated source/provider and only first match entry — live test now uses independent test-path predicate, preserves matching keys while forcing production consumer kind, and iterates every rule/destination/symbol combination; mandatory allowlist removes bypass.
  - `[medium]` `[patch]` (blind-hunter) `test_real_test_exceptions_are_specific` changed target and source, making production event vacuous — now keeps matching source/provider/destination/symbol and changes only target; added undeclared-target classification coverage.
  - `[low]` `[patch]` (blind-hunter) no regression fixture for shared-source `consumer_target` and source-based test exceptions — added shared production/test source rejection fixture, untargeted test-source positive fixture and undeclared-target classification test.
  - `[low]` `[patch]` (blind-hunter) `consumer_target` comment/condition mismatch for test sources in production targets — comment and behavior now keep shared production sources production; untargeted test sources return no production fallback; fixtures pin both.
  - `[medium]` `[patch]` (blind-hunter) optional allowlist on `exception_matches` could bypass kind enforcement — allowlist is now required and all callers pass it.
  - `[low]` `[patch]` (blind-hunter) schema allowed operation-only or production-target test exceptions — `_required_exception_fields` now requires named test source/target and validates test membership; fixtures reject operation-only, production-target and non-test-source exceptions.
  - `[low]` `[patch]` (blind-hunter) fixture mutations overwrote test target lists and duplicated setup — test target updates now append; shared setup remains test-only and harmless.
  - `[low]` `[patch]` (blind-hunter) live selector/fixture check only matched names/strings — now checks selector bodies contain assertion macros, main invokes named input/session checks, and fixture markers are consumed by the relevant test sources; focused selectors and full desktop suites also ran.
  - `[low]` `[patch]` (blind-hunter) unchanged-files diff omitted ticket/plan paths — inventory now records the `_bmad-output` diff and explains the trusted scope check rejects any ticket/plan path change.
  - `[false]` `[reject]` (blind-hunter) intent-contract lacks temporary-production-exception on test consumer/shared-source rows — intent-contract is workflow read-only; implementation and tests cover both behaviors and no code deviation exists.
  - `[low]` `[patch]` (edge-case-hunter) shared production/test source comment/condition mismatch — aligned comment and production-first classification; shared-source fixture covers rejection.
  - `[medium]` `[patch]` (edge-case-hunter) two-argument `exception_matches` skipped kind check — allowlist parameter is now mandatory.
  - `[low]` `[patch]` (edge-case-hunter) untargeted test source fell back to production primary target — `consumer_target`/`violation_target` now keep untargeted test sources test-classified; positive untargeted fixture and unit classification cover it.
  - `[medium]` `[patch]` (verification-gap) undeclared-target classification branches untested — added unit coverage for production/test sources with undeclared/empty targets plus shared-source fixtures.
  - `[medium]` `[patch]` (verification-gap) production-target precedence over test-source paths untested and production events vacuous — added shared-source fixture and fixed production events to vary only consumer kind.
  - `[low]` `[patch]` (verification-gap) selector/fixture preservation asserted only by source-text names — strengthened body/main/consumer assertions and recorded focused selector + full desktop runs; static guard remains a structural check, behavior is proved by the executed suites.
  - `[false]` `[reject]` (intent-alignment) assertion preservation behavioral surface untested by diff tests — test consumer sources are unchanged from baseline, full desktop/Qt-free suites and both-DPR focused selectors passed; the added guard check is supplementary.
  - `[false]` `[reject]` (intent-alignment) live policy behavior only synthetic fixtures — `test_live_repo` exercises live graph/header guards with live exceptions; live isolation test now uses an independent oracle and all live exceptions were validated.
  - `[false]` `[reject]` (intent-alignment) build/desktop/matrix surfaces are prose not code — P4 is a proof-and-receipt story; the required surfaces were executed on one clean revision and recorded; no production/build surface is missing.
  - `[false]` `[reject]` (intent-alignment) REQ-06 blocked-start condition is narrative only — ticket files are intentionally read-only and remain blocked; unapproved/expired/kind-mismatched exception fixtures exit non-zero and unavailable-gate simulation exited non-zero.
  - `[false]` `[reject]` (intent-alignment) evidence free text and unchecked plan — Finalize writes the structured result and checks; candidate/P3 revisions are now full canonical IDs in inventory and result.
  - `[false]` `[reject]` (intent-alignment) INV-1..5 rely on untouched sources — measurement is the full unchanged desktop/Qt-free gate, which passed; no runtime behavior change is intended.
  - `[false]` `[reject]` (intent-alignment) classification-surface asymmetry — schema rejects duplicate targets across production/test lists, so the overlap branch is unreachable; shared sources consistently resolve production.
  - `[medium]` `[patch]` (repo-rules) live oracle reused guard predicates and production event mismatch made assertion vacuous — independent `fnmatch` test-source predicate and kind-only production events now used; shared-source production precedence covered by fixture.

### 2026-12-29 — Review pass
- verdicts: 25 findings — high 0, medium 1, low 16, false 8, maybe-false 0
- findings:
  - `[low]` `[patch]` (blind-hunter) inventory documented old test-only exception schema instead of mandatory named test source/target — updated the Policy schema paragraph to state the source/target requirement, path normalization and consumer-kind matching rules.
  - `[low]` `[patch]` (blind-hunter) shared-source fixture never added its test source to a test target — fixture now appends a declared `gui-test` target compiling the same source alongside production `chaos` and still expects the unsuppressed `forbidden-direct-include` plus `unused-exception`.
  - `[medium]` `[patch]` (blind-hunter) failure-simulation evidence was stale for the final candidate — rerun the simulation on the current candidate, recorded the actual output (`unapproved-exception` replaces the earlier `unused-exception`) in inventory and result, and kept the non-zero blocking evidence.
  - `[false]` `[reject]` (blind-hunter) operation-only/production-target/non-test-source fixtures omit unsuppressed violation assertions — `expect_reject` requires non-zero exit and the expected `unapproved-exception` id; if validation regresses to accept and matching also suppresses, those outputs vanish and the fixture fails, so production access is not falsely proven denied.
  - `[low]` `[patch]` (blind-hunter) result file omitted the P3 receipt path and revision — added the full P3 result path and `8f5b9dc68fca9abb61664e6e164e6b230af167bf` to result verification evidence.
  - `[low]` `[patch]` (blind-hunter) Design Notes claimed one candidate revision while inventory/result recorded two — Design Notes now names the initial `7ef5bfbbff279561e2e30dd666bde76584b569` and final review-patched `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99` candidates and identifies the latest fully verified candidate as authoritative.
  - `[low]` `[patch]` (blind-hunter) integration receipts used abbreviated `40f3a1f` — replaced with full `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99` in inventory and result.
  - `[low]` `[patch]` (blind-hunter) T1/G1/L1 gate inspection was not auditable — recorded exact entry `tickets.toml` paths, `unknown` values, story paths/line numbers and grep inspection commands in inventory and summarized in result.
  - `[low]` `[patch]` (blind-hunter) REQ-06 FAILED_CHECK lacked explicit simulation mapping — mapped failing guard/scope/isolation checks to existing fixtures and integration unavailable-gate simulation and documented the missing-P3 receipt as a read-only gate precondition.
  - `[low]` `[patch]` (blind-hunter) live selector check could match commented-out assertions and did not verify desktop slot registration — test now strips C++ comments and strings with a digit-separator-aware helper; focused-selector execution at both DPRs is recorded in verification evidence.
  - `[low]` `[patch]` (blind-hunter) receipts embedded machine-specific absolute paths — replaced with clearly parameterized `<repo>` and `<temp>` build paths in inventory and result.
  - `[low]` `[patch]` (blind-hunter) `is_test_source_path` trusted any `tests/` prefix without normalization — normalized with `norm_rel` and rejected absolute or escaping paths; added a `tests/../src/gui/main.cpp` rejection fixture.
  - `[low]` `[patch]` (blind-hunter) independent oracle used `fnmatch` where `*` crosses `/` — rewrote the oracle from the documented glob spec with `*` not crossing `/` and `**` crossing directories.
  - `[false]` `[reject]` (edge-case-hunter) untargeted test source exception rejected when naming the emitted path as target — the quoted `declared_test_target_sources` condition does not exist; schema validates `target` against declared test targets, untargeted test sources are covered by the positive source-based `mut_untargeted_test_source_exception` fixture, and design defines target exceptions as declared test targets.
  - `[false]` `[reject]` (edge-case-hunter) source-scoped exception for a src file owned by a test target rejected as non-test — policy defines test sources as `tests/**` or explicit module `test_source_paths` (the repository declares `src/space-view-test.cpp` there), target-scoped exceptions cover test targets, and the quoted snippet does not exist.
  - `[low]` `[patch]` (verification-gap) undeclared-target test-only exception schema rejection unverified — added `mut_test_exception_undeclared_target` expecting `unapproved-exception` for `ghost-test`.
  - `[low]` `[patch]` (verification-gap) mandatory `allowlist` argument on `exception_matches` not pinned — added `test_exception_matches_requires_allowlist` asserting the two-argument call raises `TypeError`.
  - `[low]` `[patch]` (verification-gap) live selector/fixture check accepted commented-out assertions and calls — strip C++ comments and strings before regex/substring checks; same patch as the blind-hunter row above.
  - `[false]` `[reject]` (intent-alignment) live events are self-referential and independent oracle only covers source testness — `test_live_repo` runs the live guard with live allowlist exceptions so real violation matching is exercised; constructed events verify kind gating and the oracle independently checks source testness; no defect.
  - `[false]` `[reject]` (intent-alignment) build/CMake/registration surfaces are only prose — carried from prior review row: proof-and-receipt story; the production-only build, Qt-free core and desktop gates were executed on a clean recorded revision and no build surface changed.
  - `[false]` `[reject]` (intent-alignment) integrated gates and revision binding are prose only — carried from prior proof-and-receipt row: verification ran on the clean recorded candidate and the trusted scope guard binds the allowed change set; no executable receipt-binding artifact is required by intent, and the authoritative candidate is clarified above.
  - `[false]` `[reject]` (intent-alignment) selector/assertion/INV-1..5 proof is static source regex over a subset — carried from prior assertion-preservation row: test consumer sources are unchanged from baseline, full desktop/Qt-free suites and both-DPR focused selectors ran, and the static guard check is supplementary.
  - `[false]` `[reject]` (intent-alignment) REQ-06 blocked gate state is narrative only — carried from prior REQ-06 row: ticket files are intentionally read-only and remain blocked; negative exception fixtures exit non-zero and the unavailable-gate integration simulation exits non-zero.
  - `[low]` `[patch]` (intent-alignment) documented guard contract in inventory still described the old schema — updated the Policy schema paragraph together with the blind-hunter row above.
  - `[low]` `[patch]` (repo-rules) independent oracle repeated production helper logic and used diverging `fnmatch` semantics — rewrote it as a spec-derived normalized-path and glob-predicate oracle without calling guard helpers; covered by the same fix as the blind-hunter oracle row.

## Design Notes

- Test-only exceptions are accepted only for violations whose target is a declared test target or whose source is a test source (`tests/**` or a module `test_source_paths` match); production exceptions likewise match only production consumers. Live exceptions remain unchanged because they already name only test consumers.
- The P4 proof uses the existing tracked scripts and records the first proof candidate `7ef5bfbbff279561e2e30dd666bde76584bdb569` and, after review hardening, the final review-patched candidate `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99`; the latest fully verified candidate recorded in the result and inventory is authoritative. The record-only receipt commit does not rerun the full desktop or integration gates.
- T1/G1/L1 remain blocked by their combined P4+13.4 Unknown gates; this story records the P4 portion only and never edits ticket files.

## Verification

**Commands:**
- `python3 tests/architecture/test_guards.py --root .` -- expected: all fixtures pass including production-matching test-exception rejection and live isolation checks.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json` -- expected: `LOCAL VERIFICATION PASSED` after candidate commit.
- `tests/architecture/run-integration-check.sh tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json` -- expected: `INTEGRATION CHECK PASSED` on clean candidate.
- Fresh Qt-free core gate -- expected: 10/10 suites pass.
- `./src/compile.sh && cmake --build build/space-view --parallel 3` and `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` -- expected: 12/12 suites pass including both DPRs.
- Fresh desktop `BUILD_TESTING=OFF` configure/build and `ctest -N` -- expected: product targets build, no tests registered/artifacts.
- Focused `space-view-test` named selectors at default and DPR 2 -- expected: each named selector passes.
- Isolated failure simulations (failing/unapproved guard, unavailable gate) -- expected: non-zero exit and gates remain blocked.

### Verification performed (final review-patched candidate `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99`, 2026-12-29)

- `tests/architecture/run-local-verification.sh tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json`: `LOCAL VERIFICATION PASSED` (122/122 fixtures, trusted P4 scope).
- Fresh Qt-free core gate (`-DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): 10/10 suites passed in 52.38 s.
- Fresh production-only desktop configure/build (`-DCHAOS_BUILD_GUI=ON -DBUILD_TESTING=OFF` in `<temp>/chaos-p4-desktop-off`): `chaos`, `libspace-view.a`, `libchaos-simulation.a` and `libchaos-interaction.a` built; `ctest -N` reported `Total Tests: 0`, no `space-view-test` or `chaos-session-probe` artifact.
- `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, `ctest --test-dir build/space-view -N`: 12 required suites listed; focused `geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity` and `cameraEngineParity` each reported `3 passed, 0 failed` at default DPR and at `QT_SCALE_FACTOR=2`.
- Complete desktop gate (`CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure`): 12/12 passed in 510.21 s with both offscreen DPR suites and no skips.
- Clean detached worktree integration check at `40f3a1f1ad6e0d9188d8662c9040ea4124d3ad99` with repository Qt prefix (`CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64 tests/architecture/run-integration-check.sh tests/architecture/scopes/13-3-prove-integrated-migration-prerequisites.json`): `INTEGRATION CHECK PASSED`; isolation rows `simulation-qt-free` (6 suites), `interaction-qt-free` (3 suites), `gui-without-tools` (2 suites); planned `tools-qt-free` and `source-interaction-qt-free` skipped.
- P3 receipt: `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/tickets/story-publish-the-isolated-session-facade-result.md` (final candidate `8f5b9dc68fca9abb61664e6e164e6b230af167bf`).
- Failure simulations recorded in inventory: at the initial candidate a test-only exception on production target exited 1 with unsuppressed violation and `unused-exception`; after schema hardening the follow-up candidate rerun exits 1 with `unapproved-exception` for non-test target `space-view` plus the unsuppressed `forbidden-direct-link`; blanked `approved_by` exits 1 with `unapproved-exception`; unavailable Qt gate in detached candidate exits 1 at `gui-without-tools`.
- Failure-case coverage: failing guard fixtures (`expect_reject` cases), scope fixtures (`test_scope_*`), isolation-matrix fixtures and the unavailable-Qt-gate integration run cover failing guard/scope/isolation checks; a missing P3 receipt is a program-owner gate precondition enforced by the recorded P3 receipt and blocked T1/G1/L1 gate records rather than a repository command.
- Read-only T1/G1/L1 gate inspection (2026-12-29): entry `tickets.toml` `unknown` fields and story `Unknown:` gates inspected with `grep -n`; all remain blocked by the combined P4+13.4 condition (exact paths, values and commands recorded in `tests/architecture/inventory.md`).
- Protected-path check: production/test sources, `src/config.toml`, `TESTING.md`, `AGENTS.md` and ticket/plan files outside this result unchanged; trusted scope guard passed.

### Verification performed (follow-up review candidate `3a93230199ca7e90383969f7cef8b1b361f6b0c7`, 2026-12-29)

- Local verification in the clean detached candidate worktree and main worktree: `LOCAL VERIFICATION PASSED` (125/125 fixtures, trusted P4 scope).
- Fresh Qt-free core gate (`-DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` in `<temp>/chaos-p4-core-followup`): 10/10 suites passed in 53.50 s.
- Fresh production-only desktop configure/build (`-DCHAOS_BUILD_GUI=ON -DBUILD_TESTING=OFF` in `<temp>/chaos-p4-desktop-off-followup`): `chaos`, `libspace-view.a`, `libchaos-simulation.a` and `libchaos-interaction.a` built; `ctest -N` reported `Total Tests: 0` and no `space-view-test` or `chaos-session-probe` artifact was produced.
- `./src/compile.sh`, `cmake --build build/space-view --parallel 3`, `ctest --test-dir build/space-view -N`: 12 required suites listed; focused `geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity` and `cameraEngineParity` each reported `3 passed, 0 failed` at default DPR and at `QT_SCALE_FACTOR=2`.
- Complete desktop gate (`CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure`): 12/12 suites passed in 511.41 s (`space-view` 213.77 s, `space-view-dpr2` 244.01 s, `chaos-architecture-guards` 52.91 s), no skips.
- Clean detached worktree integration check at `3a93230199ca7e90383969f7cef8b1b361f6b0c7` with `CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64`: `INTEGRATION CHECK PASSED`; isolation rows `simulation-qt-free` (6 suites), `interaction-qt-free` (3 suites), `gui-without-tools` (2 suites); planned `tools-qt-free` and `source-interaction-qt-free` skipped.
- Failure simulations at `3a93230199ca7e90383969f7cef8b1b361f6b0c7`: changing `gui-simulation-bridge-link` to `test-only-exception` exited 1 with `unapproved-exception target=gui-simulation-bridge-link ... missing or empty: non-test target space-view` plus the unsuppressed `forbidden-direct-link target=space-view source=src/gui/CMakeLists.txt destination=chaos-simulation`; blanking its `approved_by` exited 1 with `unapproved-exception ... missing or empty: approved_by` plus the unsuppressed link; running the integration sequence in a detached candidate with `env -u CHAOS_QT_PREFIX` exited 1 at `gui-without-tools` (`BUILD_TESTING=OFF build failed`, `Isolation matrix FAILED`).
- P3 receipt: `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/tickets/story-publish-the-isolated-session-facade-result.md` (final candidate `8f5b9dc68fca9abb61664e6e164e6b230af167bf`).
- T1/G1/L1 entry `unknown` fields and story `Unknown` gates re-inspected on 2026-12-29 and remained blocked by the combined P4+13.4 condition; exact paths, values and commands are recorded in `tests/architecture/inventory.md`.
- Protected-path check: production/test sources, `src/config.toml`, `TESTING.md`, `AGENTS.md` and ticket/plan files outside this result unchanged; trusted scope guard passed.

## Auto Run Result

Status: built

Summary of implemented change: Follow-up thorough-review pass on the P4 integration proof and guard at candidate `3a93230199ca7e90383969f7cef8b1b361f6b0c7` (base `bdc7e222b0335d5ada1da6da359c604e1b623d8b`). The pass applied the review hardening: normalized test-source paths and rejected traversals, added undeclared-target, traversal-source and mandatory-allowlist fixtures (125 total), made the shared-source fixture compile into a declared test target, replaced the independent oracle's `fnmatch` semantics with spec globs, stripped C++ comments and strings in the live selector check, and corrected inventory/result evidence paths, schema documentation, canonical revisions, gate inspection details and failure simulations. All required verification passed at the candidate; ticket 13.3 status remains orchestrator-owned and T1/G1/L1 gates remain blocked pending P4 acceptance and 13.4.

Files changed:
- `tests/architecture/guard.py` — normalized test source paths and rejected absolute/escaping paths in `is_test_source_path`.
- `tests/architecture/test_guards.py` — added traversal, undeclared-target and allowlist-arity checks; shared-source test-target fixture; spec-derived oracle; comment/string stripping in live checks (125 fixtures).
- `tests/architecture/inventory.md` — updated schema contract, gate inspection, canonical revisions, parameterized paths, failure-case mapping and follow-up candidate verification record.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-prove-integrated-migration-prerequisites-result.md` — follow-up review triage, implementation notes, verification evidence and Auto Run Result.

Review findings breakdown: 25 findings — high 0, medium 1, low 16, false 8, maybe-false 0. Patched 17 entries (1 medium, 16 low) across the four files; 0 deferred; rejected 8 false findings (one fixture-coverage refutation, two edge-case hypothesis refutations, and five proof-and-receipt/intent evidence readings, four of them carried from the prior review pass). Follow-up review recommendation: false — this follow-up pass patched no high findings and the review themes are addressed in the candidate.

Verification performed: at candidate `3a93230199ca7e90383969f7cef8b1b361f6b0c7`, `run-local-verification.sh` passed (125/125 fixtures, trusted P4 scope); fresh Qt-free core gate 10/10 (53.50 s); fresh production-only desktop build `BUILD_TESTING=OFF` built product targets with 0 tests and no test artifacts; desktop configure/build and `ctest -N` listed 12 suites; four focused selectors passed 3/3 at default DPR and DPR 2; complete desktop gate 12/12 (511.41 s, no skips); clean detached worktree integration check passed (isolation rows simulation 6, interaction 3, GUI 2; planned rows skipped); failure simulations exercised test-only exception on production (`unapproved-exception` plus unsuppressed forbidden link), blank approval (`unapproved-exception`) and unavailable Qt gate (exit 1 at `gui-without-tools`); T1/G1/L1 gates re-inspected blocked; protected paths unchanged.

Residual risks: T1, G1 and L1 stay blocked until the 13.4 test-documentation split is accepted and the program owner clears the combined gates; the historical P2 scope `allowed_paths` breadth (DW-7) and stale architecture spine/migration plan baseline notes remain open deferred items outside this story.

