---
title: 'Run one explicit headless case'
type: feature
ticket: '1'
created: '2026-12-29'
status: done
baseline_revision: '3c296735ab8a0f81576c610ebedd01143f386a60'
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
warnings: [oversized]
deferred: []
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Traces:** REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, INV-1, INV-2

**Problem:** `src/tools` and `tests/tools` are placeholders and no `chaos-headless` CLI exists, so a researcher cannot run the explicit S4 reference case without Qt, Interaction or desktop startup state.

**Approach:** Add an optional Qt-free `chaos-tools` library with a typed explicit-case/run-result API over a fresh production `Simulation`, plus a thin `chaos-headless` CLI that translates arguments to the typed case and serializes a versioned JSON report with separate stderr diagnostics and 0/2 exit codes. Cover library and process behavior with independent S4 fixtures, activate the Tools architecture/isolation gate and document the new option/suites.

## Boundaries & Constraints

**Always:** Preserve INV-1 (Qt-free, display-free, no Interaction dependency) and INV-2 (explicit inputs only, never read or write desktop settings); validate the whole case before executing any command; give every case a fresh `Simulation`; keep diagnostics out of machine output; keep the CLI a translator/serializer with no second runner or physics; preserve Simulation, Interaction, desktop and `src/config.toml` behavior and bytes.

**Never:** Do not add durable storage, presets, T2 assertions/replay/comparison/batches or T3 catalogue/SQLite/TOML; do not include Simulation operation headers in the Tools public header or let CLI include Simulation headers; do not duplicate validation or physics; do not edit ticket files or mark the ticket done.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-01, REQ-02 | REFERENCE_CASE | AV 0.5, N 2, alternation on, complementary off; Start, Advance 60, Advance 1, Pause, SetAv 1, SetResolution 5, Resume, Advance 539 | Paired source at 60/61; index 2 first appears at 61 as Chosen; paused 61 has 6 shells; Held/600 sourceX 10, 50 emitted, 30 Chosen; versioned report; exit 0 | No error; diagnostics empty |
| REQ-06, REQ-07 | DIRECT_AND_CLI | Reference case direct to library and twice via CLI in fresh processes | Typed result and decoded reports agree on deterministic fields and independent fixtures; fresh runId/revision start per call | No CLI invocation from library |
| REQ-02 | DIAGNOSTIC_STREAM | Valid CLI run | Machine report only on stdout; diagnostics only on stderr | Exit 0, stderr empty |
| REQ-03 | INVALID_CASE | Invalid AV/resolution/command, malformed command or missing argument, including valid commands before an invalid one | Diagnostic on stderr, stdout empty, exit 2, no case commands executed | Stable field/code diagnostic |
| INV-1, INV-2 | ISOLATED_ENV | Unset DISPLAY/WAYLAND_DISPLAY; altered `CHAOS_CONFIG_PATH`/HOME/XDG; Interaction absent | Same report; desktop config bytes unchanged; no created ambient files | No Qt/Interaction dependency or config I/O |
| REQ-04 | BUILD_MATRIX | GUI off, Qt disabled, testing on and off; GUI on with Tools off and on | `chaos-headless` builds and runs without Qt/display; tools suites run only when enabled | Tools-off builds require no tools/storage artifacts |

</intent-contract>

## Code Map

- `CMakeLists.txt` -- add `CHAOS_BUILD_TOOLS` option (default ON), conditional `src/tools`, `cli`, and `tests/tools` subdirectories; keep GUI/simulation/interaction wiring stable.
- `src/tools/include/chaos/tools/case.h` -- public typed API (Case, Command, Diagnostic, Observation, Step, RunResult, `runCase`); standard-library only.
- `src/tools/internal/case.cpp` -- validate entire case (`simulation::validate` plus command domains), create one fresh `Simulation`, apply commands/advance, snapshot and `classify`, map outcomes/geometry/roles/diagnostics.
- `src/tools/CMakeLists.txt` -- `chaos-tools` static library; public include root `src/tools/include`, private `chaos-simulation` link.
- `cli/main.cpp` -- parse explicit flags (`--case-id`, `--initial-av`, `--resolution`, `--alternating on|off`, `--complementary-display on|off`, repeated `--command` with `start|pause|resume|stop|set-av <v>|set-resolution <n>|advance <n>`), call `runCase`, print versioned JSON report to stdout, diagnostics to stderr, exit 0/2.
- `cli/CMakeLists.txt` -- `chaos-headless` executable linking only `chaos-tools`.
- `tests/tools/case-test.cpp`, `tests/tools/cli-test.cpp`, `tests/tools/CMakeLists.txt` -- library validation/freshness suite and fixture-backed direct-vs-CLI process suite; register `chaos-tools-case` and `chaos-tools-cli`. `cli-test` consumes `../simulation/fixtures.h` (`referenceInitial`, `referenceTrace`, `referenceShellSamples`, `endpointCounts`) and spawns `chaos-headless` twice with isolated env.
- `tests/architecture/allowlist.json`, `tests/architecture/isolation-matrix.json`, `tests/architecture/inventory.md`, `tests/architecture/test_guards.py`, `tests/architecture/scopes/1-1-run-one-explicit-headless-case.json` -- activate tools/cli, declare test targets/suites and required suites, name the test-only shared-fixture exception for `tests/tools/cli-test.cpp`, activate the `tools-qt-free` row, record receipts.
- `TESTING.md`, `AGENTS.md`, `tests/tools/TESTING.md` -- option, suite roster/counts, commands, ownership and when-to-run guidance.

## Tasks & Acceptance

**Execution:**
- [x] `CMakeLists.txt`, `src/tools/CMakeLists.txt`, `cli/CMakeLists.txt` -- add option/targets/permissions -- REQ-04/REQ-05.
- [x] `src/tools/include/chaos/tools/case.h`, `src/tools/internal/case.cpp` -- implement typed cases, prevalidation, fresh run, observations/classification and diagnostics -- REQ-01/REQ-03/REQ-06.
- [x] `cli/main.cpp` -- implement thin argument translation, versioned JSON serialization, stream separation and exit codes -- REQ-02/REQ-03/REQ-07.
- [x] `tests/tools/case-test.cpp`, `tests/tools/cli-test.cpp`, `tests/tools/CMakeLists.txt` -- test invalid/edge cases, fixtures, fresh processes and isolation -- REQ-01–04/REQ-06/REQ-07/INV-1/INV-2.
- [x] architecture files and scope -- register targets/suites/exception, activate matrix row, record evidence -- REQ-05/INV-1.
- [x] docs and result -- update guides/instructions and record verification -- REQ-05.

**Acceptance Criteria:**
- REQ-01: WHEN the reference case is submitted through the typed API or CLI, the system shall execute it on a fresh `Simulation` and produce the independent frame 60/61/600 observations.
- REQ-02: WHEN the CLI completes a valid case, it shall emit a versioned machine-readable report on stdout and keep diagnostics on stderr with exit 0.
- REQ-03: IF any case input is invalid, THEN the CLI shall emit a diagnostic on stderr, no machine report on stdout, exit 2, and execute no case commands.
- REQ-04: WHEN built with GUI off and Qt disabled with testing on or off, the CLI shall build and run without Qt or display and the isolation matrix row shall pass.
- REQ-05: WHEN the final code state is verified, the Qt-free tools gate, architecture/integration checks and desktop gate shall pass.
- REQ-06: WHEN a C++ caller invokes the Tools API directly, it shall receive typed results or diagnostics without launching the CLI.
- REQ-07: WHEN the CLI translates arguments, it shall delegate validation, execution, physics and classification to the library without a second runner.
- INV-1: WHEN run with DISPLAY/WAYLAND_DISPLAY unset and Interaction absent, the CLI shall produce the same report with no Qt/Interaction dependency.
- INV-2: WHEN ambient desktop config changes, the report shall stay identical and desktop config bytes shall remain unchanged.

## Implementation Notes

### 2026-12-29 — Initial implementation and patch verification

- Added optional `<CHAOS_BUILD_TOOLS>` (default `ON`) with `chaos-tools` (`src/tools/include/chaos/tools/case.h`, `src/tools/internal/case.cpp`) linking `chaos-simulation` privately and thin `chaos-headless` (`cli/main.cpp`, `cli/CMakeLists.txt`) linking only `chaos-tools`.
- Added `chaos-tools-case` and `chaos-tools-cli` (`tests/tools/case-test.cpp`, `tests/tools/cli-test.cpp`); the CLI suite decodes reports and compares them with direct typed results and `tests/simulation/fixtures.h` under the named `test-tools-simulation-fixtures` exception.
- Activated the `tools`/`cli` allowlist modules and `tools-qt-free` isolation row; updated TESTING.md, AGENTS.md, tools guide, test_guards marker checks, inventory and trusted scope.
- Quick review fixes: rejected huge finite AV whose `av * (finalFrame / framesPerSecond)` overflows during whole-case prevalidation (`invalid-av`), corrected the TESTING.md Tools gate command, and recorded full integration/desktop gate evidence in the inventory receipt.

### 2026-12-30 — Final verification at a9236915

- Final review-patched code candidate `a9236915fb2e025e8fda9a5f1516925855ffed08` passed local verification (125/125 guard fixtures, trusted T1 scope), integration check (isolation rows: simulation 7, interaction 3, tools 2, GUI 2 suites), desktop gate (15/15 both DPRs, 677.02 s), Qt-free tools gate (13/13 in 80.59 s), testing-off reference/invalid CLI smoke including huge finite AV exit 2, and build-matrix checks.
- Verified `src/config.toml` unchanged from baseline `3c296735ab8a0f81576c610ebedd01143f386a60`.

### 2026-12-30 — Follow-up quick review

- Quick review found and patched two medium issues: CLI output I/O failures now exit 2 (including a closed-pipe stdout after ignoring `SIGPIPE`) and non-UTF-8 `caseId` values are rejected before execution with `caseId: invalid-utf8`.
- Verified at candidate `9da7b5fc69b66baadc0fc527ff95cd99ddd3801a`: local verification (125/125 fixtures, trusted T1 scope), integration check (all isolation rows), desktop gate 15/15 (682.61 s), Qt-free tools gate 13/13 (60.16 s), testing-off smoke and build-matrix checks.

## Plan Change Log

## Review Triage Log

### 2026-12-29 — Review pass
- verdicts: 3 findings — high 0, medium 1, low 2, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` (quick) Huge finite AV overflowed geometry to non-finite observations and invalid JSON report — `validateCase` now rejects any initial/SetAv value whose product with final time is non-finite before execution; library and CLI negative tests added.
  - `[low]` `[patch]` (quick) `TESTING.md` referenced a nonexistent `build/chaos-headless` command above — replaced with the explicit `build/chaos-headless` configure/build/ctest command.
  - `[low]` `[patch]` (quick) Inventory T1 receipt omitted full integration and desktop gate results — recorded local verification, integration isolation rows, 15/15 desktop gate, 13/13 tools gate, testing-off smoke and build matrix results.

### 2026-12-30 — Review pass
- verdicts: 2 findings — high 0, medium 2, low 0, false 0, maybe-false 0
- findings:
  - `[medium]` `[patch]` (quick) CLI ignored stdout report and diagnostic write/flush failures, so a full disk or closed pipe exited 0 (or died by `SIGPIPE`) instead of the required I/O-failure exit 2 — verified with `> /dev/full` (exit 0) and a closed read end (signal 141); `run()` now flushes and checks `std::cout`, `main()` ignores `SIGPIPE` where defined, and `cli-test` covers `/dev/full` and closed-pipe stdout (both now exit 2).
  - `[medium]` `[patch]` (quick) Non-UTF-8 `--case-id` bytes passed through `quote()` produced invalid UTF-8 JSON with exit 0 — verified with `--case-id $'\xff'` (Python JSON decode raised `UnicodeDecodeError`); `validateCase` now rejects invalid UTF-8 `caseId` as `caseId: invalid-utf8` before execution, with library and CLI negative tests and valid UTF-8 coverage.

## Design Notes

- Report schema version `1`: `formatVersion`, `caseId`, `initial` observation, ordered `commands` (`ordinal`, command, `outcome`, `reason`, `observation`), with full snapshot fields, waves and ordered shell roles; `sourceX`/geometry use round-trip-safe classic-locale decimal formatting. Deterministic fields exclude walls/time.
- Invalid cases validate before `Simulation::create`: initial config via `simulation::validate`, SetAv finite/nonnegative, SetResolution in {2,5,10}, Advance positive; diagnostics use stable field locations (`initial.*`/`commands[i].*`) and codes (`invalid-av`, `invalid-resolution`, `invalid-count`, `invalid-command`).
- CLI `--command` tokens map only to typed commands; parse/usage errors are diagnostics with exit 2. No file I/O or env/config access exists in library or CLI.

## Verification

**Commands:**
- `cmake -S . -B build/chaos-headless -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-headless --parallel 3 && ctest --test-dir build/chaos-headless --output-on-failure --no-tests=error` -- expected: 13 suites pass including `chaos-tools-case`, `chaos-tools-cli`, guards and parameter I/O.
- Fresh testing-off build `build/chaos-headless-notests` (`-DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=OFF -DCHAOS_BUILD_GUI=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`) -- expected: product targets build and `env -u DISPLAY -u WAYLAND_DISPLAY ./build/chaos-headless-notests/chaos-headless ...` reference run exits 0, invalid input exits 2.
- Fresh GUI-on Tools-off/on and GUI-off Tools-off configure/build checks -- expected: build succeeds; tools-off has no tools suites/artifacts.
- `python3 tests/architecture/test_guards.py --root .` -- expected: all fixtures and live checks pass.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/1-1-run-one-explicit-headless-case.json` and `CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64 tests/architecture/run-integration-check.sh tests/architecture/scopes/1-1-run-one-explicit-headless-case.json` on a clean candidate -- expected: `LOCAL VERIFICATION PASSED` and `INTEGRATION CHECK PASSED` with active `tools-qt-free` row.
- `./src/compile.sh && cmake --build build/space-view --parallel 3 && CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure` on final code state -- expected: 15/15 suites pass; `git diff --exit-code 3c296735ab8a0f81576c610ebedd01143f386a60 -- src/config.toml` clean.

### Verification performed (final code candidate `a9236915fb2e025e8fda9a5f1516925855ffed08`, 2026-12-30)

- `cmake -S . -B build/chaos-headless -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-headless --parallel 3 && ctest --test-dir build/chaos-headless --output-on-failure --no-tests=error`: 13/13 passed in 80.59 s, including `chaos-tools-case`, `chaos-tools-cli` and `chaos-architecture-guards`.
- Testing-off build `build/chaos-headless-notests` (`-DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=OFF -DCHAOS_BUILD_GUI=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): configured/built with 0 tests registered; `env -u DISPLAY -u WAYLAND_DISPLAY` reference CLI exited 0 with 8 ordered command observations and independent frame 60/61/600 values; invalid `initial-av 1e308` exited 2 with empty stdout and `initial.av: invalid-av` on stderr.
- Build matrix checks: GUI-off/Tools-off built with no Tools artifacts/suites; GUI-on/Tools-off built `chaos` with no Tools artifacts; GUI-on/Tools-on built `chaos`, `chaos-tools` and `chaos-headless`.
- `python3 tests/architecture/test_guards.py --root .`: 125/125 fixtures passed.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/1-1-run-one-explicit-headless-case.json`: `LOCAL VERIFICATION PASSED` (125/125 fixtures, trusted T1 scope).
- `CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64 tests/architecture/run-integration-check.sh tests/architecture/scopes/1-1-run-one-explicit-headless-case.json`: `INTEGRATION CHECK PASSED`; `simulation-qt-free` 7 suites, `interaction-qt-free` 3, `tools-qt-free` 2, `gui-without-tools` 2; planned `source-interaction-qt-free` skipped.
- Desktop gate `./src/compile.sh && cmake --build build/space-view --parallel 3 && CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure`: 15/15 passed in 677.02 s including both offscreen DPR variants.
- `git diff --exit-code 3c296735ab8a0f81576c610ebedd01143f386a60 -- src/config.toml`: clean.

### Verification performed (follow-up review candidate `9da7b5fc69b66baadc0fc527ff95cd99ddd3801a`, 2026-12-30)

- Qt-free tools testing-on gate (`build/chaos-headless`, `-DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): 13/13 passed in 60.16 s, including `chaos-tools-case`, `chaos-tools-cli` and `chaos-architecture-guards`.
- Fresh testing-off build (`build/chaos-headless-notests-1-1-review2`, `-DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`): built with 0 tests; `env -u DISPLAY -u WAYLAND_DISPLAY` reference run exited 0 with independent frame 60/61/600 values, huge finite AV exited 2 with empty stdout and `initial.av: invalid-av`, and invalid UTF-8 `--case-id` exited 2 with empty stdout and `caseId: invalid-utf8`.
- Build matrix checks: GUI-off/Tools-off built with no Tools artifacts/suites; GUI-on/Tools-off built `chaos` with no Tools artifacts; GUI-on/Tools-on built `chaos`, `chaos-tools` and `chaos-headless`.
- `tests/architecture/run-local-verification.sh tests/architecture/scopes/1-1-run-one-explicit-headless-case.json`: `LOCAL VERIFICATION PASSED` (125/125 fixtures, trusted T1 scope).
- `CHAOS_QT_PREFIX=<repo>/build/toolchain/Qt/6.12.1/gcc_64 tests/architecture/run-integration-check.sh tests/architecture/scopes/1-1-run-one-explicit-headless-case.json`: `INTEGRATION CHECK PASSED` (simulation-qt-free 7, interaction-qt-free 3, tools-qt-free 2, gui-without-tools 2; planned source-interaction-qt-free skipped).
- Desktop gate `./src/compile.sh && cmake --build build/space-view --parallel 3 && CTEST_PARALLEL_LEVEL=1 ctest --test-dir build/space-view --output-on-failure`: 15/15 passed in 682.61 s including both offscreen DPR variants.
- `git diff --exit-code 3c296735ab8a0f81576c610ebedd01143f386a60 -- src/config.toml`: clean.

## Auto Run Result

Status: built

Summary of implemented change: Added the optional Qt-free `chaos-tools` library and thin `chaos-headless` CLI for one explicit headless case over a fresh production `Simulation`, with whole-case prevalidation (including finite-observation AV bounds and UTF-8 case IDs), versioned JSON reports on stdout, separate stderr diagnostics, 0/2 exit codes (including output I/O failures), independent fixture-backed library/process suites, activated architecture/isolation gates, documentation updates and the trusted scope record. The follow-up quick review hardened stdout failure handling and `caseId` encoding validation.

Files changed:
- `CMakeLists.txt` — added `CHAOS_BUILD_TOOLS` (default ON) and conditional Tools/CLI/test subdirectories.
- `src/tools/CMakeLists.txt`, `src/tools/include/chaos/tools/case.h`, `src/tools/internal/case.cpp` — Qt-free typed case API, validation (AV bounds, domains, UTF-8 `caseId`), fresh simulation execution, observations/classification and diagnostics.
- `cli/CMakeLists.txt`, `cli/main.cpp` — thin CLI translation, argument validation, versioned JSON serialization, stream separation, stdout failure checking, `SIGPIPE` handling and exit mapping.
- `tests/tools/CMakeLists.txt`, `tests/tools/case-test.cpp`, `tests/tools/cli-test.cpp` — library and process suites covering reference fixtures, direct-vs-CLI agreement, isolation, invalid inputs, ambient config, huge finite AV, output I/O failures and UTF-8 case IDs.
- `tests/architecture/allowlist.json`, `tests/architecture/isolation-matrix.json`, `tests/architecture/test_guards.py`, `tests/architecture/inventory.md`, `tests/architecture/scopes/1-1-run-one-explicit-headless-case.json` — activated tools/cli policy, required suites, named fixture exception, `tools-qt-free` row and receipts.
- `TESTING.md`, `AGENTS.md`, `tests/tools/TESTING.md` — build option, suite roster/counts, commands, ownership and coverage guidance.
- `_bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t1-headless/tickets/story-run-one-explicit-headless-case-result.md` — plan, triage, verification and this result.

Review findings breakdown: this follow-up quick review pass reported 2 findings — patches applied 2 (medium 2), deferred 0, rejected 0. Follow-up review recommendation: false. (Earlier initial pass: 3 findings, 3 patches — medium 1, low 2.)

Verification performed: at candidate `9da7b5fc69b66baadc0fc527ff95cd99ddd3801a`, Qt-free tools testing-on 13/13 passed (60.16 s); testing-off build/reference/invalid CLI smoke passed including huge finite AV and invalid UTF-8 exit 2; build-matrix checks passed; local verification passed (125/125 fixtures, trusted scope); integration check passed (all four isolation rows); desktop gate 15/15 passed including both DPR variants (682.61 s); `src/config.toml` unchanged from baseline.

Residual risks: none known. The final receipt/documentation commit follows the verified code candidate; per the clean-candidate rule, no full suite or integration rerun is required for that receipt-only commit.

