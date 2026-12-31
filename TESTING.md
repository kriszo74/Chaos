---
title: "Testing"
owner: integration
status: active
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Testing

Integration-owned central index and shared test contract for Chaos. Each module owns one guide and references these shared rules instead of overriding them:

- Simulation: [tests/simulation/TESTING.md](tests/simulation/TESTING.md)
- Interaction: [tests/interaction/TESTING.md](tests/interaction/TESTING.md)
- GUI: [tests/gui/TESTING.md](tests/gui/TESTING.md)
- Tools: [tests/tools/TESTING.md](tests/tools/TESTING.md)
- Source Interaction: [tests/source-interaction/TESTING.md](tests/source-interaction/TESTING.md)

## Build options

- `CHAOS_BUILD_GUI` (default `ON`) gates Qt discovery and all GUI targets (`space-view`, `chaos`, `space-view-test`, `chaos-session-probe`). With `-DCHAOS_BUILD_GUI=OFF`, the standard C++ `chaos-source-interaction`, `chaos-simulation` and `chaos-interaction` libraries and their non-Qt tests remain available.
- `CHAOS_BUILD_TOOLS` (default `ON`) gates the Qt-free Tools library and CLI: `chaos-tools`, `chaos-headless` and `tests/tools` suites. With `-DCHAOS_BUILD_TOOLS=OFF`, no Tools library, CLI executable or Tools test suite is built. Tools builds require neither Qt nor Interaction; `-DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON` keeps Qt discovery out of the configure. Tools-enabled builds require SQLite 3 (`SQLite3` CMake package or `libsqlite3.so.0` runtime fallback); Tools-off builds discover no SQLite and build no preset or storage artifacts.
- `BUILD_TESTING` (default `ON`) is independent of `CHAOS_BUILD_GUI` and `CHAOS_BUILD_TOOLS`. Qt-free builds with Tools enabled register the sixteen Qt-free tests: the nine behavior suites, `chaos-source-interaction`, `chaos-simulation-parameter-definitions-io`, `chaos-tools-case`, `chaos-tools-cli`, `chaos-tools-replay`, `chaos-tools-preset` and `chaos-architecture-guards`; `space-view` and `space-view-dpr2` require both `BUILD_TESTING=ON` and `CHAOS_BUILD_GUI=ON`. Product targets build with `BUILD_TESTING=OFF`.
- `chaos-source-interaction` is a Qt-free leaf that exports only `src/source-interaction/include` (`chaos/source_interaction/boundary.h` is the namespace-only public boundary) and has no Chaos or Qt links; its private implementation stays under `src/source-interaction/internal/`. `chaos-simulation` exports `src/simulation/include` and `src/simulation/values/include`; implementations stay under `src/simulation/internal/`. `chaos-interaction` exports the public façade root `src/interaction/include` (`chaos/interaction/{values.h,input.h,session.h}`) and the approved Simulation value root `src/simulation/values/include`; policy and implementations stay under `src/interaction/internal/`. `chaos-tools` exports only `src/tools/include` (`chaos/tools/{case.h,preset.h}`, standard-library only, covering T1 cases, T2 replay/compare/scenario-batch decoding and T3 presets), links Simulation privately and keeps implementations under `src/tools/internal/`; `chaos-headless` in `cli/` links only `chaos-tools`. Boundary rules, exceptions, fixtures and P2/P3/L1/T1/T2/T3 receipts are in `tests/architecture/inventory.md`.

## Suites and commands

- Full desktop suite (once, on the final code state): `ctest --test-dir build/space-view --output-on-failure` runs the two offscreen Qt suites and the sixteen Qt-free tests (18 total). It takes about 10–13 minutes, must run sequentially, and uses a 600000 ms foreground timeout with background continuation if it exceeds the cap; wait for the harness notification instead of polling. In a `bmad-loop` story the orchestrator's `[verify]` owns this single run after the dev session and before the story commit; dev and review sessions run only the Qt-free selector and focused selectors, and the result receipt cites the orchestrator verify log/journal. For manual work outside the loop, run it once before handoff. Do not rerun it for receipt-only or documentation-only commits.
- Iteration selector: `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` (the sixteen Qt-free tests, about 1 minute), plus focused test functions.
- Qt-free core gate: `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error`. It must succeed without Qt discovery and must include `chaos-source-interaction` and the four Tools suites (`chaos-tools-case`, `chaos-tools-cli`, `chaos-tools-replay`, `chaos-tools-preset`).
- Tools test-on/off builds: `cmake -S . -B build/chaos-headless -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-headless --parallel 3 && ctest --test-dir build/chaos-headless --output-on-failure --no-tests=error` is the Qt-free testing-on gate. For the testing-off product build use a fresh directory with `-DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`, then run `env -u DISPLAY -u WAYLAND_DISPLAY <build>/chaos-headless --case-id reference --initial-av 0.5 --resolution 2 --alternating on --complementary-display off --command start --command "advance 60" --command "advance 1" --command pause --command "set-av 1" --command "set-resolution 5" --command resume --command "advance 539"`. For T2 replay use `env -u DISPLAY -u WAYLAND_DISPLAY <build>/chaos-headless --scenario <file>`; a passing batch exits `0`, an assertion divergence exits `1` with the report on stdout and empty stderr, and invalid input or I/O failure exits `2` with diagnostics on stderr and empty stdout. A `-DCHAOS_BUILD_TOOLS=OFF` configure/build must discover no SQLite and produce no `chaos-tools`, `chaos-headless`, preset or Tools test artifacts.
- Architecture/task-scope guards: policy is `tests/architecture/allowlist.json`; `guard.py` checks graph/exports/includes/closures/references and git scope; `test_guards.py` (`chaos-architecture-guards`) runs positive/negative fixtures and the live reader/negative compile checks. Run `python3 tests/architecture/test_guards.py --root .`. Local verification is `tests/architecture/run-local-verification.sh <scope.json>`; integration is `tests/architecture/run-integration-check.sh <scope.json> [<revision>]` (also runs the isolation matrix; with `<revision>` it verifies a committed candidate in a temporary detached worktree); the standalone matrix is `tests/architecture/run-isolation-matrix.sh`. On a clean candidate, commit code and the trusted scope record first, run local verification and integration once, then make receipt/inventory/result updates as a record-only commit; do not rerun the full desktop suite or integration for that record-only commit. Detailed rules, reader/negative fixtures and receipts are in [tests/architecture/inventory.md](tests/architecture/inventory.md).
- Run a suite directly as `./build/chaos-core/<exe>` (or `./build/space-view/<exe>`), or via `ctest --test-dir build/chaos-core -R '^<ctest-name>$' --output-on-failure`.

| Executable | CTest case | Owner / scope |
| --- | --- | --- |
| `geometry-test` | `chaos-simulation` | `tests/simulation/geometry-test.cpp`: geometry matrix, clamping and oracle. |
| `roles-test` | `chaos-simulation-roles` | `tests/simulation/roles-test.cpp`: source/shell classification and independent oracles. |
| `startup-test` | `chaos-simulation-startup` | `tests/simulation/startup-test.cpp`: `parseStartup` rules, fallbacks and diagnostics. |
| `schedule-test` | `chaos-simulation-schedule` | `tests/simulation/schedule-test.cpp`: `FrameSchedule` deadlines and virtual-time trace. |
| `state-test` | `chaos-simulation-state` | `tests/simulation/state-test.cpp`: `Simulation` lifecycle, validation, commands and immutability. |
| `snapshot-test` | `chaos-simulation-snapshot` | `tests/simulation/snapshot-test.cpp`: owned snapshots and `classify`. |
| `verify-parameter-definitions-io.sh` | `chaos-simulation-parameter-definitions-io` | `tests/simulation/verify-parameter-definitions-io.sh`: isolated parameter-query I/O check; requires `nm`, `strace`, Python 3 and a C++ compiler. |
| `camera-test` | `chaos-interaction-camera` | `tests/interaction/camera-test.cpp`: private `Camera` policy and orbit/zoom oracles. |
| `input-test` | `chaos-interaction-input` | `tests/interaction/input-test.cpp`: private `InputEngine` pointer/gesture policy and phase isolation. |
| `session-test` | `chaos-interaction-session` | `tests/interaction/session-test.cpp`: public `Session` façade, dispatch, `FrameView`, virtual time and callbacks. |
| `source-interaction-test` | `chaos-source-interaction` | `tests/source-interaction/source-interaction-test.cpp`: namespace-only public boundary and module-local header availability. |
| `case-test` | `chaos-tools-case` | `tests/tools/case-test.cpp`: typed Tools case validation, fresh runs, outcomes, observations and classification. |
| `cli-test` | `chaos-tools-cli` | `tests/tools/cli-test.cpp`: independent fixture-backed direct-vs-CLI process reports, stream separation, invalid inputs and isolated environment; T2 `--scenario` reference repeats, batch isolation, wrong-checkpoint exit `1`, 256/257 and 2,048/2,049 limits, virtual drive modes, error precedence and strict-document diagnostics. |
| `replay-test` | `chaos-tools-replay` | `tests/tools/replay-test.cpp`: T2 ordered replay/compare directly through the typed API against independent formulas and shared fixtures; exact/tolerance comparison, first-divergence paths, non-finite rejection, fresh batch isolation, drive modes, limits/counters and scenario-batch decoder validation. |
| `preset-test` | `chaos-tools-preset` | `tests/tools/preset-test.cpp`: catalogue vs independent D1 expectations, strict TOML/record validation, typed round-trip, immutable store idempotence/conflict, mid-publication rollback trigger, reopen/read-only, backup/restore, exact-revision replay and public-only consumer compilation. |
| `test_guards.py` | `chaos-architecture-guards` | `tests/architecture/test_guards.py`: architecture/header/scope guard fixtures and live checks. |

- `space-view-test` is the desktop Qt `QTest` executable registered as `space-view` and `space-view-dpr2` (`QT_SCALE_FACTOR=2`). It covers geometry/config/color, popup/preview/motion/run-control/held-endpoint behavior, the session-backed input/presentation and popup topic checks, and `chaos-session-probe` process wiring. `chaos-session-probe` is built from `src/gui/main.cpp` with `CHAOS_SESSION_PROBE=1`.
- Run one desktop test function with `./build/space-view/space-view-test <function> [-platform offscreen]`; prefix `QT_SCALE_FACTOR=2` for DPR 2. Build all targets with `cmake --build build/space-view --parallel 3`.
- Native GUI checks use `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run native GUI tests sequentially on `DISPLAY=:0`, never concurrently with another app window.

## Test file layout

The central index stays at repository root; each module guide lives beside its owned suites and source layout:

- Simulation guide `tests/simulation/TESTING.md`: suites `tests/simulation/geometry-test.cpp`, `tests/simulation/roles-test.cpp`, `tests/simulation/startup-test.cpp`, `tests/simulation/schedule-test.cpp`, `tests/simulation/state-test.cpp` and `tests/simulation/snapshot-test.cpp`; shared fixture `tests/simulation/fixtures.h`; CMake `tests/simulation/CMakeLists.txt`.
- Interaction guide `tests/interaction/TESTING.md`: suites `tests/interaction/camera-test.cpp`, `tests/interaction/input-test.cpp` and `tests/interaction/session-test.cpp`; CMake `tests/interaction/CMakeLists.txt`.
- GUI guide `tests/gui/TESTING.md`: desktop Qt suites `src/gui/space-view-test.cpp`, `src/gui/session-driver-test.cpp`, `src/gui/session-input-presentation-test.cpp` and `src/gui/session-popup-test.cpp`; app/probe entry `src/gui/main.cpp`; GUI CMake `src/gui/CMakeLists.txt`.
- Tools guide `tests/tools/TESTING.md`: suites `tests/tools/case-test.cpp`, `tests/tools/cli-test.cpp`, `tests/tools/replay-test.cpp` and `tests/tools/preset-test.cpp`; CMake `tests/tools/CMakeLists.txt`; public API `src/tools/include/chaos/tools/{case.h,preset.h}`, implementations `src/tools/internal/{shared.h,case.cpp,compare.cpp,replay.cpp,scenario_document.cpp,preset_catalogue.cpp,preset_model.h,preset_model.cpp,toml.h,toml.cpp,sqlite_api.h,preset_store.cpp,preset_replay.cpp}`, CLI `cli/main.cpp`.
- Source Interaction guide `tests/source-interaction/TESTING.md`: suite `tests/source-interaction/source-interaction-test.cpp`; public boundary `src/source-interaction/include/chaos/source_interaction/boundary.h`, private implementation `src/source-interaction/internal/boundary.cpp`, CMake `src/source-interaction/CMakeLists.txt` and `tests/source-interaction/CMakeLists.txt`.
- Architecture guards and receipts: `tests/architecture/allowlist.json`, `tests/architecture/guard.py`, `tests/architecture/test_guards.py`, `tests/architecture/inventory.md` and `tests/architecture/scopes/`; architecture guide details stay in `tests/architecture/inventory.md`, not in a separate `tests/architecture/TESTING.md`.

## Shared fixtures

- `tests/simulation/fixtures.h` is a test-only, repo-relative shared fixture header (same-directory suites use `"fixtures.h"`; interaction uses `../simulation/fixtures.h`; tools uses `../simulation/fixtures.h`). It provides the reference trace, frame-600 endpoint counts, shell-role samples, schedule deadlines/cases, source boundaries, validation/rejection cases and reason codes, with no production includes or helper calls. Interaction and Tools consumers map its phase/role/outcome types to their module aliases under their named test-only exceptions; `tests/tools/cli-test.cpp` and `tests/tools/replay-test.cpp` are the named Tools fixture consumers.

## Shared gate rule

- Module-private changes run the owning module guide's "When to run" required suites (focused selectors are allowed during iteration) and the architecture guard entry `python3 tests/architecture/test_guards.py --root .` as applicable.
- Shared API/value changes (public or value headers under `src/<module>/include` or `src/<module>/values/include`) require the provider module's required suites, every affected consumer module guide's required suites and an Integration decision on cross-module gates and dependency isolation.
- Shared-fixture changes (`tests/simulation/fixtures.h`) are assigned to the Simulation test owner: run the Simulation suites, any consuming module guide's required suites and an Integration decision before release.
- Global shared-file changes (root CMake files, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md` and shared verification scripts) require an Integration decision; only Integration serializes them and no module guide overrides this central contract. Architecture guard details stay in `tests/architecture/inventory.md`; do not add `tests/architecture/TESTING.md`.
- Feature branches never edit root `AGENTS.md`, `TESTING.md` or `REVIEW.md`, or `_bmad/custom/rules.toml`; append proposed changes to `PROPOSALS.md` instead. On `main`, `bmad-project-context` adjudicates `AGENTS.md`, Integration adjudicates `TESTING.md`, `bmad-retrospective` adjudicates `REVIEW.md`, and `bmad-customize` adjudicates `_bmad/custom/rules.toml`.
- The full desktop suite (`ctest --test-dir build/space-view --output-on-failure`) and Qt-free core gate remain mandatory until separate test-optimization acceptance; module guides may not narrow, weaken or waive them. On the final code state they are required for code, CMake or test-command changes; documentation-only or receipt-only commits do not rerun the full desktop suite or integration, per the clean-candidate sequence above. Module-guide "When to run" rows name the required gates, not an extra dev-session run: in a `bmad-loop` story the orchestrator `[verify]` owns the single full desktop gate.

## Ownership and hotspot map

Each document has one owner and is changed only by its owner; changing another owner's document requires that owner's approval. Module guides are subordinate to this Integration-owned index and never override the shared rules above.

| Document / hotspot | Owner | Scope and change rule |
| --- | --- | --- |
| `TESTING.md` (this central index) | Integration | Build options, canonical gates, suite/command roster, shared fixtures, conventions, ownership map, shared gate rule and guide links. Integration serializes `main` edits; feature branches propose changes through `PROPOSALS.md`. |
| `tests/simulation/TESTING.md` | Simulation | Simulation-owned suites, files, commands, fixture use, coverage boundary and "When to run" table. |
| `tests/interaction/TESTING.md` | Interaction | Interaction-owned suites, files, commands, I1/I2 evidence mappings with Qt residuals, coverage boundary and "When to run" table. |
| `tests/gui/TESTING.md` | GUI | Current desktop Qt suite in `src/gui/space-view-test.cpp`, fresh-session fixture and parity checks, focused/DPR 2 commands, native X11 check and layout/native-change convention. |
| `tests/tools/TESTING.md` | Tools | Tools-owned library/CLI suites, files, commands, shared-fixture exception, coverage boundary and "When to run" table. |
| `tests/source-interaction/TESTING.md` | Source Interaction | Active leaf coverage boundary, suite/commands, gates and "When to run" table. |
| [tests/architecture/inventory.md](tests/architecture/inventory.md) | Integration | Authoritative guard details, exception owners/triggers and receipts; link only, never edit from a module guide. |
| `tests/simulation/fixtures.h` | Simulation test owner | Shared test-only fixture header; changes follow the shared-fixture gate rule and require rerunning consuming guides' suites. |
| `src/gui/space-view-test.cpp` | GUI | Current desktop Qt suite and retained live Qt residuals until the final optimization story. |

## Conventions

- Test oracles derive expected values from literal expectations or independently derived specification formulas, never by repeating production expressions or calling the same production helper, getter or parser under test; adapter-parity checks compare production `Session::view()` outputs against test-local oracles.
- Geometry, roles and startup rules are owned by their pure suites; Qt tests retain the independently named desktop checks against the Interaction seam (`geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity`, `startupDecoderProbeWiring`) with literal or independent oracle expectations and rendered-surface coverage.
- AD-18 ownership: `geometry-test`, `roles-test`, `startup-test`, `state-test`, `snapshot-test` and `schedule-test` own the simulation core; `EmissionClock` and real-timer checks stay in `space-view-test`. `camera-test` and `input-test` include the private Interaction policy headers; `session-test` and production consumers use the public façade only. `source-interaction-test` owns only the namespace-only Source Interaction boundary and its independent Qt-free target; future approved models add their own model-local tests. `case-test` owns typed Tools validation and run behavior; `replay-test` owns typed T2 ordered replay, comparison/tolerances, first-divergence paths, limits/counters, drive modes and scenario-batch decoding; `preset-test` owns the T3 parameter catalogue, strict TOML/record validation, immutable SQLite store, backup/restore and exact-revision replay; `cli-test` owns argument translation, versioned report serialization, exit codes, stream separation and process isolation, comparing reports with typed results and the independent shared fixtures. `space-view-test` retains the live Qt gestures, `cameraEngineParity` (the only Qt test consumer of the pure camera API, under its named test-only exception) and real timer/paint/DPR checks; the desktop app and probe open one Interaction `Session` through `EmissionClock::open`, `SessionDriver` owns the single `QChronoTimer` scheduling edge, `SpaceView` presents the attached `FrameView` with no legacy frame/phase/config writers, and desktop tests build fresh-session fixtures with test-local oracles.
- CLI and GUI adapters never include Simulation headers or call the CLI from the library; Tools library code owns validation and execution over a fresh `Simulation`, and the CLI only translates explicit arguments and serializes the typed result.
- GUI layout and native-change conventions live in `tests/gui/TESTING.md`.
