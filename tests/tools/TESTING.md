---
title: "Tools testing guide"
owner: tools
status: active
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Tools testing guide

**Owner:** Tools module owner. This guide is subordinate to the Integration-owned [central index](../../TESTING.md) and references its shared rules instead of overriding them.

## Owned behaviors and coverage boundary

Tools owns the typed explicit-case API, validation and execution over a fresh production `Simulation`, and the thin `chaos-headless` CLI that translates explicit flags/commands and serializes versioned JSON reports with separate stderr diagnostics and `0`/`2` exits. Tools excludes GUI, Qt, Interaction, live session access, duplicate physics, durable storage and implicit desktop settings.

Public surface: `src/tools/include/chaos/tools/case.h` (`Case`, `Command`, `Diagnostic`, `Observation`, `Step`, `RunResult`, `runCase`, `reportFormatVersion`), standard-library only. Implementation: `src/tools/internal/case.cpp`, linked privately to `chaos-simulation`. CLI: `cli/main.cpp` and `cli/CMakeLists.txt`, linking only `chaos-tools`. `CHAOS_BUILD_TOOLS` defaults to `ON`; `-DCHAOS_BUILD_TOOLS=OFF` omits the Tools library, CLI executable and Tools suites and requires no Tools or storage artifacts.

## Suites, files and commands

| Executable / CTest suite | File | Coverage |
| --- | --- | --- |
| `case-test` / `chaos-tools-case` | `tests/tools/case-test.cpp` | Prevalidation of initial config and command domains (stable field/code diagnostics), no commands on invalid cases, fresh `Simulation`/runId/revision per call, reference case observations, runtime outcomes, saturation, classification flags and hourglass geometry checks. |
| `cli-test` / `chaos-tools-cli` | `tests/tools/cli-test.cpp` | Reference case direct-vs-CLI equality against independent S4 fixtures (`referenceInitial`, `referenceTrace`, `referenceShellSamples`, `endpointCounts`), two fresh isolated CLI processes with identical reports, JSON schema/round-trip decoding, stream separation, invalid input exit `2` with empty stdout and no execution, unquoted quoted command forms and ambient config/HOME/XDG isolation. |

Build and run:

- Qt-free testing-on gate: `cmake -S . -B build/chaos-headless -DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-headless --parallel 3 && ctest --test-dir build/chaos-headless --output-on-failure --no-tests=error`.
- Focused suites: `ctest --test-dir build/chaos-headless -R '^chaos-tools-' --output-on-failure` or directly `./build/chaos-headless/case-test` and `./build/chaos-headless/cli-test ./build/chaos-headless/chaos-headless`.
- Testing-off product build: configure a fresh directory with `-DCHAOS_BUILD_GUI=OFF -DCHAOS_BUILD_TOOLS=ON -DBUILD_TESTING=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`, build, then run `env -u DISPLAY -u WAYLAND_DISPLAY <build>/chaos-headless ...`. The reference case exits `0`; invalid input exits `2` with diagnostics only on stderr.
- Tools-off check: a fresh configure/build with `-DCHAOS_BUILD_TOOLS=OFF` must build no `chaos-tools`, `chaos-headless` or Tools test executable/registration.
- Reference CLI invocation:
  `env -u DISPLAY -u WAYLAND_DISPLAY ./build/chaos-headless/chaos-headless --case-id reference --initial-av 0.5 --resolution 2 --alternating on --complementary-display off --command start --command "advance 60" --command "advance 1" --command pause --command "set-av 1" --command "set-resolution 5" --command resume --command "advance 539"`.

`cli-test` consumes `../simulation/fixtures.h` only as a test-only shared fixture under the named `test-tools-simulation-fixtures` exception in `tests/architecture/allowlist.json`; production Tools and CLI include no Simulation public operation headers outside `src/tools/internal/case.cpp`, and neither includes Interaction or Qt.

## Outside-module checks

- Root CMake, `tests/tools/CMakeLists.txt` registration, shared fixtures, central `TESTING.md`, allowlist, inventory and shared scripts are Integration-controlled or shared paths; coordinate changes through an Integration decision.
- The `tools-qt-free` isolation row in `tests/architecture/isolation-matrix.json` stages only Simulation, Tools and CLI, builds products with `BUILD_TESTING=OFF`, and runs `chaos-tools-case` plus `chaos-tools-cli` with Qt, Interaction, `DISPLAY` and `WAYLAND_DISPLAY` absent.
- Shared `tests/simulation/fixtures.h` changes require the Simulation owner and rerunning the Tools suites that consume it.
- Guard details, exception ownership and receipts stay in [tests/architecture/inventory.md](../architecture/inventory.md).

## When to run

| Change type | Required suites or decision |
| --- | --- |
| Tools library, CLI, CMake or this guide | `chaos-tools-case`, `chaos-tools-cli`, Qt-free `build/chaos-headless` roster/run, testing-off CLI reference/invalid smoke check, Tools-off configure/build check and `python3 tests/architecture/test_guards.py --root .`. |
| Shared API/value change affecting Tools (`src/simulation/include`, `src/simulation/values/include` or `src/tools/include`) | Provider Simulation suites, Tools suites, all affected consumer guides and an Integration decision. |
| Shared-fixture change (`tests/simulation/fixtures.h`) | Simulation suites, `chaos-tools-cli` and Interaction consumer suites; Integration decision before release. |
| Global shared-file change (`TESTING.md`, root CMake, `AGENTS.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, shared scripts) | Requires an Integration decision and central gates; do not edit from this guide without it. |
