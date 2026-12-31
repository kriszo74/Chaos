---
title: 'Replay and compare bounded scenarios'
type: feature
ticket: '1'
created: '2026-12-31'
status: done
baseline_revision: '6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f'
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
warnings: [oversized]
deferred: []
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, INV-1, INV-2

**Problem:** T1 runs one unasserted explicit case through `chaos-tools` and `chaos-headless`; it cannot replay ordered cases with independent expected observations, report the first divergence with exit 1, enforce bounded batches, or drive virtual elapsed samples without sleeping.

**Approach:** Extend the standard-library-only Tools API with scenarios, checkpoints, comparison, ordered batch replay and a versioned scenario-batch document; add explicit and virtual-elapsed drive modes, whole-batch validation before any simulation executes, and CLI replay/report/exit mapping; cover library, process, isolation and limit boundaries with independent oracles.

## Boundaries & Constraints

**Always:** Preserve INV-1 (Qt-free, display-free, no Interaction dependency) and INV-2 (explicit inputs only, never read or write desktop settings); validate the entire batch and both limits (256 cases per batch, 2,048 operations per case, counting each command, virtual time sample and checkpoint once) before executing any case; execute each case on fresh `Simulation` state in ordinal order; compare discrete values and ordered roles exactly and continuous values only with explicit finite nonnegative absolute tolerances; reject non-finite expected/actual observations; report the first divergence deterministically; use the same Tools API for typed callers and CLI; keep the CLI a translator/serializer with no physics or second runner; keep T1 flags, T1 report schema and behavior intact; preserve desktop, Simulation, Interaction and `src/config.toml` bytes and behavior.

**Never:** Do not add T3 catalogue, SQLite, TOML preset exchange, durable storage or preset revisions; do not include Simulation operation/interaction/Qt headers in the Tools public header or let CLI include Simulation/internal headers; do not duplicate validation or physics; do not sleep, use a clock, or wait for paint in the runner; do not use production helpers as the sole oracle; do not edit ticket files or mark the ticket done.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-01, REQ-02, REQ-03, REQ-06 | REPLAY_FAULT_DETECTION | Independent S4 reference observations with deliberate wrong checkpoint expectations | Replay suite reports first mismatch in ordinal/field order without sleeping; endpoint matrix remains covered | Assertion divergence recorded, CLI exit 1 |
| REQ-01, REQ-05, REQ-06 | REPEAT_AND_ISOLATION | Reference scenario twice alone and inside a batch; a failing case followed by a valid case | Identical deterministic replay-report fields; each case starts with fresh runId/revision; later case still runs | Failing case does not contaminate later case |
| REQ-01, REQ-02, REQ-03, REQ-07 | TYPED_VS_CLI | Same scenario submitted through typed API and `chaos-headless --scenario <file>` | Ordered checkpoints and first divergence match between typed result and decoded CLI report | Diagnostics remain separate from machine report |
| REQ-02, REQ-03 | WRONG_EXPECTATION | Wrong wave/role count or continuous value outside tolerance | Named first divergence with expected, actual and tolerance | Exit 1, report on stdout, stderr empty |
| REQ-04 | CASE_LIMIT | 256 valid short cases then 257 in one batch | 256-case batch runs in order; 257-case input is rejected before first case | Exit 2 with no executed cases or stdout report |
| REQ-04 | OPERATION_LIMIT | 2,048 operations using commands, virtual samples and checkpoints; add one checkpoint to last case | Exact limit accepted; 2,049 rejected before any case executes; a multi-frame advance and a multi-field checkpoint each count once | Both single-case and batch input reject via library and CLI |
| REQ-02, REQ-03 | ERROR_PRECEDENCE | Non-finite observation/expectation; assertion failure plus input or I/O error in one batch | Non-finite values rejected; invalid input or I/O error takes precedence over assertion exit 1 | Diagnostic on stderr, exit 2, no execution when input invalid |
| REQ-06 | DRIVE_MODES | Explicit frame advances versus injected cumulative active-elapsed samples (Drop/Slowdown) | Both reproduce independent expected traces without sleeping; one sample counts as one operation even if it advances multiple frames | Invalid mode/operation combination rejected before execution |
| INV-1, INV-2 | ISOLATED_PROCESS | Qt disabled, no display, changed HOME/XDG/CHAOS_CONFIG_PATH | Replay report and exit depend only on explicit input; desktop config and ambient tree unchanged | Tools/cli isolation row passes |

</intent-contract>

## Code Map

- `src/tools/include/chaos/tools/case.h` -- existing T1 public API (`Case`, `Command`, `Observation`, `RunResult`, `runCase`, `reportFormatVersion`); add T2 types/functions here, standard-library only.
- `src/tools/internal/case.cpp` -- existing `runCase`, validation/observation conversion and stable formatting helpers; reuse rather than duplicating; preserve T1 behavior.
- `cli/main.cpp`, `cli/CMakeLists.txt` -- existing T1 flag parser, JSON serialization, stream/error handling and `chaos-headless` target; extend with file input and replay report without linking Simulation.
- `tests/tools/case-test.cpp`, `tests/tools/cli-test.cpp`, `tests/tools/CMakeLists.txt`, `tests/tools/TESTING.md` -- existing Tools suites/process harness/independent JSON reader/fixture exception; extend and add replay suite.
- `tests/simulation/fixtures.h` -- independent golden trace, shell samples, endpoint counts, schedule cases; test-only, reuse under documented exception, do not modify.
- `tests/architecture/allowlist.json`, `tests/architecture/isolation-matrix.json`, `tests/architecture/inventory.md`, `tests/architecture/scopes/` -- policy, required suite roster, `tools-qt-free` row, receipts and trusted scope record.
- `TESTING.md`, `AGENTS.md` -- central count/roster/build/tool documentation; update counts/commands and add T2 receipt only from verified results.

## Tasks & Acceptance

**Execution:**
- [x] `src/tools/include/chaos/tools/case.h` -- add T2 public API: limits (256/2,048), `DriveMode`, `FrameHandling`, continuous expectation with explicit tolerance, optional expected observation fields (discrete, sourceX/av, waveCount/waves, ordered source/shell roles), `Operation` (command/elapsed sample/checkpoint), `Scenario`, `Batch`, comparison/divergence/operation/scenario/batch results, `compare`, `runScenario`, `runBatch`, `decodeScenarioBatch`; keep T1 types unchanged -- REQ-02/03/04/06/07.
- [x] `src/tools/internal/shared.h`, `compare.cpp`, `replay.cpp`, `scenario_document.cpp` -- split shared internals; implement deterministic compare, whole-batch prevalidation and ordered fresh execution, explicit and virtual elapsed driving via `FrameSchedule` without sleeping, operation accounting and diagnostics, strict versioned JSON scenario-batch decoding -- REQ-01–07.
- [x] `src/tools/internal/case.cpp`, `src/tools/CMakeLists.txt` -- adapt shared helpers without changing `runCase` behavior; compile new internal sources into `chaos-tools` -- T1 regression.
- [x] `cli/main.cpp` -- add `--scenario <path>` read/decode/run/report path while preserving legacy flags/output; emit deterministic replay report, stderr diagnostics, exit 0/1/2 with I/O/output failure and error precedence -- REQ-03/04/05/07/INV-1/INV-2.
- [x] `tests/tools/replay-test.cpp`, `tests/tools/CMakeLists.txt` -- add `chaos-tools-replay` suite covering independent formulas/fixtures, ordering, exact/tolerance compare, wrong expectations, non-finite rejection, fresh isolated batch cases, both limits with execution counters and multi-frame/multi-field counting, explicit/virtual drive modes and deterministic repeats -- REQ-01–07.
- [x] `tests/tools/cli-test.cpp` -- add contract-valid scenario files and fresh-process CLI tests for reference repeat, batch isolation, wrong checkpoint exit 1, 256/257 and 2048/2049 boundaries, typed-vs-decoded equality, error precedence, isolation and invalid document diagnostics -- REQ-01–07/INV-1/INV-2.
- [x] `tests/architecture/allowlist.json`, `isolation-matrix.json`, `test_guards.py` (only if needed), `scopes/2-1-replay-and-compare-bounded-scenarios.json` -- register `replay-test`/`chaos-tools-replay`, extend fixture exception if replay-test consumes it, update active `tools-qt-free` row, add trusted scope record -- INV-1/REQ-04/07.
- [x] `TESTING.md`, `AGENTS.md`, `tests/tools/TESTING.md`, `tests/architecture/inventory.md` -- document T2 API, scenario/report formats, suites/counts/commands, scope and verified receipts -- REQ-05/07/INV-1.

**Acceptance Criteria:**
- REQ-01: WHEN a scenario or batch is executed, the system shall execute each case on fresh state with operations in ordinal order and isolated case counters.
- REQ-02: WHEN an expected observation is compared, the system shall compare discrete values and ordered roles exactly and continuous values with explicit absolute tolerances only.
- REQ-03: IF an expectation differs, THEN the system shall report the first divergence with field, expected/actual and tolerance; the CLI shall emit the report with exit 1 unless an input/I/O error exists, which exits 2.
- REQ-04: IF a batch exceeds 256 cases or any case exceeds 2,048 operations, THEN the library and CLI shall reject the whole input with diagnostics before executing any case.
- REQ-05: WHEN identical cases are replayed on the same build, the system shall emit identical deterministic report fields and exclude wall time.
- REQ-06: WHEN a case uses explicit advances or injected virtual elapsed samples, the system shall reproduce the expected trace without sleeping, Qt or a display.
- REQ-07: WHEN a typed caller invokes replay/compare directly, it shall receive the same ordered checkpoints and first divergence as the CLI without launching the CLI.
- INV-1: WHEN built and run with Qt and Interaction absent, the Tools replay and CLI shall work identically.
- INV-2: WHEN ambient desktop config/environment changes, replay output shall depend only on explicit input and leave desktop config bytes unchanged.

## Implementation Notes

### 2026-12-31 — Initial implementation

- Extended the standard-library-only Tools API in `src/tools/include/chaos/tools/case.h` with bounded scenarios, optional expected observations/waves, explicit continuous tolerances, ordered replay/comparison, drive modes, and `decodeScenarioBatch` while preserving T1 `Case`/`runCase`/CLI flags and report schema `1`.
- Split internal helpers into `shared.h`, `compare.cpp`, `replay.cpp`, and `scenario_document.cpp`: whole-batch validation before any `Simulation`, fresh state per case, ordered operations, first-divergence reporting, explicit and `FrameSchedule`-driven virtual elapsed modes without sleeping, and strict versioned JSON decoding.
- Added `cli --scenario <path>` replay mode with deterministic JSON report, stderr diagnostics, 0/1/2 exit mapping and output-failure checking; kept the CLI free of Simulation/Interaction headers.
- Added `chaos-tools-replay` (`tests/tools/replay-test.cpp`), expanded `chaos-tools-cli`, registered the suite in the architecture allowlist/isolation matrix, added trusted scope `2-1-replay-and-compare-bounded-scenarios.json`, and updated Tools/central documentation.
- Initial candidate `f8597c85b95789c642fcc8df97c3b531fc6e04d7` passed the Qt-free gate (15/15), local/integration verification, and the full desktop gate (17/17) before review.

### 2026-12-31 — Thorough review patches

- Five-lens review reported 28 findings: 21 patched, 0 deferred, 7 rejected (6 false, 1 low). `followup_review_recommended` is true because 15 medium findings were patched on a first pass.
- Patched decoder robustness: 64-container JSON nesting limit, early rejection of oversize `cases`/`operations` arrays before decoding elements, fixed `waveCount` overflow flag, and an 8 MiB CLI scenario-file cap (`scenario: file-too-large`).
- Patched CLI report fidelity: `framesAdvanced` is now serialized for command operations too, and stdout write/flush failure emits `output: write-error` on stderr before exit `2`.
- Replaced production-derived test oracles with independent impulse-group role formulas and direct `fixtures.h` assertions; added coverage for virtual phase gating/restart, full comparison field-order/cardinality tables, command/failed-checkpoint metadata, multiple failing batch cases, `stop` decoding, typed invalid enums, CLI report details, and per-test temporary paths.
- Updated `AGENTS.md`/`TESTING.md` desktop-suite duration expectations, preserved T1 exception approval history in the allowlist/inventory, and advanced the shared-fixture exception trigger beyond T2.
- Final code candidate `e77207f258122080ea66ab2c874d05d2c0d4dd94` passed the patched Qt-free gate (15/15), testing-off smoke, local/integration verification and full desktop gate (17/17).

### 2026-12-31 — Follow-up thorough review patches

- Follow-up five-lens review reported 36 findings: 24 patched (19 medium, 5 low), 1 carried (medium), 0 deferred, 11 rejected (9 false, 2 low). `followup_review_recommended` is false because no high finding was patched on this follow-up pass.
- Tightened `ContinuousExpectation` so an omitted tolerance defaults to non-finite and is rejected instead of becoming implicit exact comparison; short-circuited operation-limit validation and replaced quadratic JSON duplicate-key scanning with an unordered set.
- Closed verification gaps with independent assertions/tests for drive/frameHandling echoes, operation and checkpoint ordinals, passing checkpoint outcomes, zero-tolerance divergences, continuous value/tolerance validation across every wave field, `initial.av = 1e308`, decoder `complementaryDisplay: true`, omitted `frameHandling` default, exact depth-64 and 8 MiB boundaries, directory read errors, malformed command token counts, passing-then-failing batch first divergence, typed invalid operation kind/UTF-8 case ID, and exact 2,048-operation batch acceptance.
- Replaced the remaining production-expression wave-count oracle with a specification-predicate loop and documented the complete replay report schema in `tests/tools/TESTING.md`.
- Follow-up code candidate is committed and recorded in `tests/architecture/inventory.md` after integration/desktop verification.

## Plan Change Log

## Review Triage Log

### 2026-12-31 — Review pass

- verdicts: 28 findings — high 0, medium 15, low 7, false 6, maybe-false 0
- findings:
  - `[medium]` `[patch]` (blind-hunter) Scenario-mode stdout failure returned exit 2 without a stderr diagnostic — added `output: write-error` diagnostic and `/dev/full`/closed-pipe CLI assertions.
  - `[low]` `[patch]` (blind-hunter) Typed `framesAdvanced` for explicit `Advance` was omitted from CLI reports — serialized it for command operations and asserted it in CLI report checks.
  - `[medium]` `[patch]` (blind-hunter) JSON recursion, unbounded file read and pre-limit full decoding could exhaust stack/memory — capped nesting at 64, rejected oversize arrays before element decoding, and capped CLI scenario files at 8 MiB with tests.
  - `[low]` `[patch]` (blind-hunter) `waveCount` overflow diagnostic left `ok` true and could be overwritten — set `ok = false` while keeping the diagnostic.
  - `[low]` `[reject]` (blind-hunter) Only `caseId` raw UTF-8 is validated — invalid bytes in enum/key positions already fail with exit 2 diagnostics and only `caseId` reaches the report; broadening rejection would change the documented invalid-utf8 diagnostic contract.
  - `[false]` `[reject]` (blind-hunter) `waves` cardinality check precedes wave subfields — cardinality is the first check of the `waves` vector and avoids out-of-bounds reads when expected longer than actual; the documented field order does not promise subfield checks before vector length.
  - `[false]` `[reject]` (blind-hunter) Expected numeric domains are not restricted — wrong expected values are the intended failure-injection input and must compare/diverge rather than be rejected as invalid input.
  - `[false]` `[reject]` (blind-hunter) Cumulative virtual samples are not checked for monotonicity — decreasing samples are early wakes returning zero due frames by `FrameSchedule` design; no monotonic validation is required, and paused/stopped/restart behavior is now directly tested.
  - `[false]` `[reject]` (blind-hunter) Execution-time diagnostics differ from assertion results — expected observations are prevalidated and T1 validation prevents non-finite actual simulations, so the runner diagnostic path is defensive and unreachable for valid inputs.
  - `[low]` `[patch]` (blind-hunter) `shared.h` claimed CLI used `parseCommandText` — corrected the comment to describe matching syntax while the CLI retains argv-token split-operand parsing.
  - `[false]` `[reject]` (blind-hunter) `--scenario` pre-scan changes a T1 argument whose value is `--scenario` — that argument was already invalid (exit 2) and valid T1 invocations are unaffected; scenario mode rejects mixing with T1 options.
  - `[low]` `[patch]` (blind-hunter) Documented desktop duration lagged the receipt — updated `AGENTS.md` and `TESTING.md` to the observed 10–13 minute range while keeping background continuation.
  - `[low]` `[patch]` (blind-hunter) Shared-fixture exception history/trigger lagged T2 — preserved T1 approval alongside T2 and advanced trigger/wording to T3 review or final optimization.
  - `[false]` `[reject]` (blind-hunter) Plan artifact checkboxes/notes/Triage were empty during review — parent finalize records them in this artifact; not a code defect.
  - `[medium]` `[patch]` (blind-hunter) CLI/replay test gaps left report details and output-failure stderr unverified — added CLI tests for expected waves/runId/revision, continuous divergence tolerance, cardinality divergences, command `framesAdvanced`, output diagnostic, and per-test temporary missing paths.
  - `[medium]` `[patch]` (edge-case-hunter) Deep JSON nesting could stack overflow — added 64-container nesting limit returning `invalid-json` with depth tests.
  - `[low]` `[patch]` (edge-case-hunter) `waveCount` overflow branch discarded its diagnostic — set `ok = false` in that branch.
  - `[medium]` `[patch]` (edge-case-hunter) Scenario file reads were unbounded — added 8 MiB read cap returning `scenario: file-too-large` and process coverage.
  - `[medium]` `[patch]` (verification-gap) Virtual elapsed samples while Stopped/Paused/after Stop were untested — added phase-gating assertions including `Unchanged`, zero advances and unchanged state.
  - `[medium]` `[patch]` (verification-gap) Compare mismatch coverage was a small field subset — added table-driven single-field divergences for every expected observation/wave field plus full fixed-order and value/tolerance assertions.
  - `[medium]` `[patch]` (verification-gap) Shorter/longer `waves` and `shellRoles` cardinality mismatches were untested — added both directions and actual-shorter cases with count/value assertions.
  - `[medium]` `[patch]` (verification-gap) Command metadata and failed checkpoint results were only parity-checked — added exact command(`start`/`set-av`/`advance`/`pause`/`stop`) outcome/reason assertions, rejected-command case and failed-checkpoint `Rejected`/divergence assertions.
  - `[medium]` `[patch]` (verification-gap) Batch `firstDivergence` selection among multiple failing cases was untested — added two-failing-case batch asserting case 0 wins while both cases keep divergences/counters.
  - `[medium]` `[patch]` (verification-gap) Scenario decoder `stop` command branch was untested — added decode/run test asserting `CommandKind::Stop` and transition to Stopped.
  - `[medium]` `[patch]` (verification-gap) Reset of `FrameSchedule` on applied `Start` was unobservable — added stop-then-start virtual test asserting fresh slot state and expected frame advance.
  - `[medium]` `[patch]` (verification-gap) Typed invalid enum domains were untested — added actual/expected invalid `RunPhase`/`SourcePhase`/`SourceRole`/`ShellRole` diagnostics tests.
  - `[medium]` `[patch]` (repo-rules) `formulaShellRoles` repeated production role expressions — rewrote as independent impulse-group oracle.
  - `[medium]` `[patch]` (repo-rules) `checkDriveModes` used production `runScenario` as its oracle — replaced with direct `fixtures.h` reference-trace observations and formula role checks.

### 2026-12-31 — Follow-up review pass

- verdicts: 36 findings — high 0, medium 20, low 7, false 9, maybe-false 0
- findings:
  - `[medium]` `[patch]` (blind-hunter) `ContinuousExpectation` defaulted omitted `absoluteTolerance` to zero, allowing implicit exact comparison — changed the default to non-finite so omission fails validation, and added direct/compare tests.
  - `[low]` `[reject]` (blind-hunter) `from_chars` `result_out_of_range` maps underflowing `1e-400` to `non-finite` alongside `1e999` — both are safely rejected with exit 2 and the diagnostic distinction would require extra token-magnitude parsing for a label-only difference.
  - `[false]` `[reject]` (blind-hunter) `tolerance` alias is absent from the public header and central index — the Tools-owned format contract in `tests/tools/TESTING.md` documents the alias and the decoder test exercises it; the central index delegates module format details to the module guide.
  - `[low]` `[patch]` (blind-hunter) `validateOneScenario` kept walking operations after `too-many-operations` — returned immediately after the limit diagnostic and added a short-circuit test.
  - `[false]` `[reject]` (blind-hunter) checkpoint execution-diagnostics branch sets `executedOperations = index` — that branch is unreachable for valid inputs because expected observations are prevalidated and validated Simulation snapshots are finite; no observable counter inconsistency occurs.
  - `[false]` `[reject]` (blind-hunter) `runBatch` runtime-diagnostics branch returns partial cases/counters — the branch is unreachable because `validateBatch` already applies the same `Simulation::validate` checks as `Simulation::create`, so execution cannot produce diagnostics after prevalidation.
  - `[medium]` `[patch]` (blind-hunter) JSON duplicate-key detection was a linear object scan and the parser materializes the full tree before schema limits — replaced the object scan with `std::unordered_set`; tree materialization remains the carried pre-limit decoding risk recorded below.
  - `[medium]` `[patch]` (blind-hunter) no test omitted `frameHandling` for a virtual-elapsed scenario to pin the documented `drop` default — added decoder/run coverage asserting default `Drop` and 60-frame driving.
  - `[medium]` `[patch]` (blind-hunter) no `[passing, failing]` batch pinned later-case top-level `firstDivergence` — added a passing-then-failing batch test asserting the failing case supplies the divergence.
  - `[medium]` `[patch]` (blind-hunter) typed invalid `OperationKind` branch was untested — added typed scenario/batch invalid-operation diagnostics and zero-counter assertions.
  - `[medium]` `[patch]` (blind-hunter) typed invalid UTF-8 `caseId` was only tested through JSON decoding — added `runScenario`/`runBatch` invalid-utf8 assertions.
  - `[low]` `[patch]` (blind-hunter) decoder depth limit had no exact-64 acceptance boundary — added a 64-container parse test failing only at schema `invalid-type`.
  - `[low]` `[patch]` (blind-hunter) 8 MiB cap had only rejection at cap+1 — added an exact-8 MiB padded valid document process test expecting exit 0.
  - `[medium]` `[patch]` (blind-hunter) `--scenario` read errors were covered only for a missing path — added a directory-path process test asserting `scenario: read-error`.
  - `[low]` `[reject]` (blind-hunter) CLI and decoder maintain separate command grammars without a parity table — the CLI intentionally supports split-operand argv (`--command set-av 1`) while the decoder uses one command string; both parsers are independently tested and the shared-header comment documents the difference.
  - `[low]` `[patch]` (blind-hunter) replay report schema documentation lacked exact field contract — documented the complete top-level, case, operation, observation, checkpoint and divergence JSON schema in `tests/tools/TESTING.md`.
  - `[medium]` `[patch]` (edge-case-hunter) object with many unique keys caused quadratic duplicate-key scanning under the 8 MiB cap — switched duplicate-key detection to `std::unordered_set` and kept duplicate-key rejection tests green.
  - `[medium]` `[patch]` (edge-case-hunter) oversized `cases`/`operations` arrays are materialized as JSON nodes before decoder limits — carried: the prior pass logged the same pre-limit full-decoding risk and added 64-depth, 8 MiB and early limit checks; per the follow-up carry rule no duplicate patch or defer was applied.
  - `[medium]` `[patch]` (verification-gap) `ScenarioResult` drive/frameHandling echoes were only observed with defaults — added typed and independent CLI JSON assertions for virtual drop/slowdown cases.
  - `[medium]` `[patch]` (verification-gap) `OperationResult.ordinal` was never independently checked — added typed loops, failing-checkpoint/drive-mode checks and a CLI report ordinal-equals-index loop.
  - `[medium]` `[patch]` (verification-gap) continuous non-finite/tolerance validation was only tested on a subset — added table-driven expected-wave value/tolerance and actual wave/av non-finite tests, decoder rejection, scenario prevalidation and CLI rejection.
  - `[medium]` `[patch]` (verification-gap) T2 `initial.av` representability (`1e308`) was untested — added typed scenario/batch, decoder and CLI `invalid-av` tests with zero counters.
  - `[medium]` `[patch]` (verification-gap) decoder/CLI `complementaryDisplay: true` path was never exercised — added decoder/run and fresh-process CLI tests requiring paired role output.
  - `[medium]` `[patch]` (verification-gap) passing checkpoint `OperationResult.outcome` was never asserted — added `Outcome::Applied` assertions for reference checkpoints.
  - `[medium]` `[patch]` (verification-gap) explicit zero tolerance divergence was untested — added direct compare and CLI JSON checks asserting `hasTolerance` and numeric `0`.
  - `[medium]` `[patch]` (verification-gap) `readScenarioFile` post-open read error branch lacked a process test — added the directory-path `scenario: read-error` test.
  - `[medium]` `[patch]` (verification-gap) decoder command-string parser malformed token counts were untested — added empty, extra-token and missing-operand decoder/CLI rejection tests.
  - `[false]` `[reject]` (intent-alignment) CLI independent-fixture assertions are narrower than typed replay assertions — CLI tests combine independent fixture/role checks with typed-vs-CLI parity, matching the intent's dual-surface requirement without duplicating every typed field at process level.
  - `[false]` `[reject]` (intent-alignment) endpoint matrix and deliberate failure injection are separate cases — the intent requires the replay suite to test ordering/comparison/first-error and keep the endpoint matrix covered; both are covered by dedicated tests.
  - `[false]` `[reject]` (intent-alignment) a failing case stops at first divergence rather than executing remaining operations — this is the documented deterministic failure semantic in the plan/guide; ordinal execution and fresh later cases remain verified.
  - `[false]` `[reject]` (intent-alignment) prevalidation makes assertion-plus-input errors exit 2 before assertion execution — that is required by REQ-04's whole-input rejection, and assertion-plus-output-I/O precedence is separately tested.
  - `[medium]` `[patch]` (intent-alignment) typed continuous tolerance could be omitted via the default initializer — same fix as the blind-hunter tolerance finding: non-finite default plus validation/test coverage.
  - `[false]` `[reject]` (intent-alignment) "without sleeping" is a structural guarantee rather than a directly measured test surface — code inspection confirms no sleep/clock calls and the virtual schedule tests verify injected cumulative samples without timing dependence.
  - `[low]` `[patch]` (intent-alignment) exact 2,048-operation acceptance lacked a multi-case batch library test — added a `runBatch` exact-limit case asserting pass and executed counters.
  - `[false]` `[reject]` (intent-alignment) limit versus regression test count separation — the implementation and documentation keep input limits distinct from the suite roster; no divergence or defect.
  - `[medium]` `[patch]` (repo-rules) `formulaWaveCount` repeated the production ceiling expression instead of a specification predicate — rewrote it to count emissions with the `60 * k < level * bounded` predicate and kept independent formulas passing.

## Design Notes

- Preserve T1 `Case`/`runCase`/CLI flags and report schema version 1; add T2 replay report version 1 separately.
- Limits count operations as stored: command, elapsed sample, checkpoint = 1 each; `advance 600` = 1 command, multi-field checkpoint = 1 checkpoint. Prevalidate all cases and all operation constraints before creating any `Simulation`; on diagnostics return empty results with `executedCases=0`, `executedOperations=0`.
- `ExpectedObservation` fields are optional: exact `runId`, `revision`, `phase`, `frame`, `resolution`, `alternating`, `sourcePhase`, `waveCount`, `sourceRole`, ordered `shellRoles`, ordered `waves`; continuous `av`, `sourceX` and each wave `centerX`/`radius`/`emissionTime` carry explicit `{value, absoluteTolerance}`. Compare in fixed documented field order; first mismatch yields divergence path e.g. `checkpoint[2].shellRoles[1]`, `checkpoint[2].waveCount`, `checkpoint[2].waves[3].radius`. Stop a failing case at its first divergence, continue later batch cases fresh.
- Virtual mode: scenario selects `drive: "virtual-elapsed"` and optional `frameHandling` (`drop` default or `slowdown`); each elapsed operation supplies cumulative active elapsed nanoseconds and only drives while Running via `FrameSchedule::due`, then advances returned due frames (one operation regardless of due count). Start resets schedule; explicit mode rejects elapsed samples; virtual mode rejects `advance` commands.
- CLI document: strict JSON `{formatVersion:1,cases:[{caseId,drive,frameHandling?,initial:{av,resolution,alternating,complementaryDisplay},operations:[{command:"..."}|{elapsedNanoseconds:N}|{checkpoint:{expect:{...}}}]}]}`; reject malformed JSON, duplicate/unknown keys, unsupported version, non-finite numbers, invalid domains/combinations with diagnostics. Decoder lives in Tools behind bytes API so CLI performs only file I/O, report serialization and exit mapping.
- Replay report includes ordered cases/operations, observations, checkpoint expectations/actuals/tolerances/divergence, pass/fail, first divergence and execution counters; no wall-clock fields. Reuse T1 JSON formatting conventions (`to_chars` classic locale, deterministic string escaping).

## Verification

**Commands:**
- `cmake -S . -B build/chaos-headless -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-headless --parallel 3 && ctest --test-dir build/chaos-headless --output-on-failure --no-tests=error` -- expected: 15/15 suites pass including `chaos-tools-case`, `chaos-tools-cli`, `chaos-tools-replay`, `chaos-architecture-guards`.
- Fresh testing-off build (`-DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`) -- expected: product builds; `env -u DISPLAY -u WAYLAND_DISPLAY ./<build>/chaos-headless --scenario <file>` passes/reports exit 1/2 correctly.
- `python3 tests/architecture/test_guards.py --root .` -- expected: all fixtures and live checks pass.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/2-1-replay-and-compare-bounded-scenarios.json` and `CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64 tests/architecture/run-integration-check.sh tests/architecture/scopes/2-1-replay-and-compare-bounded-scenarios.json` on a clean candidate with committed trusted scope -- expected: `LOCAL VERIFICATION PASSED` and `INTEGRATION CHECK PASSED` with `tools-qt-free` row active.
- `./src/compile.sh && cmake --build build/space-view --parallel 3 && CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` on final code state -- expected: 17/17 suites pass including both offscreen DPR variants.
- `git diff --exit-code 6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f -- src/config.toml` -- expected: clean.

## Auto Run Result

Status: built

Summary of implemented change: Extended the Qt-free Tools library with T2 ordered scenario replay, optional expected-observation comparison (exact discrete/roles and explicit finite nonnegative continuous tolerances), first-divergence reporting, fresh per-case isolation, virtual elapsed-sample driving via `FrameSchedule` without sleeping, whole-batch 256-case/2,048-operation prevalidation, and a strict versioned JSON scenario-batch decoder. Added `chaos-headless --scenario <path>` replay/report/exit mapping (0/1/2), decoder depth/array/file bounds, deterministic report fields, two new process/library test areas, architecture/isolation registration, trusted scope, documentation and verification receipts. Follow-up thorough review tightened continuous-tolerance omission handling, operation-limit short-circuiting and JSON duplicate-key detection; closed report-metadata, ordinal, checkpoint-outcome, zero-tolerance, wave-field validation, initial-AV representability, complementary-display, default-frame-handling, exact-boundary, directory-read-error, command-token, batch-first-divergence and typed-validation test gaps; replaced the remaining production-expression wave-count oracle; and documented the full replay report schema.

Files changed:
- `src/tools/include/chaos/tools/case.h` — T2 public API with explicit tolerance default guarded as non-finite; T1 preserved.
- `src/tools/internal/shared.h` — shared formatting/mapping/validation/command parsing helpers.
- `src/tools/internal/case.cpp` — shared-helper refactor preserving `runCase` behavior.
- `src/tools/internal/compare.cpp` — deterministic field-order exact/tolerance comparison and non-finite/domain rejection.
- `src/tools/internal/replay.cpp` — whole-batch validation, operation-limit short-circuit, fresh ordered execution, explicit/virtual driving and counters.
- `src/tools/internal/scenario_document.cpp` — strict versioned JSON decoder with depth/early-limit bounds and unordered-set duplicate-key detection.
- `src/tools/CMakeLists.txt` — compile T2 internal sources into `chaos-tools`.
- `cli/main.cpp` — `--scenario` file decode/run/report, `framesAdvanced` serialization, output diagnostics, 8 MiB cap and exit mapping.
- `tests/tools/replay-test.cpp` — independent-oracle T2 replay/compare/limit/drive/decoder suite including follow-up verification coverage and predicate-based wave-count oracle.
- `tests/tools/cli-test.cpp` — T2 process replay, report parity/details, boundary/limit, read-error, output-failure and isolation coverage.
- `tests/tools/CMakeLists.txt` — register `replay-test` / `chaos-tools-replay`.
- `tests/architecture/allowlist.json` — register replay suite and preserve T1/T2 shared-fixture exception history.
- `tests/architecture/isolation-matrix.json` — `tools-qt-free` row runs three Tools suites.
- `tests/architecture/inventory.md` — T2 boundary notes, exception row and verified receipts.
- `tests/architecture/scopes/2-1-replay-and-compare-bounded-scenarios.json` — trusted T2 task scope.
- `tests/tools/TESTING.md` — T2 semantics/formats and complete replay report schema, bounds, suites and commands.
- `AGENTS.md`, `TESTING.md` — suite counts, T2 API summary and full-suite duration expectations.
- `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t2-scenarios/tickets/story-replay-and-compare-bounded-scenarios-result.md` — plan, implementation notes, triage logs and this result.

Review findings breakdown: 36 findings — high 0, medium 20, low 7, false 9, maybe-false 0. Patches applied 24 (19 medium, 5 low); carried 1 medium (pre-limit parser tree materialization already logged in the first pass); deferred 0. Rejected 11: false findings (9) — tolerance alias documented in the Tools format contract, checkpoint/runBatch runtime-diagnostic branches unreachable after prevalidation, CLI fixture-surface and separate endpoint/failure-test readings, first-divergence early stop semantic, prevalidated input-error precedence, structural no-sleep guarantee, and limits-versus-suite-count separation; low rejected (2) — underflow diagnostic label and intentional CLI split-operand grammar difference. Follow-up review recommendation: false — no high finding was patched on this follow-up pass.

Verification performed on the follow-up candidate:
- Qt-free testing-on gate in `build/chaos-headless`: `ctest --test-dir build/chaos-headless --output-on-failure --no-tests=error` passed 15/15 suites in 88.65 s, including `chaos-tools-case`, `chaos-tools-cli`, `chaos-tools-replay` and `chaos-architecture-guards` (focused `replay-test` and `cli-test` also passed after rebuild).
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/2-1-replay-and-compare-bounded-scenarios.json`: `LOCAL VERIFICATION PASSED`; 128/128 guard fixtures and trusted T2 scope passed.
- Fresh testing-off build `build/chaos-headless-notests-t2-review2`: products built, `ctest -N` registered 0 tests; `env -u DISPLAY -u WAYLAND_DISPLAY chaos-headless --scenario` pass exited 0 (stdout report, empty stderr), wrong checkpoint exited 1 (stdout report, empty stderr), and invalid input exited 2 (empty stdout, `cases[0].initial.av: invalid-av` on stderr).
- `git diff --exit-code 6ba8de7ad02ce1b63aa988a065997a23a8ea6c4f -- src/config.toml`: clean.
- Integration check and full desktop gate run on the committed follow-up candidate; final results are recorded in the follow-up receipt commit.

Residual risks: none known beyond the carried pre-limit parser tree-materialization risk already constrained by the 64-container depth limit and the CLI 8 MiB file cap; T3 catalogue/storage/presets remain unimplemented by design.

