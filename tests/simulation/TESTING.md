---
title: "Simulation testing guide"
owner: simulation
status: active
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash); GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Simulation testing guide

**Owner:** Simulation module owner. This guide is subordinate to the Integration-owned [central index](../../TESTING.md) and references its shared rules instead of overriding them.

## Owned behaviors and files

Simulation owns space, logical time, sources, waves, run phase, AV, global N, alternation, geometry, cadence, classification, domain validation, startup decoding and application of model results. Source layout: public headers in `src/simulation/include`, approved data values in `src/simulation/values/include`, implementations in `src/simulation/internal/`; geometry and role helper declarations live privately in `src/simulation/internal/` and only `classify` is declared on the public boundary. `chaos-simulation` exports only `src/simulation/include` and `src/simulation/values/include`.

Owned test files are the six suites and shared fixture under `tests/simulation/`; `tests/simulation/CMakeLists.txt` registers the suite targets and CTest names.

## Suites and commands

| Executable | CTest case | Owned test file and scope |
| --- | --- | --- |
| `geometry-test` | `chaos-simulation` | `tests/simulation/geometry-test.cpp`: geometry matrix, clamping and oracle. |
| `roles-test` | `chaos-simulation-roles` | `tests/simulation/roles-test.cpp`: source/shell classification and independent oracles. |
| `startup-test` | `chaos-simulation-startup` | `tests/simulation/startup-test.cpp`: `parseStartup` rules, fallbacks, diagnostics and D1 parameter-definition agreement. |
| `schedule-test` | `chaos-simulation-schedule` | `tests/simulation/schedule-test.cpp`: `FrameSchedule` deadlines and virtual-time trace. |
| `state-test` | `chaos-simulation-state` | `tests/simulation/state-test.cpp`: `Simulation` lifecycle, validation, commands, immutability and D1 parameter definitions. |
| `snapshot-test` | `chaos-simulation-snapshot` | `tests/simulation/snapshot-test.cpp`: owned snapshots and `classify`. |
| `verify-parameter-definitions-io.sh` | `chaos-simulation-parameter-definitions-io` | Isolated parameter-query I/O check; requires `nm`, `strace`, Python 3 and a C++ compiler. |

Direct and focused commands after the Qt-free build (`build/chaos-core`, or `build/space-view` for the desktop build):

- `./build/chaos-core/geometry-test`, `./build/chaos-core/roles-test`, `./build/chaos-core/startup-test`, `./build/chaos-core/schedule-test`, `./build/chaos-core/state-test`, `./build/chaos-core/snapshot-test` — each plain C++ executable runs all checks in its own test file.
- `ctest --test-dir build/chaos-core -R '^chaos-simulation$' --output-on-failure` (and the matching `^chaos-simulation-roles$`, `^chaos-simulation-startup$`, `^chaos-simulation-schedule$`, `^chaos-simulation-state$`, `^chaos-simulation-snapshot$` selectors) runs one owned suite.
- During iteration, run the shared Qt-free core gate or `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` from the central index; the full desktop and Qt-free gates remain governed by the central index.

## Fixture use

- The shared fixture is `tests/simulation/fixtures.h`, owned by the Simulation test owner. Same-directory Simulation suites include it as `"fixtures.h"`; downstream interaction consumers include it as `../simulation/fixtures.h` and map its phase/role/outcome types to their aliases. It is test-only, repo-relative and calls no production helper or production include.
- Its reference trace, frame-600 endpoint counts, shell-role samples, schedule deadlines/cases, source boundaries, validation/rejection cases and reason codes are independent golden expectations; add new fixture rows only in coordination with consuming guides under the central shared-fixture gate rule.
- `schedule-test`, `state-test` and `snapshot-test` consume the shared fixture; `geometry-test`, `roles-test` and `startup-test` derive expectations independently from the specification.

## D1 parameter definitions coverage

`parameterDefinitions()` is covered by the existing Simulation suites and the registered isolated I/O check.

- `state-test` (`chaos-simulation-state`): typed public consumer enumerates the seven ordered definitions (`av`, `resolution`, `alternating_existence`, `visible_phase_duration`, `imperceptible_phase_duration`, `frame_handling`, `complementary_display`) and checks key uniqueness, type/unit/domain/scope, catalogue version `1`, shipped/fallback values and type/domain consistency; compares resolution domain `{2,5,10}` and fallback `1` with `validate`, `Simulation::create` and `SetResolution` (creation accepts `1`, runtime edit rejects `1`); compares the AV nonnegative-finite domain with valid `0`, `0.53`, `7.25` and invalid negative/NaN/infinity examples.
- `startup-test` (`chaos-simulation-startup`): compares startup definitions with `parseStartup` on the shipped file and independent valid, invalid and missing examples: shipped resolution `2` and fallback `1`, pacing `drop`/`slowdown` with `drop` fallback, alternating and complementary booleans and their independent fallbacks, and fixed duration domain `{1}` with fallback `1` where an invalid or missing duration disables alternation.

- Isolated I/O check: `./tests/simulation/verify-parameter-definitions-io.sh [build-dir]` compiles a Qt-free public reader around `parameterDefinitions()`, checks `nm -u` on `parameters.cpp.o` for I/O symbols, and runs the reader under `strace` with `CHAOS_PARAMETER_QUERY_BEGIN`/`CHAOS_PARAMETER_QUERY_END` markers, failing on any query-time file/network I/O attempt. The default build directory is `build/chaos-core`; pass `build/space-view` for the desktop build.

Focused commands: `./build/chaos-core/state-test`, `./build/chaos-core/startup-test`, or `ctest --test-dir build/chaos-core -R '^(chaos-simulation-state|chaos-simulation-startup)$' --output-on-failure`; use `build/space-view` for the desktop build. Run `./tests/simulation/verify-parameter-definitions-io.sh build/chaos-core` for the isolated I/O check (or pass `build/space-view`).

## L2 disabled-interaction parity coverage

`chaos-simulation` privately links `chaos-source-interaction` for its declared dependency closure and includes the accepted namespace-only boundary `chaos/source_interaction/boundary.h` in `src/simulation/internal/simulation.cpp`. That boundary declares only the module namespace and exposes no model, law, registry, plugin loader or callable calculation API, so the disabled-interaction reference path evaluates no model. `snapshot()` keeps the single-source `simulationGeometry` calculation authoritative and `classify` classifies the unchanged snapshot; no model branch, payload or second writer exists.

- `state-test` (`chaos-simulation-state`) owns the I2 replay check: it creates the simulation at startup AV 0, applies one explicit `SetAv(0.5)` mutation (revision offset +1), replays every `referenceTrace` step with the shifted revisions, verifies both complementary display role counts and ordered roles against independent oracles, and checks the Held endpoint (sourceX 10, 50 emitted, 30 Chosen / 20 Hidden off, 25 / 25 on), a same-frame Held AV edit, Stop and a new run retaining AV and N. Existing `checkAcceptanceTrace()` is unchanged.
- `geometry-test`, `roles-test`, `state-test` and `snapshot-test` remain the full S4 matrix evidence: frames 0…600, AV `{0, 0.5, 1, 2, 7.25}`, N `{1, 2, 5, 10}`, both flags, source/ordered waves and roles against independent fixtures/formulas with tolerance `1e-9` and zero unexplained differences.
- The unchanged `chaos-interaction-camera`, `chaos-interaction-input`, `chaos-interaction-session` and `chaos-tools-cli` suites are read-only I2/session fixture consumers run alongside the Simulation suites for replay coverage; do not edit their fixtures or assertions for L2.
- The `simulation-qt-free` isolation row stages only the Source Interaction production dependency closure alongside Simulation (`modules: ["source-interaction", "simulation"]`), with no Interaction, Tools or GUI modules, so its seven suites pass without Qt; the `interaction-qt-free`, `tools-qt-free` and `gui-without-tools` rows stage the same Source Interaction leaf alongside Simulation.

Focused commands (from the Qt-free build `build/chaos-core`; substitute `build/space-view` for the desktop build):

- `./build/chaos-core/state-test` and `ctest --test-dir build/chaos-core -R '^chaos-simulation-state$' --output-on-failure`
- `ctest --test-dir build/chaos-core -R '^(chaos-simulation|chaos-simulation-roles|chaos-simulation-state|chaos-simulation-snapshot)$' --output-on-failure`
- `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` (the Qt-free suites registered in `TESTING.md` during iteration)
- `tests/architecture/run-isolation-matrix.sh --row simulation-qt-free` (product-only build clean; seven suites pass with the staged Source Interaction closure)

Structural no-model-evaluation inspection after the Qt-free build:

- Archive symbol inspection covers every Simulation translation unit in `libchaos-simulation.a` and fails if `nm` or either archive is missing or if a forbidden symbol is found:
  ```bash
  test -f build/chaos-core/libchaos-simulation.a &&
  test -f build/chaos-core/libchaos-source-interaction.a &&
  sim_nm="$(nm -C build/chaos-core/libchaos-simulation.a)" &&
  ! grep -Fq 'chaos::source_interaction' <<<"${sim_nm}" &&
  si_nm="$(nm -C build/chaos-core/libchaos-source-interaction.a)" &&
  ! grep -Eq ' (T|W) ' <<<"${si_nm}"
  ```
- Source inspection covers every header and implementation under `src/simulation` and fails if `source_interaction` appears anywhere except the boundary include and disabled-path comment in `src/simulation/internal/simulation.cpp`:
  ```bash
  test -d src/simulation &&
  test "$(grep -RIl --include='*.h' --include='*.cpp' -F 'source_interaction' src/simulation)" = "src/simulation/internal/simulation.cpp" &&
  test "$(grep -RIn --include='*.h' --include='*.cpp' -F 'source_interaction' src/simulation | wc -l)" -eq 2 &&
  test -z "$(grep -RIn --include='*.h' --include='*.cpp' -E 'chaos::source_interaction[[:space:]]*(::|;)' src/simulation)"
  ```
  The expected two source mentions are the `chaos/source_interaction/boundary.h` include and the disabled-path comment; there is no model call, branch or second geometry source.

## Coverage boundary

- The six Simulation suites own pure simulation rules, cadence, owned snapshots, `classify`, `parseStartup`, validation, commands and immutability, including authoritative D1 `parameterDefinitions()` metadata and its agreement with startup, validation and command behavior, plus L2 disabled-interaction parity via the I2 replay and S4 matrices. Geometry, roles and startup rules are owned by their pure suites.
- Simulation tests are Qt-free plain C++ suites. They do not cover Qt event conversion, popups, painting, camera/gesture policy, the live desktop `FrameSchedule` adapter, `EmissionClock` real-timer behavior or desktop `SpaceView` wiring; those residuals are covered under the GUI and Interaction guides.
- Retained Qt adapter/render checks `geometryDesktopHelperForwardsCore` and `roleAdapterColorMapping` live in `src/gui/gui-rendering-test.cpp`; `startupDecoderLegacyParity` and `startupDecoderProbeWiring` live in `src/gui/gui-run-lifecycle-test.cpp`. See the GUI guide; the retired `src/gui/space-view-test.cpp` is replaced by topic suites and the `space-view-test` compatibility dispatcher.

## Outside-module checks

- Changing public/value headers under `src/simulation/include` or `src/simulation/values/include` requires the affected Interaction suites from [tests/interaction/TESTING.md](../interaction/TESTING.md) and an Integration decision under the central shared gate rule.
- Changing `tests/simulation/fixtures.h` requires the consuming Interaction suites and an Integration decision; the fixture owner is the Simulation test owner.
- Guard policy, exception ownership/triggers and receipts live in [tests/architecture/inventory.md](../architecture/inventory.md); run the guard entry from the central index. Do not edit the central `TESTING.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md` or global shared files from this guide.

## When to run

| Change type | Required suites or decision |
| --- | --- |
| Module-private Simulation change (for example `src/simulation/internal/`, a Simulation test file or this guide) | All six owned Simulation suites (`chaos-simulation`, `chaos-simulation-roles`, `chaos-simulation-startup`, `chaos-simulation-schedule`, `chaos-simulation-state`, `chaos-simulation-snapshot`) or the affected focused suites; run the guard entry and final gates per the central index. |
| L2 disabled-interaction parity change (`src/simulation/CMakeLists.txt`, `src/simulation/internal/simulation.cpp`, `tests/simulation/state-test.cpp`, isolation-matrix closure) | All six Simulation suites, `chaos-simulation-parameter-definitions-io`, unchanged Interaction `chaos-interaction-camera`/`chaos-interaction-input`/`chaos-interaction-session` and Tools `chaos-tools-cli` fixture consumers, the structural no-model-evaluation inspection, `tests/architecture/run-isolation-matrix.sh --row simulation-qt-free`, the guard entry, and the clean-candidate local/integration plus final desktop and Qt-free gates per the central index. |
| Shared Simulation API/value change (`src/simulation/include/**`, `src/simulation/values/include/**`) | All six Simulation suites, Interaction suites in [tests/interaction/TESTING.md](../interaction/TESTING.md), the guard entry and an Integration decision. |
| Shared-fixture change (`tests/simulation/fixtures.h`) | Simulation test owner updates the fixture, all six Simulation suites, consuming Interaction suites and an Integration decision. |
| Global shared-file change (`TESTING.md`, root CMake, `AGENTS.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, shared scripts) | Do not edit here; requires an Integration decision and central gates. |
| Documentation-only change to this guide | No runtime suite rerun is required; run the documentation parity/scope check and request an Integration decision for any shared-index change. |
