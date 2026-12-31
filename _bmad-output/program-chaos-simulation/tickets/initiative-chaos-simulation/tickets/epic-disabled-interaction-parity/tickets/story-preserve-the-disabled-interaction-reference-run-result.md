---
title: 'Preserve the disabled-interaction reference run'
type: feature
ticket: '1'
created: '2026-12-31'
status: done
baseline_revision: '55523d5fa972a3d51df0ce5ed48e6b8a92d5ddfe'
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
  - TESTING.md
  - tests/simulation/TESTING.md
  - tests/architecture/inventory.md
warnings: [oversized]
deferred: []
operator_actions:
  - 'Record the Integration decision approving the L2 shared isolation-matrix dependency-closure and architecture guard-fixture updates in candidate c9a8bf054b4fdd6af7ed67bc407867d3eca54919.'
  - 'Confirm the separate reviewer audit of the independent S4 parity matrix and I2 revision evidence before joint migration acceptance.'
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, INV-2, INV-3, INV-4

**Problem:** The accepted L1 Source Interaction boundary is a Qt-free leaf, but Simulation does not yet consume it privately or carry explicit disabled-interaction parity evidence; joint migration acceptance still needs proof that the reference run and I2 replay never evaluate a source-interaction model.

**Approach:** Activate Simulation's private dependency on `chaos-source-interaction` without exposing it to consumers, document and keep the disabled-interaction reference path free of model evaluation, add the I2 replay revision-offset check to the Simulation state suite, and record the full S4 matrix, I2 replay and rollback-rehearsal evidence for joint acceptance.

## Boundaries & Constraints

**Always:** INV-2: source starts at origin and advances along +x at AV times simulation time; INV-3: wave radius is elapsed distance from emission time; INV-4: the run holds at t = 10 (frame 600) until Stop or restart. Preserve phases, frames, revisions, source, ordered waves and roles against the independent S4 fixtures and the I2 `SetAv(0.5)` revision offset. Keep the Source Interaction dependency private to `chaos-simulation` and keep the reference calculation the default. Record zero unexplained differences before joint acceptance.

**Never:** Do not add a scientific law, model, registry, plugin loader, payload, second writer or new public API; do not evaluate a model in view/paint/report code; do not alter `src/source-interaction/**`, `src/interaction/**`, `src/gui/**`, `src/config.toml`, existing test oracles/assertions, ticket files or other epics; do not weaken or drop any existing simulation, interaction, desktop or guard check; do not mark the ticket done.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|----|----------|--------------|---------------------------|----------------|
| REQ-01, REQ-02 | DISABLED_REFERENCE | S4 frames 0..600, AV {0,0.5,1,2,7.25}, N {1,2,5,10}, both flags, interactions disabled | No source-interaction model evaluation; phase, frame, revision, source, ordered waves and roles equal independent fixtures/formulas | Any unexplained difference fails the matrix and blocks acceptance |
| REQ-03 | I2_REPLAY | Startup AV 0, then `SetAv(0.5)` (+1 applied revision), Start, Advance 60, Advance 1, Pause, SetAv 1, SetResolution 5, Resume, Advance 539 | Revisions shifted by one; Paired source at 60/61; index 2 appears at 61 as Chosen; Held/600, sourceX 10, 50 emitted, 30 Chosen off and 25/25 on | Mismatch blocks joint acceptance; green single-source path stays recoverable |
| INV-2, INV-3 | GEOMETRY_MATRIX | Full S4 geometry and roles matrices, tolerance 1e-9 | `sourceX = AV * frame/60`; ordered waves with `radius = frame/60 - k/N`; no zero/negative radius | Fail on any order, count, center or radius divergence |
| INV-4 | HELD_LIFECYCLE | Reach frame 600, same-frame AV edit, Stop, new run | Hold t=10 with retained endpoint until exit; AV edit recomputes centers and keeps radii; Stop/new run retain AV and N | Invalid/rejected commands leave state and revision unchanged |
| REQ-04 | EVIDENCE | Accepted L1 handoff and final candidate | Record candidate revision, S4 matrix, I2 replay and rollback rehearsal results with zero unexplained differences | Missing evidence keeps joint acceptance closed |
| REQ-05 | ROLLBACK_REHEARSAL | Isolated checkout of candidate with injected parity mismatch | Mismatch is detected and blocks joint acceptance; restoring the green single-source path makes the gate pass | Do not disturb independent T1/G1 starts or the working tree |

</intent-contract>

## Code Map

- `src/simulation/CMakeLists.txt` -- add `target_link_libraries(chaos-simulation PRIVATE chaos-source-interaction)`; the allowlist already permits this private edge and `chaos-simulation` must keep exporting only `src/simulation/include` and `src/simulation/values/include`.
- `src/simulation/internal/simulation.cpp` -- privately include `chaos/source_interaction/boundary.h` and state in `snapshot()` that the accepted namespace-only boundary exposes no model, so the disabled-interaction path skips model evaluation and keeps the single-source geometry authoritative; no behavioral change.
- `src/simulation/internal/geometry.cpp`, `roles.cpp`, `internal/simulation.cpp` -- existing reference calculation and classification to preserve intact; do not add a model branch or writer.
- `tests/simulation/state-test.cpp` -- add the I2-style replay from startup AV 0 with the initial `SetAv(0.5)` revision offset (+1), checking every reference trace step, roles and the Held endpoint; existing `checkAcceptanceTrace()` stays unchanged.
- `tests/simulation/geometry-test.cpp`, `roles-test.cpp`, `snapshot-test.cpp` -- existing full S4 geometry, roles and snapshot matrices to run unchanged and record zero differences.
- `tests/simulation/TESTING.md` -- document L2 disabled-interaction coverage, focused commands and the structural no-model-evaluation inspection.
- `tests/architecture/isolation-matrix.json` -- add `source-interaction` to the staged `modules` dependency closure of every row that stages Simulation (`simulation-qt-free`, `interaction-qt-free`, `tools-qt-free`, `gui-without-tools`); keep the same suites.
- `tests/architecture/test_guards.py` -- stage `src/source-interaction` in the legal FrameView reader fixture project because `chaos-simulation` now declares that private dependency.
- `tests/architecture/scopes/15-1-preserve-the-disabled-interaction-reference-run.json` -- new trusted scope for Simulation source/tests/guide, shared isolation/guard closure updates, scope record and this result.
- `tests/interaction/session-test.cpp`, `tests/interaction/input-test.cpp`, `tests/tools/cli-test.cpp` -- read-only I2/session fixture consumers to run and record; do not edit.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-disabled-interaction-parity/tickets/story-preserve-the-disabled-interaction-reference-run-result.md` -- plan, implementation evidence, verification, rollback rehearsal and final result.

## Tasks & Acceptance

**Execution:**
- [x] `src/simulation/CMakeLists.txt` and `src/simulation/internal/simulation.cpp` -- link `chaos-source-interaction` privately, include its accepted boundary, and document that the disabled-interaction reference path performs no model evaluation -- REQ-01, REQ-02.
- [x] `tests/simulation/state-test.cpp` -- add the I2 replay with startup AV 0, initial `SetAv(0.5)` revision offset and held/restart checks against independent fixtures -- REQ-03, INV-4.
- [x] `tests/simulation/TESTING.md` -- document disabled-interaction parity coverage, verification commands and the no-model-evaluation inspection -- REQ-04.
- [x] `tests/architecture/isolation-matrix.json` and `tests/architecture/test_guards.py` -- stage the Source Interaction dependency in Simulation's isolation-row dependency closures and guard fixture project without changing suites -- REQ-01, REQ-02.
- [x] `tests/architecture/scopes/15-1-preserve-the-disabled-interaction-reference-run.json` -- create and commit the trusted task scope -- REQ-04.
- [x] Verification and result file -- run S4/I2/L2/desktop/Qt-free gates, rehearse rollback on an isolated checkout with an injected parity mismatch, and record the candidate revision and evidence in the result file -- REQ-04, REQ-05.

**Acceptance Criteria:**
- REQ-01: WHEN Simulation runs in the disabled-interaction reference path, the system shall skip source-interaction model evaluation while producing snapshots and classifications.
- REQ-02: WHEN the full S4 frame, AV, resolution and flag matrix runs with interactions disabled, Simulation shall preserve phases, frames, revisions, source, ordered waves and roles with zero unexplained differences from independent fixtures.
- REQ-03: WHEN the I2 replay starts from startup AV 0 and applies `SetAv(0.5)`, Simulation shall preserve the reference observations and the additional applied-mutation revision offset.
- REQ-04: WHEN the final candidate passes, the result shall record the full revision, S4 matrix and I2 replay evidence for joint acceptance.
- REQ-05: IF parity fails, THEN the owner shall detect it, keep joint acceptance closed and restore or retain the green single-source path.
- INV-2: WHEN simulation time advances, the source shall start at the origin and move along +x at AV times simulation time.
- INV-3: WHEN shells advance, each ordered wave radius shall represent elapsed propagation distance from its emission time.
- INV-4: WHEN the run reaches frame 600 and AV is edited, the run shall hold at t=10 and retain the endpoint until Stop or restart.

## Implementation Notes

### L2 implementation (2026-12-31)

- Baseline: `55523d5fa972a3d51df0ce5ed48e6b8a92d5ddfe`. Code commits: `6ae572f` (implementation), `6c01287` (isolation-row dependency closures), `c9a8bf0` (review documentation patch).
- `src/simulation/CMakeLists.txt` links `chaos-source-interaction` PRIVATE; `src/simulation/internal/simulation.cpp` privately includes `chaos/source_interaction/boundary.h` and documents that the accepted namespace-only boundary exposes no model, so `snapshot()` skips model evaluation and keeps `simulationGeometry` authoritative. No public API, model branch, payload or second writer was added.
- `tests/simulation/state-test.cpp` adds `checkI2ReplayWithRevisionOffset()`: startup AV 0, `SetAv(0.5)` (+1 revision), full `referenceTrace` replay, independent role-oracle and count checks under both complementary flags, Held endpoint, same-frame Held AV edit, Stop and new-run retention. Existing `checkAcceptanceTrace()` and S4 matrices are unchanged.
- Surprise during verification: making `chaos-simulation` link Source Interaction required staging `src/source-interaction` in every isolation row that stages Simulation (`simulation-qt-free`, `interaction-qt-free`, `tools-qt-free`, `gui-without-tools`) and in the `test_current_legal_reader` staged project in `tests/architecture/test_guards.py`; leaving them out fails the guard fixture and isolation builds. All four rows and the fixture now include the leaf, with no suite additions.
- `tests/simulation/TESTING.md` documents the L2 coverage, focused commands, isolation dependency closure and structural no-model-evaluation inspection commands hardened in `c9a8bf0` (archive/source checks fail on missing inputs and cover all Simulation sources).

### L2 evidence and rollback rehearsal (2026-12-31)

- Verification on code-equivalent final state (`6ae572f`/`6c01287`/`c9a8bf0`; last commit is documentation-only): Qt-free core gate 14/14 passed (90.06 s); desktop iteration selector 14/14 passed; `simulation-qt-free` isolation row passed product-only build clean and 7 suites; full desktop gate 16/16 passed at `6ae572f` in 615.97 s with both DPRs and no skips; clean-candidate integration check passed at `6c01287` in an isolated worktree (`INTEGRATION CHECK PASSED`; rows simulation 7, interaction 3, tools 2, source-interaction 1, gui-without-tools 2 suites); `run-local-verification.sh` passed with 128 guard fixtures and trusted scope.
- Independent S4 matrix evidence: `geometry-test`, `roles-test`, `state-test` and `snapshot-test` passed with zero unexplained differences; I2 replay evidence: unchanged `chaos-interaction-session` passed with the startup AV 0 `SetAv(0.5)` revision offset, complemented by the new Simulation-level replay check; unchanged `chaos-interaction-input`, `chaos-tools-cli` and `chaos-simulation-parameter-definitions-io` also passed.
- Structural no-model inspection: `libchaos-simulation.a` contains no `chaos::source_interaction` symbol; `libchaos-source-interaction.a` contains no defined callable model symbol; all `src/simulation` source mentions of `source_interaction` are the boundary include and disabled-path comment.
- Rollback rehearsal in a temporary detached worktree at `6c01287`: injecting `geometry.sourceX = av * time + 0.001;` and rebuilding made the S4 gate `ctest -R '^chaos-simulation(-roles|-state|-snapshot)?$'` fail 3/4 suites (`chaos-simulation`, `chaos-simulation-state`, `chaos-simulation-snapshot`), proving mismatch detection; reverting the mutation left `git diff --exit-code -- src/simulation/internal/geometry.cpp` clean and the same gate passed 4/4. Temporary worktrees were removed; no server or watcher remained.

## Plan Change Log

## Review Triage Log

### 2026-12-31 — Thorough review pass

- verdicts: 22 findings — high 0, medium 3, low 5, false 14, maybe-false 0
- findings:
  - `[false]` `[reject]` (blind-hunter) Result file still a plan with unchecked boxes, empty notes/triage/verification and no candidate/rollback transcript — rejected as review-stage state: finalization ticks tasks and records candidate `c9a8bf054b4fdd6af7ed67bc407867d3eca54919`, S4/I2 results and rollback rehearsal; no code defect.
  - `[medium]` `[patch]` (blind-hunter) Trusted scope `approved_by` is pending and human/Integration approval is not recorded — patched via shared pending-governance entry: scope states pending honestly, result carries `operator_actions` and `awaiting-operator`; no approval fabricated.
  - `[false]` `[reject]` (blind-hunter) Frontmatter claims review activity yet triage log empty and warnings/deferred unexplained — rejected: this is review-stage state; triage log is populated by this pass, `warnings: [oversized]` is the plan-size warning and `deferred: []` records no deferred findings.
  - `[false]` `[reject]` (blind-hunter) Three isolation rows changed but unverified because only `simulation-qt-free` is listed — refuted: plan verification includes `run-integration-check.sh`, which runs all active isolation rows and passed at `6c01287` (simulation 7, interaction 3, tools 2, source-interaction 1, gui-without-tools 2 suites).
  - `[low]` `[reject]` (blind-hunter) No automated guard enforces the no-model-evaluation claim; inspection commands can rot — current behavior has no model symbol/call and the accepted boundary/allowlist guard already constrain Simulation to the private leaf; an automated future-model guard is a separate broader policy change, not a direct correction to this diff.
  - `[low]` `[patch]` (blind-hunter) Documented `! nm ... | grep` inspection commands can false-green when archive or `nm` is missing and only inspect `simulation.cpp` — fixed in `c9a8bf0` with archive-existence and `nm` command checks plus whole-`src/simulation` symbol/source inspection.
  - `[low]` `[patch]` (blind-hunter) `tests/simulation/TESTING.md` says suites pass without "any other module" while staging `source-interaction` — fixed in `c9a8bf0` to state the row stages only the Source Interaction production dependency closure and no Interaction/Tools/GUI modules.
  - `[low]` `[reject]` (blind-hunter) New state-test enum mapping can mask future enum drift — current fixture/production enums contain only the mapped values, so no reachable bad outcome exists; a future enum addition is a separate code/test change and not a direct correction.
  - `[low]` `[reject]` (blind-hunter) Unknown fixture label continues with default `ApplyResult` producing cascade — an unknown label already fails via `EXPECT(false)`; cascading diagnostics are cosmetic and unlikely in normal use.
  - `[false]` `[reject]` (blind-hunter) Held AV edit never asserts edited `sourceX`, source phase or classification roles — refuted: `expectState`/`checkSnapshot` checks `sourceX = av * frame/60` (20.0 at frame 600) and source phase against the oracle; waves keep identical emissions/resolution/radii, so roles are unchanged from the already-checked held snapshot.
  - `[false]` `[reject]` (blind-hunter) Stop/new run never asserts zero waves and `sameSnapshot(held, heldCopy)` is self-comparison — refuted: `expectState` enforces wave count 0 at frame 0 for both snapshots; `sameSnapshot(held, heldCopy)` verifies the retained held snapshot still equals its pre-edit copy after edit/Stop/restart.
  - `[false]` `[reject]` (blind-hunter) I/O matrix claims (`Paired` at 60/61, index 2 at 61 Chosen) are not explicitly asserted — refuted: the `referenceTrace` Advance(1) fixture expects display-off `{3,0,0}` and the new test checks exact role counts and every ordered role against the independent oracle at each step.
  - `[false]` `[reject]` (edge-case-hunter) Result file only plans REQ-04/REQ-05 evidence and would let joint acceptance rely on unrecorded evidence — rejected as review-stage state: finalization records candidate revision, S4/I2 results and isolated rollback rehearsal; no code defect.
  - `[false]` `[reject]` (intent-alignment) REQ-01 runtime disabled mode not observable; diff implements structural absence (R1) not runtime branch (R2) — rejected: accepted L1 boundary declares only a namespace and architecture forbids a fictitious model/payload/gate; skipping evaluation is structurally not calling any model and keeping the single-source path authoritative.
  - `[false]` `[reject]` (intent-alignment) REQ-02 full S4 matrix not expanded by the diff — rejected: existing independent `geometry-test`, `roles-test`, `state-test` and `snapshot-test` full matrices own that evidence, are unchanged and passed; result records zero differences.
  - `[false]` `[reject]` (intent-alignment) REQ-03 Session surface not exercised; new test is Simulation-level instead — rejected: existing `chaos-interaction-session` already owns the full I2 virtual-time Session replay with `SetAv(0.5)` offset, is unchanged and passed; the new Simulation check complements it and result records both.
  - `[false]` `[reject]` (intent-alignment) Independent-oracle reading R5: new I2-style test reuses S4 `referenceTrace` with +1 offset rather than a new I2 trace — rejected: `referenceTrace` is test-only independent fixture data (no production helper), and the +1 offset is exactly the I2 `SetAv(0.5)` difference already asserted in `session-test`; no duplicate trace is required.
  - `[false]` `[reject]` (intent-alignment) REQ-04 evidence record is only planned in the result file — rejected as review-stage state: finalization records candidate revision and verification evidence.
  - `[false]` `[reject]` (intent-alignment) REQ-05 rollback rehearsal only described in the plan — rejected as review-stage state: rehearsal actually ran in an isolated worktree (mismatch detected 3/4 failed; reverted 4/4 passed) and is recorded in result.
  - `[false]` `[reject]` (intent-alignment) Architecture/isolation closure changes are build isolation, not runtime disabled path — rejected: these are required to declare and prove Simulation's private Source Interaction dependency; no runtime model path exists to exercise under the accepted L1 boundary.
  - `[medium]` `[patch]` (repo-rules) `tests/architecture/isolation-matrix.json` is Integration-owned and edited without Integration approval recorded — patched via shared pending-governance entry: scope records pending approval honestly and final result carries `operator_actions`/`awaiting-operator` without fabricating approval.
  - `[medium]` `[patch]` (repo-rules) `tests/architecture/test_guards.py` shared guard fixture edited without Integration approval recorded — patched via the same shared pending-governance entry: honest pending scope plus `operator_actions`/`awaiting-operator`; no approval fabricated.
- verification-gap: no findings.

## Design Notes

- No model API exists in the accepted L1 boundary (`boundary.h` declares only `chaos::source_interaction`). The honest disabled path therefore calls nothing: Simulation privately includes the boundary, links the module PRIVATE for its declared dependency closure, and keeps `simulationGeometry` as the single calculation. Inventing a model gate or dummy payload would contradict the architecture and L1.
- `chaos-simulation` remains static; PRIVATE linkage propagates neither include roots nor Source Interaction types to Interaction, Tools or GUI consumers. The isolation row must stage the dependency because `chaos-simulation` now has that declared closure.
- Existing independent fixtures in `tests/simulation/fixtures.h` supply the S4 reference trace and role samples; the new state check uses the same trace with the startup AV 0 + `SetAv(0.5)` offset already observed in I2 (`session-test`), without changing shared fixtures.
- Rollback is the existing green single-source path: no adapter or file moves are needed if parity fails. The rehearsal mutates a temporary isolated checkout, proves the parity gate fails, then reverts the mutation and reruns green.

## Verification

**Commands:**
- `./src/compile.sh && cmake --build build/space-view --parallel 3` -- expected: desktop configure/build succeeds with the private Source Interaction link.
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` -- expected: all fourteen Qt-free tests pass, including S4 matrices, I2 replay and guards.
- `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error` -- expected: Qt-free core gate passes without Qt discovery.
- `./tests/architecture/run-isolation-matrix.sh --row simulation-qt-free` -- expected: product-only build clean, seven suites pass with the Source Interaction dependency staged.
- `python3 tests/architecture/test_guards.py --root .` -- expected: live guards and all guard fixtures pass.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/15-1-preserve-the-disabled-interaction-reference-run.json` and `tests/architecture/run-integration-check.sh tests/architecture/scopes/15-1-preserve-the-disabled-interaction-reference-run.json` -- expected: `LOCAL VERIFICATION PASSED` and `INTEGRATION CHECK PASSED` on the clean committed candidate.
- `CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` -- expected: final 16-suite desktop gate passes once with both DPRs and no skips.
- Isolated rollback rehearsal (temporary worktree): inject a parity mismatch in geometry/state behavior, run the S4 gate to observe failure, revert, rerun the gate green; record commands and results in the result file.

## Auto Run Result

Status: awaiting-operator

Summary of implemented change: Simulation now owns the disabled-interaction reference path with a private `chaos-source-interaction` link and boundary include, no model evaluation or new public API, explicit I2 replay revision-offset coverage in the Simulation state suite, updated isolation dependency closures and guard fixture staging, and documented no-model inspection commands. Full S4 matrix, I2 replay, Qt-free, desktop, local/integration and isolated rollback-rehearsal evidence is recorded above.

Files changed:
- `src/simulation/CMakeLists.txt` -- private link from `chaos-simulation` to `chaos-source-interaction`.
- `src/simulation/internal/simulation.cpp` -- private boundary include and disabled-interaction reference-path documentation; no behavioral change.
- `tests/simulation/state-test.cpp` -- new `checkI2ReplayWithRevisionOffset()` coverage for startup AV 0, `SetAv(0.5)` +1 revision, reference trace, role counts/order, Held edit and Stop/new run.
- `tests/simulation/TESTING.md` -- L2 disabled-interaction coverage, focused commands, isolation closure and hardened structural no-model-evaluation inspection.
- `tests/architecture/isolation-matrix.json` -- stage `source-interaction` in all isolation-row dependency closures containing Simulation.
- `tests/architecture/test_guards.py` -- stage `src/source-interaction` in the legal FrameView reader fixture project.
- `tests/architecture/scopes/15-1-preserve-the-disabled-interaction-reference-run.json` -- trusted L2 task scope.
- `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-disabled-interaction-parity/tickets/story-preserve-the-disabled-interaction-reference-run-result.md` -- plan, evidence, triage and result record.

Review findings breakdown: 22 findings — high 0, medium 3, low 5, false 14, maybe-false 0. Patched entries: 1 grouped medium pending-governance entry (recorded as `operator_actions`/`awaiting-operator`, no fabricated approval) and 2 low documentation entries (`nm`/source inspection hardening and isolation wording) in commit `c9a8bf054b4fdd6af7ed67bc407867d3eca54919`. Deferred: 0. Rejected: 14 false findings (review-stage result state, full integration/isolation coverage, existing S4/I2 suite ownership, justified structural disabled path, `expectState` coverage of sourceX/sourcePhase/wave counts and fixture-covered role assertions) plus 5 low findings (future enum/unknown-label robustness, no current automated future-model guard). Follow-up review recommendation: false — no high finding was patched and only one grouped medium entry was patched.

Verification performed: build `./src/compile.sh && cmake --build build/space-view --parallel 3` passed; Qt-free core gate 14/14 passed (90.06 s) in `build/chaos-core`; desktop iteration selector 14/14 passed; `run-isolation-matrix.sh --row simulation-qt-free` passed product-only build clean and 7 suites; `run-local-verification.sh` passed with 128 guard fixtures and trusted scope; full desktop gate 16/16 passed at `6ae572f` in 615.97 s with both DPRs and no skips; clean-candidate `run-integration-check.sh` passed at `6c01287` across all five active isolation rows; structural no-model inspection passed. Isolated rollback rehearsal detected an injected `geometry.sourceX + 0.001` mismatch (3/4 S4 suites failed), reverted to a clean diff and reran 4/4 green.

Residual risks: Integration approval for the shared isolation-matrix and guard-fixture updates remains pending (recorded under `operator_actions`), and the separate reviewer audit of the independent parity matrix and I2 revision evidence remains owed before joint migration acceptance. No unresolved code, test or parity differences are known.

Operator actions:
- Record the Integration decision approving the L2 shared isolation-matrix dependency-closure and architecture guard-fixture updates in candidate c9a8bf054b4fdd6af7ed67bc407867d3eca54919.
- Confirm the separate reviewer audit of the independent S4 parity matrix and I2 revision evidence before joint migration acceptance.

## Operator Confirmation

Confirmed 2026-12-31: the external actions this story owed were carried out.

- Record the Integration decision approving the L2 shared isolation-matrix dependency-closure and architecture guard-fixture updates in candidate c9a8bf054b4fdd6af7ed67bc407867d3eca54919.
- Confirm the separate reviewer audit of the independent S4 parity matrix and I2 revision evidence before joint migration acceptance.

_Appended by the bmad-loop orchestrator (`bmad-loop confirm`, #335): a human confirmed these external actions out of band, and the story was advanced from `awaiting-operator` to `done`._
