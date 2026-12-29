---
title: "Source Interaction testing guide"
owner: source-interaction
status: active
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Source Interaction testing guide

**Owner:** Source Interaction module owner. This guide is subordinate to the Integration-owned [central index](../../TESTING.md) and references its shared rules instead of overriding them.

## Owned behaviors and files

Source Interaction is the Qt-free leaf for scientific calculations on supplied values and replaceable model implementations when specified. It excludes dependencies on other Chaos modules, Qt, run state, time advancement, persistence and presentation; Simulation is its only eventual production consumer.

The target `chaos-source-interaction` is a static C++17 library that exports only `src/source-interaction/include` and has no Chaos or Qt links. The public boundary is `src/source-interaction/include/chaos/source_interaction/boundary.h`: it declares only the `chaos::source_interaction` namespace, with no model, scientific law, registry, plugin loader or fictitious payload. The private compilation unit `src/source-interaction/internal/boundary.cpp` includes the boundary so the product target builds a real archive. CMake registration is in `src/source-interaction/CMakeLists.txt` and `tests/source-interaction/CMakeLists.txt`.

Owned test files are under `tests/source-interaction/`; `tests/source-interaction/CMakeLists.txt` registers the suite.

## Suites and commands

| Executable | CTest case | Owned test file and scope |
| --- | --- | --- |
| `source-interaction-test` | `chaos-source-interaction` | `tests/source-interaction/source-interaction-test.cpp`: includes the public boundary and proves the module-local header and `chaos::source_interaction` namespace availability without other Chaos modules. |

Direct and focused commands after the Qt-free build (`build/chaos-core`, or `build/space-view` for the desktop build):

- `./build/chaos-core/source-interaction-test` builds and runs the module-local test executable from the Qt-free build.
- `ctest --test-dir build/chaos-core -R '^chaos-source-interaction$' --output-on-failure` runs the single owned suite from the Qt-free build.
- `./build/space-view/source-interaction-test` builds and runs the module-local test executable from the desktop build.
- `ctest --test-dir build/space-view -R '^chaos-source-interaction$' --output-on-failure` runs the single owned suite from the desktop build.
- `tests/architecture/run-isolation-matrix.sh --row source-interaction-qt-free` builds the target and public consumer with Qt disabled and runs only this suite (product-only `BUILD_TESTING=OFF` build plus `BUILD_TESTING=ON` suite pass).
- During iteration, use the shared iteration selector or Qt-free core gate from the central index; the full desktop and Qt-free gates remain governed by the central index.

## Coverage boundary

- `source-interaction-test` owns only the namespace-only boundary header availability, module namespace availability and independence of the Qt-free leaf target from other Chaos modules and Qt.
- The module deliberately has no model, scientific law, input/output payload, registry or behavior to test yet; approved models add their own public values and model-local suites through a separate API change.
- Reverse dependency enforcement is Integration-owned: the live allowlist policy gives Source Interaction no outgoing edge, and the architecture guard fixtures reject a reverse Source Interaction include of Simulation (`forbidden-direct-include`) and a reverse link to Simulation (`forbidden-direct-link`). The live boundary reader `tests/architecture/fixtures/current/source_interaction_boundary_reader.cpp` compiles, links and runs with only the target's declared usage root.
- The module never writes Simulation state, advances time, persists data or presents UI; those remain outside its ownership and are covered by Simulation, Interaction and GUI suites.

## Outside-module checks

- Root CMake registration, shared fixtures, central `TESTING.md`, `AGENTS.md`, allowlist, isolation matrix and inventory are Integration-controlled shared paths; do not change them from this guide without an Integration decision.
- Source Interaction must not import Simulation or any other Chaos module type or shared Simulation fixture. Shared API/value or fixture changes affect its boundary only through an Integration decision and a fresh isolation proof.
- Integration/owner acceptance for the shared root registration and the new public boundary is tracked as a pending operator action in [tests/architecture/inventory.md](../architecture/inventory.md); guard details and exception ownership live there.
- Do not add a `tests/architecture/TESTING.md`.

## When to run

| Change type | Required suites or decision |
| --- | --- |
| Module-private Source Interaction change (boundary, private source, module target/test or this guide) | Run `chaos-source-interaction` (or the affected focused checks) with no other Chaos module on its dependency closure; run the guard entry and final gates per the central index. Integration reserves root CMake registration and decides shared-policy updates. |
| Shared public boundary change (`src/source-interaction/include/**`) | Run `chaos-source-interaction`, the live source-interaction boundary reader and guard fixture suite, affected consumers (currently none; future Simulation only) and obtain an Integration decision. |
| Shared API/value change affecting the leaf | Provider and consumer module suites plus an Integration decision; Source Interaction must not acquire a reverse dependency. |
| Reverse dependency or Qt/Chaos link introduced | Not permitted; the live graph guard and reverse include/link fixtures must reject it before merge. |
| Shared-fixture change (`tests/simulation/fixtures.h`) | Source Interaction must not import Simulation types or fixtures; Simulation test owner runs the shared-fixture gate rule and Integration decides any future boundary impact. |
| Global shared-file change (`TESTING.md`, root CMake, `AGENTS.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, shared scripts) | Do not edit here; requires an Integration decision and central gates. |
| Documentation-only change to this guide | No runtime suite rerun is required; run the documentation parity/scope check and request an Integration decision for any shared-index change. |
