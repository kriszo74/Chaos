---
title: "Five-module architecture audit"
date: 2026-12-31
revision: "8b0b0ba94da2ec971f053c7f910d8e6cf3a580c9"
model: "GPT-6.3 Astra (openai/gpt-6.3-astra)"
---

# Five-module architecture audit

**Result: all five isolated builds passed.** The current production graph matches the design. One public API discrepancy and three gaps in automated enforcement remain. Resolve the Simulation helper exposure and make skipped tests visible before using the matrix for final acceptance.

Scope: production dependencies, header visibility, state ownership, build isolation and the checks that enforce them. The baseline is the [five-module architecture](../program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md#design-paradigm-and-boundaries) and the [migration verification plan](../program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md#parity-and-verification-proof). Native observations, desktop/CLI replay parity, performance comparisons and program acceptance are separate checks.

## Findings

1. **Medium — Simulation still publishes four helpers after G3.** The [header contract](../program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md#public-and-internal-headers) calls for internal geometry and role helpers after retirement of the desktop adapters. [simulation.h:4](../../src/simulation/include/chaos/simulation/simulation.h#L4) includes [snapshot.h:4–20](../../src/simulation/include/chaos/simulation/snapshot.h#L4), whose inline `classify` pulls in [roles.h](../../src/simulation/include/chaos/simulation/roles.h) and [geometry.h](../../src/simulation/include/chaos/simulation/geometry.h). C++17 probes with the Interaction and Tools implementation include roots compiled calls to `simulationGeometry`, `sourceRole`, `shellRole` and `shellRoles` through `simulation.h` alone. Current production consumers use `classify`; GUI cannot include the operation headers. Move the `classify` body and helper declarations behind the Simulation boundary, retain the public declaration and value types, and add negative consumer probes. Coordinate the change with the Simulation test owner.
2. **Medium — A skipped isolation test can count as a pass.** [isolation_matrix.py:199–215](../../tests/architecture/isolation_matrix.py#L199) checks registration names and the CTest exit code, then reports the expected count as passed. In a disposable copy, adding `set_tests_properties(chaos-source-interaction PROPERTIES SKIP_RETURN_CODE 0)` produced `***Skipped`, CTest exit 0 and a matrix `PASS` for one suite. The real configurations contained no skip or disabled properties. Validate individual test outcomes from CTest JUnit output and reject missing, duplicate, skipped or disabled cases. Add a fixture for this case.
3. **Medium — SQLite ownership lacks a guard.** The [stack contract](../program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md#stack) confines SQLite to Tools. [guard.py:1336–1371](../../tests/architecture/guard.py#L1336) handles Qt explicitly and ignores unrecognized external links. In a disposable copy, adding `target_link_libraries(chaos-simulation PRIVATE sqlite3)` passed `guard.py check`. The actual graph contains only `chaos-tools → sqlite3-runtime`. Check package targets, runtime aliases and direct library paths outside Tools, with a negative fixture and a Tools-off link check.
4. **Low — The fast guard omits the parameter I/O suite.** [allowlist.json:213–229](../../tests/architecture/allowlist.json#L213) omits `chaos-simulation-parameter-definitions-io`. Renaming its [registration](../../tests/simulation/CMakeLists.txt#L15) in a copy left `guard.py check` green; renaming `chaos-simulation-roles` failed with `missing-required-suite`. The [isolation matrix](../../tests/architecture/isolation-matrix.json#L26) already requires the I/O suite. Add it to the guard list and test that the required Qt-free names stay synchronized.

## Verified boundaries

The generated CMake graph matches the allowed production edges and is acyclic. The optional GUI → Tools edge is unused. The [allowlist](../../tests/architecture/allowlist.json) contains zero production exceptions and eight test-only exceptions, all expiring 2027-06-30.

| Consumer | Observed direct Chaos provider | Evidence |
|---|---|---|
| GUI | Interaction | [CMake](../../src/gui/CMakeLists.txt#L12); [adapter](../../src/gui/emission.cpp#L31) opens one session, [driver](../../src/gui/session-driver.cpp#L103) schedules wakeups, [view](../../src/gui/space-view.cpp#L1650) reads the published snapshot and roles. |
| Interaction | Simulation, private | [CMake](../../src/interaction/CMakeLists.txt#L10); the [façade](../../src/interaction/include/chaos/interaction/values.h#L13) shares 13 approved value types and two frame constants. [Session](../../src/interaction/internal/session.cpp#L380) owns its simulation and schedule. |
| Tools | Simulation, private | [CMake](../../src/tools/CMakeLists.txt#L38); [case](../../src/tools/internal/case.cpp#L516) and [replay](../../src/tools/internal/replay.cpp#L116) create fresh runs. Only Tools owns storage. |
| CLI adapter | Tools | [CMake](../../cli/CMakeLists.txt#L4); the only project include root is `src/tools/include`. |
| Simulation | Source Interaction, private | [CMake](../../src/simulation/CMakeLists.txt#L13); [Simulation](../../src/simulation/internal/simulation.cpp#L79) commits state and produces owned snapshots without model evaluation. |
| Source Interaction | None | [Namespace-only boundary](../../src/source-interaction/include/chaos/source_interaction/boundary.h#L9), consistent with the disabled model. |

## Verification

- `python3 tests/architecture/guard.py check --root . --allowlist tests/architecture/allowlist.json`: passed. `python3 tests/architecture/test_guards.py --root .`: 132 passed, 0 failed.
- Configured all eight combinations of `CHAOS_BUILD_GUI`, `CHAOS_BUILD_TOOLS` and `BUILD_TESTING` in fresh directories. Compared CMake Graphviz output, compiler commands, caches and CTest JSON registrations with the expected targets and suites. With testing enabled: core 12, core + Tools 16, desktop without Tools 21, combined desktop 25. With testing disabled: zero registrations in every configuration. Qt discovery was disabled in pure configurations; Tools-off caches contained no SQLite entries.
- Using actual production compiler flags from the combined build, six legal include probes compiled and 17 disallowed or inactive headers were unavailable as expected. GUI can resolve the approved Simulation value root through Interaction; the direct-include rule is enforced by the source guard.
- Fresh product-only builds of the core and the combined desktop/CLI succeeded. `readelf -d` showed Qt and no SQLite dependency for `chaos`, SQLite and no Qt dependency for `chaos-headless`. Of the five static archives, only `libchaos-tools.a` referenced SQLite symbols (`nm -C -u`). The combined build supplied the real compiler flags and archives for finding 1: the two probes also linked and executed successfully.
- A separate Tools-only consumer build used the repository staging helper with Source Interaction, Simulation, Tools and CLI, `BUILD_TESTING=OFF` and Qt discovery disabled. The reference CLI command from [TESTING.md](../../TESTING.md#L30) ran with an empty home, no display variables, GUI, Interaction, desktop config or test sources. It returned exit 0, a valid JSON report with case ID `reference`, and empty stderr.
- `CTEST_PARALLEL_LEVEL=1 tests/architecture/run-isolation-matrix.sh` returned 0 (`Isolation matrix PASSED`) on the revision above. Each row built with testing off and on. The runner reported 24 successful suites across five rows; it discards detailed CTest output on success, so the exact skip count remains unverified (finding 2). The architecture fixture suite ran separately.

| Isolation row | Product-only build | Suites reported passed |
|---|---|---:|
| `simulation-qt-free` | Clean | 7 |
| `interaction-qt-free` | Clean | 3 |
| `tools-qt-free` | Clean | 4 |
| `source-interaction-qt-free` | Clean | 1 |
| `gui-without-tools` | Clean | 9 |
