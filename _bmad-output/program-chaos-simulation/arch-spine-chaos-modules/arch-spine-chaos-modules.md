---
title: "Chaos: five-module architecture"
template: arch-spine
label: "Architecture Spine"
version: 2.0.0
category: delivery
status: final
created: "2026-12-27"
updated: "2026-12-31"
model: "GPT-6.3 Astra (openai/gpt-6.3-astra)"
baseline: "3cd9473"
inspected_revision: "0b97810188c8a219f0e9c8a4544f9def15905e4a"
sources:
  - AGENTS.md
  - REVIEW.md
  - TESTING.md
  - CMakeLists.txt
  - src/
  - tests/simulation/
  - tests/interaction/
  - tests/tools/
  - bmad-maintenance.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/
  - _bmad-output/program-chaos-simulation/tickets/initiative-tools/
  - _bmad-output/program-chaos-simulation/tickets/initiative-gui/
  - _bmad-output/brief-chaos-simulation/brief-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/program-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/tickets/tickets.toml
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/glossary.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-*/
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-*.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/plan-remove-shell-visibility-cutoff.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/deferred-work.md
---

# Chaos: five-module architecture

**Owner decision · 2026-12-28:** adopt the [five-module graph](#design-paradigm-and-boundaries) and [controlled value sharing (option B)](#public-and-internal-headers). Keep one C++17 codebase. Only GUI uses Qt. Interaction drives the live session. GUI and CLI use the same Tools library for isolated experiments. Simulation alone commits run state. Source Interaction calculates results for Simulation.

**Implementation at `9bd9fac`:** S0–S4 and I1–I2 are complete. [S4 verification](../tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/tickets/story-run-deterministic-state-and-retain-snapshots-result.md#verification-performed) at `f4e6871` passed 6/6 Qt-free and 8/8 desktop-build suites. [I2 verification](../tickets/initiative-interaction-engine/tickets/epic-i2-session/tickets/story-drive-a-coherent-session-with-virtual-time-result.md#verification) at `19ffa4c` passed 9/9 and 11/11. The [program](../program-chaos-simulation.md#notes) records owner acceptance and clearance of G1's I2 prerequisite. T1–T3, G1–G3 and the fifth module remain unimplemented. Use the [migration plan](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#initiative-order) for the new entry gates.

## Table of Contents

- [Context and inherited invariants](#context-and-inherited-invariants) · evidence and scope
- [Coupling radar](#coupling-radar) · baseline and remaining dependencies
- [Design paradigm and boundaries](#design-paradigm-and-boundaries) · dependency graph and owners
- [AI and probabilistic boundaries](#ai-and-probabilistic-boundaries) · development authority and verification
- [Invariants and decisions](#invariants-and-decisions) · decisions AD-12 through AD-23
- [Consistency conventions](#consistency-conventions) · units, errors and compatibility
- [Stack](#stack) · inherited toolchain
- [Structural seed and operations](#structural-seed-and-operations) · [headers](#public-and-internal-headers), [checks](#automated-boundary-checks), [parallel development](#parallel-development-and-write-protection), [test suites](#test-suites-by-responsibility)
- [Contract index](#contract-index) · [simulation](#simulation-api-and-time), [source interaction](#source-interaction-contract), [snapshot](#snapshot-and-emission), [interaction and GUI](#interaction-and-gui-api), [config](#startup-configuration), [tools](#presets-parameter-database-and-test-engine)
- [Capability map](#capability-map) · historical behavior and future ownership
- [Explicitly deferred decisions](#explicitly-deferred-decisions) · scope limits
- [Open questions](#open-questions) · decisions needed later

## Context and inherited invariants

The [brief](../../brief-chaos-simulation/brief-chaos-simulation.md#scope) describes a research application for a small group and live presentations. The [program](../program-chaos-simulation.md#outcome) needs modules that can advance independently. The [foundation initiative](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md#invariants) defines five constraints: orthographic view without shadows (INV-1), moving first point (INV-2), distance as delay (INV-3), held endpoint (INV-4) and camera control throughout (INV-5). It specifies [qualitative success](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md#okrs). The numeric checks here come from behavior and tests; 60 Hz is a scheduling target.

Use the [glossary](../tickets/initiative-chaos-simulation/glossary.md): the **jelenpont** (current point) and **forrás** (source) are one entity. A **léthullám** (existence wave) has a geometric shell. An emission impulse spans one simulation time unit. The [foundation decisions](../tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md#invariants-and-decisions) AD-1 through AD-11 explain the delivered behavior. This spine preserves those observations and changes the future code owners, particularly the clock, view state and config readers.

**Scope.** Keep AD-1–11 and the seven foundation epics as the behavioral record. In particular, preserve the clock and state observations in AD-3–4 as ownership moves to Simulation and Interaction. Preserve the single-source reference case, startup, camera and popup behavior through the migration. The [parked research](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md#capabilities) concerns physical interactions between sources. User input belongs to Interaction, including clicks on the source. The architecture reserves a separate owner for research without choosing a law.

## Coupling radar

| At baseline `3cd9473` | Risk if moved as a file | Split by responsibility |
|---|---|---|
| [CMake](../../../CMakeLists.txt) puts all four source pairs in `space-view`, publicly linked to Widgets. | Even a geometry consumer requires Qt at configure time. | Define pure targets before Qt discovery. |
| [Emission declarations](../../../src/emission.h) and [implementation](../../../src/emission.cpp) mix geometry, `QColor`, five file readers, schedule and a `QObject` clock that holds `SpaceView&`. | A timer or palette dependency reaches the core. | Separate calculation, category, decoding, schedule and actual event delivery. |
| [SpaceView](../../../src/space-view.h) holds a copy of the phase and frame as well as AV, N, flags, palette, camera and popup state. [Projection and painting](../../../src/space-view.cpp) both call `simulationGeometry`. | A hit test, paint and control can observe different state. | Publish one snapshot; keep only presentation state and caches in the widget. |
| [RunControls](../../../src/run-controls.cpp) calls the clock; popups call view setters; the clock writes the view and listens for `framePainted`. | Two writers or an extra timer changes pause and Slowdown. | Route semantic inputs through one session; retain the Qt timer and paint acknowledgement at the edge. |
| [Startup](../../../src/main.cpp) also builds `chaos-session-probe`; [QTest](../../../src/space-view-test.cpp) sets synthetic frames, samples pixels and observes real timers. | Treating test helpers as a public write API defeats ownership. | Keep test adapters during migration and separate headless scenarios from widget checks. |

**Desktop after I2:** [App and probe](../../../src/main.cpp) each read startup settings once and construct one Qt `EmissionClock`. It remains the sole live run owner until G1. The [desktop `FrameSchedule`](../../../src/emission.h) [delegates cadence](../../../src/emission.cpp) to the core. Neither executable creates a live `Simulation`. The probe still needs `QApplication` and a view, even offscreen. [SpaceView](../../../src/space-view.cpp) handles gestures and camera motion until G2. G3 removes the temporary [space-view → chaos-simulation link](../../../src/gui/CMakeLists.txt).

| Post-P3 layout | Impact and required follow-up |
|---|---|
| [Simulation](../../../src/simulation/CMakeLists.txt) exports only `src/simulation/include` and the approved value root `src/simulation/values/include`; [Interaction](../../../src/interaction/CMakeLists.txt) exports only its façade root `src/interaction/include` and that same Simulation value root. | Unrelated and internal headers stay unreachable. Keep include-root and resolved-path checks green for parallel T1/G1 work. |
| [Session](../../../src/interaction/include/chaos/interaction/session.h) hides the live instance behind `Impl`; its public closure re-exports approved values under `chaos::interaction` names through [values.h](../../../src/interaction/include/chaos/interaction/values.h), while Simulation operations live outside that value closure. | Preserve I2 behavior through the P3 façade; G1–G3 still switch GUI consumers. Also check forward declarations such as [RunPhase](../../../src/run-controls.h). |
| [Tools](../../../src/tools/CMakeLists.txt) and [its tests](../../../tests/tools/CMakeLists.txt) have placeholders. Only the desktop test links Interaction in the GUI branch. | T1 must deliver a library boundary. G1 must wire the actual app and probe. Graph permission alone adds no runtime behavior. |
| The current [advance and snapshot implementation](../../../src/simulation/internal/simulation.cpp) can jump to a frame and derive geometry from the current inputs. | Preserve this reference path. Revisit intermediate steps and history before introducing a model that depends on previous states. |

## Design paradigm and boundaries

Arrows list **all permitted direct production dependencies between Chaos components**. The graph is acyclic. Every unlisted edge is forbidden. An enabled feature uses only the edges it needs. Data returned to a caller does not create a reverse dependency.

```mermaid
flowchart TD
    G["GUI"] --> I["Interaction"]
    G --> T["Tools"]
    C["CLI"] --> T
    I --> S["Simulation"]
    T --> S
    S --> SI["Source Interaction"]
```

| Module | Owns | Excludes |
|---|---|---|
| Simulation | Space, logical time, sources, waves, run phase, AV, global N, alternation, geometry, cadence, classification, domain validation, startup decoding and application of model results | Qt, wall-clock reads, camera, RGB, persistence |
| Interaction | One desktop `Session`, gestures, semantic keyboard and run commands, camera, scheduling orchestration and repaint requests | Qt events, drawing, popup layout, alternate simulation state, tool storage |
| Tools | Test engine, catalogue, immutable presets, experiment validation, execution, evaluation, comparison and reports | GUI, Qt, Interaction, live session access, duplicate physics, implicit desktop settings |
| GUI | App, startup I/O, Qt events, hit testing, controls, focus, popups, [palette](../../../src/colors.cpp), preview, projection, shading, timer and paint adapters; later parameter editing, experiments and results through Tools | Direct Simulation or Source Interaction API access, physics, camera policy, a second clock or database access |
| Source Interaction | Scientific calculations on supplied values; replaceable model implementations when specified | Dependencies on other Chaos modules, Qt, run state, time advancement, persistence and presentation |

The CLI is a thin executable inside Tools. Its only direct Chaos dependency is the Tools library. From G1 the app constructs one session per view. From T1 each experiment constructs a fresh simulation. Calls are synchronous on their owning thread. No global simulation, event bus or shared mutable run object is required. The [development model assignments](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#communication-and-decommission) apply only to engineering work.

## AI and probabilistic boundaries

Agents work on repository changes only. The runtime has no AI dependency. An agent may propose an API change or supply test evidence. Deterministic checks enforce the graph and scope, and the designated owner approves exceptions. A successful automated run cannot replace a required human native GUI check or authorize a scientific law. Keep implementation, verification and integration authority separate as described in [parallel development](#parallel-development-and-write-protection).

## Invariants and decisions

### AD-12 — Enforce the dependency graph [ADOPTED]

- **Binds:** All five modules and the CLI; INV-1–5. Amended 2026-12-28.
- **Prevents:** Hidden Qt dependencies and a desktop requirement for automated research.
- **Rule:** Enforce the [direct dependency graph](#design-paradigm-and-boundaries) on includes, declarations, calls and build targets. Only Interaction and Tools may call Simulation. Only Simulation may call Source Interaction. GUI consumes Interaction and optionally Tools. CLI consumes Tools. Only GUI may require Qt.

### AD-13 — One simulation writer

- **Binds:** Simulation, Interaction, Tools and Source Interaction; motion, delay and held endpoint (INV-2–4).
- **Prevents:** Diverging phase/frame pairs and different answers in the desktop and CLI.
- **Rule:** Only `Simulation` commits state for its run, including any accepted model result. Publish a complete owned snapshot after a change. In the reference model, AV and N edits regenerate all waves at the same frame. Consumers may retain old snapshots.
- **Why:** The single-source reference scene has at most 100 emitted shells. Owned values keep lifetime simple at that size.

### AD-14 — Separate time from wakeups

- **Binds:** Simulation, interaction, GUI and tools; held endpoint and continuous control (INV-4–5).
- **Prevents:** Counting paused wall time, skipping Slowdown frames, or requiring a painter to run a scenario.
- **Rule:** Simulation defines frame advancement and the pure schedule. The desktop session supplies active time and handles paint acknowledgements. Qt supplies monotonic samples and wakeups. Tools can advance explicitly without sleeping.

### AD-15 — Separate emission from appearance

- **Binds:** Simulation, interaction, GUI and tools; view, motion and delay (INV-1–3).
- **Prevents:** Hidden shells disappearing from the model and a palette change altering geometry.
- **Rule:** Keep every positive-radius shell. A pure core query assigns semantic display roles. Only the GUI maps roles to colors, visibility on screen and shading. Classification never changes the snapshot.

### AD-16 — Keep input policy outside widgets

- **Binds:** GUI and interaction; view, held endpoint and camera control (INV-1, INV-4–5).
- **Prevents:** A popup press turning into orbit, a camera move advancing time or a second set of run transitions.
- **Rule:** Qt resolves the physical target and consumes overlay events. GUI handles widget focus, text editing, Tab and popup dismissal. Interaction resolves gestures and semantic keyboard actions for simulation or camera control, owns the camera and forwards domain commands. GUI presents the returned state and effects. I2 supports pointer, wheel and semantic commands; this rule adds no shortcut.

### AD-17 — Keep startup and experiments separate

- **Binds:** All modules; repeatable inputs for motion, delay and run length (INV-2–4).
- **Prevents:** A broken preset silently changing an experiment or AV leaking into the next app launch.
- **Rule:** Simulation owns startup decoding and domain validation. Startup recovers independently by setting. Tools strictly validates explicit, versioned experiments before running. Only Tools writes experiment records. GUI uses the same Tools operations as the CLI. Reading a preset never changes startup settings or a live run.

### AD-18 — Give each behavior one primary test owner [ADOPTED]

- **Binds:** All five modules and INV-1–5. Extends the 2026-12-27 test ownership decision.
- **Prevents:** Repeating the same assertion across layers while missing integration faults.
- **Rule:** Assign primary coverage to the module that owns the behavior. Derive expectations independently of the implementation under test. Retain overlap only when each check detects a distinct fault, such as a wrong shell role versus painting the right role in the wrong color. Set no test-count or layer-share quotas.

### AD-19 — Share approved values through façades [ADOPTED]

- **Binds:** All modules, especially the I2 `FrameView` and startup result; INV-1–5. Owner selected option B on 2026-12-28.
- **Prevents:** Leaking callable APIs through value headers or duplicating every observation solely to cross a boundary.
- **Rule:** Only an approved public façade may re-export a named set of owned data types. Keep declarations of operations, writers and internal types out of their include closure. Consumers include the façade and treat received observations as read-only. Follow the [header contract](#public-and-internal-headers).
- **Why:** The single value definition preserves I2 and avoids conversion drift. Changes to a shared value require downstream review even when no function signature changes.

### AD-20 — Keep model calculations independent

- **Binds:** Simulation and Source Interaction; INV-2–4.
- **Prevents:** A reverse dependency, a hidden second writer or a research assumption changing a reference run.
- **Rule:** Simulation adapts its state to the model's read-only input values. Source Interaction returns a result. Simulation validates the result before committing any change. The [no-interaction path](#source-interaction-contract) must preserve the reference behavior.

### AD-21 — Use one experiment API

- **Binds:** GUI, CLI, Tools, Interaction and Simulation; INV-2–5.
- **Prevents:** Diverging GUI and CLI results or a batch modifying the desktop session.
- **Rule:** Both adapters call the [typed Tools API](#presets-parameter-database-and-test-engine). A case owns a fresh simulation. Only an explicit user action can request a supported live change through `Session`. Tools never receives the live instance.

### AD-22 — Verify the graph automatically

- **Binds:** All production and test targets; INV-1–5.
- **Prevents:** Undeclared dependencies hidden by broad include roots, relative paths or static linking.
- **Rule:** Run [boundary checks](#automated-boundary-checks) on each change and again on the integrated revision. Fail on forbidden access, cycles, missing required tests or a negative fixture that unexpectedly passes.

### AD-23 — Assign one writer per change

- **Binds:** All worktrees, shared infrastructure and public contracts; INV-1–5.
- **Prevents:** Concurrent changes to the same API, accidental cross-module edits and a worker approving its own exception.
- **Rule:** Declare the owner and allowed paths before a story starts. Require approval for shared paths and contract changes. Check the actual change against the authorized scope before commit and integration. Apply the [parallel development rules](#parallel-development-and-write-protection).

## Consistency conventions

| Concern | Contract |
|---|---|
| Names and units | English kebab-case files/targets; C++ value types in module namespaces. `Frame` is a signed 64-bit integer; `t` uses simulation units, active elapsed uses `std::chrono::nanoseconds`. AV is dimensionless. World quantities use `double`. |
| Mutation | Serialize commands in receipt order. Return `Applied`, `Unchanged` or `Rejected(reason)` synchronously. Invalid commands leave state and schedule untouched. Only the driver or a due wake can request `advance`. **Step** remains a separate proposal. |
| Diagnostics | Use stable reason codes with field or command location, e.g. `invalid-av`, `wrong-phase`, `duplicate-key`. The GUI supplies user-facing text. The CLI keeps diagnostics separate from machine output. |
| Evolution | Public C++ source contracts ship together. Record affected consumers, compatibility, tests and rollback before changing a contract. Version durable preset/scenario/report formats separately; reject unsupported versions explicitly. |
| Identity | Start both counters at zero. Increment the session-local run number on `Start` and the state revision once per applied mutation, including a multi-frame advance. Unchanged and rejected commands preserve both counters. A frame number alone repeats across runs and same-frame edits. |

## Stack

| Technology | Retained constraint | Evidence |
|---|---|---|
| C++ and CMake | C++17, CMake ≥ 3.21, target-scoped `cxx_std_17` | [Current build](../../../CMakeLists.txt), [CMake compile features](https://cmake.org/cmake/help/v3.21/manual/cmake-compile-features.7.html) |
| Qt | Existing Qt 6.12.1 package request; Widgets for the desktop, Test for Qt suites | [Build script](../../../src/compile.sh), [Qt timer semantics](https://doc.qt.io/qt-6/qchronotimer.html) |
| Presets (T3) | Local SQLite database and versioned TOML import/export; scope both dependencies to tools | [Preset contract](#presets-parameter-database-and-test-engine) |
| Tests | CTest, existing Qt Test suites, plain C++ executables for non-Qt contracts | [Testing conventions](../../../TESTING.md#suites-and-commands) |

## Structural seed and operations

| Source area and status | Target rule |
|---|---|
| `src/source-interaction/` · planned | `chaos-source-interaction` has no other Chaos dependency. Its only production consumer is Simulation. |
| `src/simulation/` · S4 complete | `chaos-simulation` static library. Keep model integration private and separate observable value headers from commands, queries and schedule APIs. |
| `src/interaction/` · I2 complete | `chaos-interaction` static library links Simulation privately. Keep `Simulation` behind `Session::Impl`. Export only approved values through the façade. |
| `src/tools/` · CMake placeholder | `chaos-tools` privately uses Simulation and owns any SQLite/TOML dependencies. `chaos-headless` in `cli/` links only Tools. Both build independently of `BUILD_TESTING`. |
| `src/gui/` · CMake exists, desktop sources still in `src/` | Keep `space-view` as the GUI library. Link Interaction and Widgets, plus Tools only for enabled experiment features. `chaos` and the test-only probe retain their entry point contract and config path. Move GUI files separately from behavior switches. |

Keep the [desktop launcher](../../../src/run.sh), build directory, executable names and [startup file](../../../src/config.toml) stable. Scope Qt discovery, `qt_standard_project_setup`, automatic Qt generation and Qt Test to the GUI branch. Use ordinary CMake targets for the pure libraries and their tests. Check direct includes as well as link edges: a static library can still bring a transitive link dependency into the final binary.

Operations are local. The reference run covers 600 one-frame advances, 601 frame positions and at most 100 live shells. Stream headless cases and reports; bound batch inputs before execution. Store experiment inputs separately from disposable outputs. No remote services, production telemetry or metered runtime dependencies are required. The [verification gates](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#parity-and-verification-proof) cover both execution paths.

### Public and internal headers

Use `src/<module>/include/chaos/<module>/` for approved public headers, `src/<module>/internal/` for private headers and implementation, and `tests/<module>/` for its suites. A module with no external API needs no public header. Export each required include root on its owning CMake target. Keep `internal/` private. Never export the repository root or all of `src/`.

| Surface | Permitted contents and consumers |
|---|---|
| Simulation observation values | The I2 set is `Frame`, `RunPhase`, `SourcePhase`, `WaveGeometry`, `Snapshot`, `SourceRole`, `ShellRole`, `Classification`, `FrameHandling`, `SimulationConfig`, `DisplaySettings`, `StartupSettings` and `StartupDiagnostic`. Their definitions live intact in data-only headers under `src/simulation/values/include/chaos/simulation/values/`. |
| Simulation operations | `validate`, `Simulation`, commands, `classify`, `parseStartup`, `FrameSchedule` and future `parameterDefinitions()` are available only to approved direct consumers. Keep geometry and role helpers internal once the temporary desktop adapters retire. Move the current inline `classify` out of the data-only surface. |
| Interaction façade | Expose `Session`, input values, results, effects, tokens and `FrameView`. Re-export just the listed Simulation values needed by this contract, using Interaction names where the GUI must name a type. Keep camera policy and gesture implementation behind the façade for production GUI code. |
| GUI and CLI consumers | Include only their direct providers' approved headers. No direct Simulation include, forward declaration, namespace access or helper call, even when a value header is reachable transitively. GUI may read `view.snapshot` and `view.roles`. CLI receives Tools records. |
| Tools and Source Interaction | Tools exposes typed experiment requests, results and diagnostics. Storage handles, parsers and runner internals stay private. Source Interaction defines its own model-facing values when required; it imports no Simulation types. |

Give the value subset a separate public include root: `src/simulation/values/include` carries the data-only headers under `chaos/simulation/values/`, apart from the operational headers under `src/simulation/include/chaos/simulation/`. `chaos-simulation` exports both roots, and Interaction propagates only the approved value root without exposing the operational root. The value root belongs to Simulation. The direct-include check still applies to GUI even if the compiler can resolve a value header.

`Snapshot` fields are currently writable in a local copy. The guarantee is ownership and absence of a path back to live state. Retaining or editing a copy cannot change the producer. Keep data-only headers free of callable domain logic, mutable aliases to live objects and implementation includes. Adding a re-export requires the same approval as a new API.

### Automated boundary checks

Maintain one version-controlled allowlist of module paths, targets, direct edges, exported headers and any temporary exceptions. Keep architecture checks and negative fixtures under `tests/architecture/`. The integration owner controls the policy. Evaluate the policy against the following evidence:

1. **Configure:** check direct target links, exported usage requirements, source ownership and include roots. Reject cycles, unknown production targets, foreign implementation sources and Qt discovery, autogeneration or linkage for pure targets. Distinguish a static library's final transitive link closure from direct API permission.
2. **Compile:** compile each public header as a consumer with only declared usage requirements. Check direct includes and compiler-resolved dependencies, including relative paths and symlinks. Check forbidden qualified references and forward declarations as well as includes. Reject internal headers in any public include closure and operational declarations in the shared value closure. A path check alone cannot detect `classify` exposed by `snapshot.h`.
3. **Prove isolation:** build each target and run its own tests with only its declared dependency closure. Include GUI with Tools disabled, Tools with Qt and Interaction absent, GUI with Tools enabled when supported, and the four Qt-free modules with Qt discovery disabled. Require the expected suite names. Keep `BUILD_TESTING` independent of product targets.
4. **Test the checker:** require rejection for a forbidden link, a cycle, a GUI import of a Simulation value header, a transitive operation leak, a relative include of another module's internal header, a reverse model dependency and Qt in a pure target. A legal `FrameView` reader must compile. Report the offending target, source, resolved destination and rule.

**Temporary desktop exception.** Freeze the GUI-owned bridge at `9bd9fac`: [main.cpp](../../../src/main.cpp) startup decoding, [emission.h](../../../src/emission.h) and [emission.cpp](../../../src/emission.cpp) adapters, [space-view.cpp](../../../src/space-view.cpp) source roles, [run-controls.h](../../../src/run-controls.h) phase declaration and the [GUI target link](../../../src/gui/CMakeLists.txt). Allow mechanical header relocation under review. Reduce this list at each switch and require zero production exceptions at G3. No new direct GUI operation or Simulation writer is permitted.

Test-only exceptions name specific fixtures and consumers; they grant no production access. For example, [the Qt parity suite](../../../src/space-view-test.cpp) currently checks Simulation helpers and I1 policies. Preserve the assertions in explicit test targets when the production bridge disappears. Keep the independent [S4 fixtures](../../../tests/simulation/fixtures.h) outside production include paths.

### Parallel development and write protection

Use one feature branch, worktree and private build directory per active stream. Each module owner writes its own `src/<module>/`, `tests/<module>/` and local CMake files. GUI owns the legacy desktop sources and Qt suite until moved. The integration owner serializes root CMake edits, boundary policy, shared verification scripts and common documentation. Test documentation follows the same ownership: `TESTING.md` is the Integration-owned central index and shared contract, while each module owns its `tests/<module>/TESTING.md` guide and does not override the central shared contract; integration guard details remain in `tests/architecture/inventory.md`. Assign shared fixture changes to their owner. Reserve `DISPLAY=:0` for one native check at a time across worktrees.

| Control | Enforcement and limitation |
|---|---|
| Story scope | Compare the task's recorded base with committed, staged, unstaged and new paths, including both sides of renames and deletions. Permit only declared sources, tests and specific story evidence. Reject unauthorized edits before commit and again on the merge candidate. Read scope from the trusted base or approved task record. |
| API changes | The provider proposes the change and lists affected consumers, semantics, compatibility, tests and rollback. Obtain provider and affected consumer approval before implementation; architectural changes also require the architecture owner. One integrator coordinates the merge. Add compatible support first, migrate consumers, then remove old access after caller and recovery proof. |
| Local and remote checks | Put the deterministic checks in version control. Invoke them from each worktree's local bmad-loop verification and from a required integration check. Local policy files are ignored by Git. At inspection the local gates covered desktop build, CTest and ticket trace; no tracked CI workflow, `CODEOWNERS` or protected GitHub `main` was present. |
| Write prevention | Worktrees isolate checkouts. Path checks detect edits. [CODEOWNERS](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/about-code-owners) can route reviews with protected branch rules. None prevents a local write. For strict prevention use distinct OS identities with directory ACLs or a sandbox exposing only authorized writable paths, with Git integration outside the worker. |

The current worktrees share one filesystem owner. That owner can reverse permission changes. A local `bwrap` read-only trial failed during namespace setup. Before claiming write isolation, demonstrate that a worker can build and write its own evidence but cannot modify, replace or delete protected files, alter the policy or write through shared Git metadata. Keep this hardening separate from the mandatory change checks.

### Test suites by responsibility

Physically split the 9,374-line [baseline Qt suite](../../../src/space-view-test.cpp) by responsibility into separately compiled, individually runnable topic suites. Do not combine source fragments into one translation unit. Share only small test helpers. Organize Qt-free C++ suites by module and topic: simulation rules and cadence, interaction gestures and session effects, tools validation and replay. Inject virtual time for deterministic scheduling checks.

Keep the [focused function commands](../../../TESTING.md#suites-and-commands), `QFINDTESTDATA("config.toml")` lookup and adjacent `chaos-session-probe` working. Run meaningful Qt cases offscreen at default DPR and DPR 2. Retain native X11 checks and real timer, paint and load tests; virtual time cannot prove event delivery.

S0 recorded the baseline inventory and timings. The [nine Qt-free suites at I2](../../../TESTING.md#test-file-layout) cover geometry, roles, startup, schedule, state, snapshot, camera, input and session. Their [shared fixtures](../../../tests/simulation/fixtures.h) are test-only and independent of production helpers. Qt retains adapter, rendering and real timer checks. Source Interaction owns model-local tests; Simulation owns parity when interactions are disabled and any future application of model results. Tests may move, but none may be dropped until G3, T3 and the [joint desktop/CLI comparison](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#tools-gate) pass on the same revision.

The GUI owner then leads one final optimization story with all module owners. Map every proposed removal to a passing replacement before deleting any tests. Remove only verified duplicates, compare runtimes before and after, and parallelize only tests proven to run in isolation.

## Contract index

Status reflects `9bd9fac`. The tables below distinguish implemented contracts from work still required.

| Contract | Owner | Consumer | Status |
|---|---|---|---|
| [Simulation and schedule](#simulation-api-and-time) | Simulation | Interaction, tools | S4 implemented [validation, commands and advancement](../../../src/simulation/include/chaos/simulation/simulation.h) and [pure cadence](../../../src/simulation/include/chaos/simulation/schedule.h). Step remains a separate proposal. |
| [Snapshot and roles](#snapshot-and-emission) | Simulation | Interaction, tools | S1 [geometry](../../../src/simulation/include/chaos/simulation/geometry.h), S2 [roles](../../../src/simulation/include/chaos/simulation/roles.h), S4 [owned snapshots](../../../src/simulation/values/include/chaos/simulation/values/snapshot.h) and [classification](../../../src/simulation/include/chaos/simulation/snapshot.h) implemented (AD-13, AD-15). |
| [Session and presentation](#interaction-and-gui-api) | Interaction | GUI | I1 [input](../../../src/interaction/include/chaos/interaction/input.h) and [camera](../../../src/interaction/internal/camera.h), I2 [session and effects](../../../src/interaction/include/chaos/interaction/session.h) implemented. P3 façade isolation complete; G1–G3 desktop integration pending. |
| [Startup settings](#startup-configuration) | Simulation | Interaction | S3 [decoder](../../../src/simulation/include/chaos/simulation/startup.h) used by [Session::open](../../../src/interaction/internal/session.cpp). G1 switches both app and probe. |
| [Experiment records and runner](#presets-parameter-database-and-test-engine) | Tools | CLI, GUI, tests | T1–T3 planned. Graph permission for GUI is effective now; product integration follows parity. |
| [Model calculation](#source-interaction-contract) | Source Interaction | Simulation only | Boundary accepted; structural follow-up required. Physical inputs, outputs and laws deferred. |

**Missing API:** The [core headers](../../../src/simulation/) expose `parseStartup` and `validate`, but no `parameterDefinitions()`. A Simulation follow-up must supply and test the definitions before the [T3 catalogue](../tickets/initiative-tools/tickets/epic-t3-presets/epic-t3-presets.md#requirements). T1, T2 and G1 do not require catalogue access.

**Snapshot evidence:** [Retention tests](../../../tests/simulation/snapshot-test.cpp) prove independence from subsequent mutations and producer lifetime. Consumers must treat observations as read-only; the public fields of [`Snapshot`](../../../src/simulation/values/include/chaos/simulation/values/snapshot.h) do not enforce this at compile time. The [wave field](../../../src/simulation/values/include/chaos/simulation/values/geometry.h) for `emissionIndex` below is named `emission` in C++.

### Simulation API and time

| Public operation | Result and invariants |
|---|---|
| `parameterDefinitions()` (planned before T3) / `parseStartup(bytes, readFailed)` (S3) | Expose typed domains and defaults. Decode `StartupSettings` plus field diagnostics. Own no I/O. |
| `validate(config, initialAv)` / `Simulation::create(config, initialAv)` | Validate the simulation settings and initial AV; return a new simulation or field errors. A new simulation starts `Stopped` at frame 0. Desktop AV starts at 0. |
| `apply(command)` | Accepts `Start`, `Pause`, `Resume`, `Stop`, `SetAv(value)` and `SetResolution(level)`. Returns outcome, revision and any rejection reason. Step requires separate acceptance. |
| `advance(frames)` | Driver operation while Running. Positive integer count, saturate at 600 without overflow. Reaching 600 commits Held in the same update. A driver cannot set an arbitrary phase or seek backwards. |
| `snapshot()` / `classify(snapshot, complementaryDisplay)` | Return read-only state and, separately, a source role plus one ordered role per shell. |
| `FrameSchedule::due(frame, activeElapsed)` / `nextDeadline()` | Pure C++ cadence policy. Returns the number of frames due and tracks the next slot. The authoritative frame stays in the simulation. |

| Current phase | Toggle maps to | Result | Automatic time |
|---|---|---|---|
| Stopped | Start | Running, frame 0, new run | Start schedule |
| Running | Pause | Paused at last committed frame, including 0 | Freeze active elapsed |
| Paused | Resume | Running at the same frame | Continue excluding the pause |
| Held | Start | Running, frame 0, new run | Reset schedule |

`Stop` from any phase returns Stopped/0 and clears emitted geometry. Stop and new runs retain AV, N, palette and camera. Explicit phase commands outside their valid source phases are rejected; repeated Stop at rest is unchanged. `SetAv` accepts finite nonnegative values. `SetResolution` accepts 2, 5 or 10. Either edit works in every phase. Both preserve the deadline, frame and phase.

For active time `a` in nanoseconds since the schedule base, `slot = floor(60a / 10⁹)` and `deadline(s) = ceil(s · 10⁹ / 60)` ns. Start with base frame 0 and next slot 1. An early wake returns zero due frames; the caller rearms without calling `advance`. On a due slot, Drop targets `min(baseFrame + slot, 600)`; Slowdown advances exactly one frame. In either mode, next slot becomes `slot + 1`. Preserve rational arithmetic and avoid multiplication overflow. Pause retains the fractional slot. Stop, Held and Paused disarm the timer.

**Step proposal, separate from parity work:** one explicit Step while Paused advances one frame and remains Paused, except `599 → 600 → Held`. Reject in other phases. Resume after a step rebases the schedule at the stepped frame, with the next deadline one frame later and Drop relative to that base. Repeated steps need no timer. The planned headless driver can use `Start` plus `advance(1)` independently of this product decision.

### Source Interaction contract

The fifth module is a Qt-free leaf. The first implementation milestone establishes the target, public boundary, independent test and a verified no-interaction path. Keep the existing single-source calculation as the default. Do not require a fictitious model, empty payload, dynamic plugin loader or model registry to run it.

| Stage | Owner | Contract |
|---|---|---|
| No interaction | Simulation | Skip model evaluation. The same inputs produce the same phases, frames, revisions, source, ordered waves and roles as S4. Require the existing matrix and I2 replay to pass. Later this mode must also support multiple sources without coupling. |
| Prepare input, once a model is approved | Simulation | Adapt the required observations to the public input values defined by Source Interaction. Pass no `Simulation`, mutable alias, callback into the run or borrowed state that the model can retain. |
| Calculate | Source Interaction | Read the supplied values and return a result or explicit failure to the caller. A model can be replaced inside this module without changing the callers above Simulation. No reverse include, link or control of time. |
| Apply | Simulation | Validate before committing. A failed calculation or invalid result cannot partially change the run or publish a successful revision. Only Simulation publishes the next snapshot. |

Before enabling a history-dependent law, the research and Simulation owners must settle the meaning of multi-frame `advance`, Drop, same-frame edits and replay against approved examples. Rendering cadence alone cannot determine scientific integration steps. No model evaluation occurs in `view()`, painting or report formatting.

### Snapshot and emission

`Snapshot` is an owned observation treated as read-only, valid after later commands and after the producer is destroyed. It contains no borrowed memory, Qt handle, clock, camera, palette or storage path. It has no restore API. The following fields and formulas describe the verified single-source model only.

| Field | Meaning |
|---|---|
| `runId`, `revision`, `phase`, `frame` | Local identity, publication order, `Stopped / Running / Paused / Held`, integer 0…600. `t = frame / 60.0` is derived. |
| `av`, `resolution`, `alternating`, `sourcePhase` | Effective AV and N, fixed 1/1 alternation enabled or disabled, current visible or complementary phase. |
| `sourceX` | `AV · t` along +x; y and z are zero for the current model. |
| `waves[]` | Increasing `emissionIndex k`, `emissionTime e = k/N`, `centerX = AV · e`, `radius = t − e`. N belongs to this snapshot. |

Include a shell exactly when `k ≥ 0` and `60k < N · frame`. Count `ceil(N · frame / 60)`; an impulse has `N+1` samples including both endpoints, with shared indices stored once. The zero-radius sample never enters the vector. A new AV recomputes every center; a new N resamples the complete history. The oldest shell stays at the origin. A renderer may traverse in reverse order without reordering the snapshot.

| Alternating | Complementary display | Source role | Shell role for `i = floor(k/N)` |
|---|---|---|---|
| Off | Either | Chosen | All Chosen |
| On | Off | Chosen on even `floor(frame/60)`, Paired on odd | Chosen for even `i` or `k % N == 0`; otherwise Hidden |
| On | On | Same phase rule | Even `i` Chosen, odd `i` Paired; an integer boundary belongs to its starting impulse |

At frame 60 the source has switched phase and the shell at `e=1` has radius zero. At frame 61 that boundary enters the geometry. At frame 600 the source is Chosen. These three observations catch different off-by-one errors.

### Interaction and GUI API

| Public surface | Input and output |
|---|---|
| `Session::open(bytes, readFailed)` | Decode startup once. Return settings and diagnostics, plus a session with exactly one simulation and one schedule on success. A read error uses fallbacks; creation failure leaves the optional session empty. |
| `Session::dispatch(input, monotonicNow)` | Plain input values: pointer press/move/release/cancel with changed button, held-button mask, logical coordinates, hit target and drag threshold; wheel deltas; AV commit, level selection, Toggle and Stop. Return outcome, revision, reason and effects. Step is outside I2. |
| `Session::wake(token, now)` / `painted(token, now)` | A valid wake checks the schedule and advances any due frames. A paint acknowledgement can request the next wake. Return effects such as arm at an absolute monotonic deadline, cancel timer and request paint. Stale or repeated notifications have no effect. |
| `Session::view()` | Return the latest `FrameView`: snapshot, source and shell roles, camera orientation as a unit quaternion `(w,x,y,z)` and `log2Zoom`, preview count and display flag. A camera change updates the view without changing simulation revision. |
| GUI presentation adapter (G1–G2) | Apply the coherent view before notifying controls. Effects cover run start, phase change, popup request, repaint and scheduling. Use the same view for hit tests, preview, source position and shell paint. |

Qt supplies samples from a single monotonic clock. The session accumulates only Running intervals. In Drop, repaint the committed frame and arm the next deadline. In Slowdown, request paint at frame 0, on Resume and after each advance. Arm once after that frame is painted. Qt uses a precise single-shot timer on the GUI thread, with delay `max(0, deadline − now)` at the moment of arming.

Commit each session change before Qt handles its effects. Key acknowledgements by kind, run, frame and scheduling generation; a same-frame AV, N, palette or camera repaint must neither lose a pending acknowledgement nor restart a live timer. Invalidate tokens on Pause, Stop, Held and new runs. Present the final Held frame even after a late timeout. Preserve the I2 monotonic high-water mark, saturation and cancellation of in-flight gestures on applied Start or Stop.

| Input boundary | Preserve during extraction |
|---|---|
| Pointer | GUI resolves the projected 24×24 logical-pixel source box and intercepts popup/control presses. With left held, a background drag orbits immediately. A source drag starts at Qt's supplied Manhattan-distance threshold. A left release below threshold on the source requests its popup only if the press also hit it. A right press on the scene, including the source, requests resolution. |
| Camera | Orbit about the origin: axis `(dy, dx, 0)`, angle `0.5° · length(delta)`, pre-multiply and normalize. Wheel uses vertical angle then pixel fallback, ignores zero and clamps `log2Zoom` to `[-12,12]` at 960 delta units per doubling. All phases accept camera input. |
| AV and N | Slider sends `value/20` over 0…5. Enter commits a finite nonnegative decimal, including `0.53` and `7.25`; only the slider saturates at 5. Invalid edits revert. Level 1 remains visible as fallback and unavailable for selection. |
| Projection and paint | Orthographic, fixed light `(4,6,8)`, no shadows, background `(3,5,12)`. Scale `60 · 2^log2Zoom / DPR` logical pixels per world unit; source diameter 6 physical pixels. Draw translucent shells at 20% opacity, newest first, lit per center. Retain covering surfaces when their rim leaves the viewport. |
| Palette and preview | GUI owns 10 colors, reciprocal pair `(index+5)%10`, default Turquoise/Coral. Roles differ only by color. Invalidate shading by light and color. Show 3–5 chosen-color circles at 65% opacity only for Stopped/0, independent of N and zoom. |
| Popups | Keep placement, focus, keyboard, accessibility and draft text in Qt. Both popups can stay open through natural Held. Run controls dismiss both. Escape targets one. Preserve the [source](../tickets/initiative-chaos-simulation/ux-source-preview.md), [resolution](../tickets/initiative-chaos-simulation/ux-resolution-increase.md), [colors](../tickets/initiative-chaos-simulation/ux-colors.md) and [alternation](../tickets/initiative-chaos-simulation/ux-alternating-existence.md) UX contracts. |

### Startup configuration

The desktop opens [src/config.toml](../../../src/config.toml) once per process startup, without write-back or hot reload. The Qt-free decoder returns `StartupSettings`: `SimulationConfig` (effective N and the validated alternation group), `FrameHandling` (pacing) and `DisplaySettings` (preview count and complementary flag). The latter travel to the GUI through `Session`; they do not enter geometry.

| Key | Shipped | Accepted meaning | Missing, invalid or duplicate |
|---|---|---|---|
| `frame_handling` | `"drop"` | Quoted `drop` or `slowdown` | Drop |
| `preview_count` | `4` | Integer 3…5 | 4 |
| `resolution` | `2` | Integer 2, 5 or 10 | Baseline 1 |
| `alternating_existence` | `true` | Exact bare `true` enables only with both durations valid | Alternation off |
| `visible_phase_duration` | `1` | Numeric value exactly 1 | Alternation off |
| `imperceptible_phase_duration` | `1` | Numeric value exactly 1 | Alternation off |
| `complementary_display` | `false` | Exact bare `true` enables; stored independently of alternation | False |

Preserve the current flat key/value subset: strip comments and whitespace, recognize bare or quoted keys, ignore unknown keys and lines without exactly one `=`. Integer fields reject quoted numbers, leading zeroes and trailing junk. Duration fields accept numeric `1`, `1.0`, `01` and `1e0`; quoted `"1"` fails. A duplicate affects only its setting or the three-key alternation group. A read error discards partial input and uses all fallbacks. Keep the independent complementary flag even if alternation is off. AV and palette index start at zero on every ordinary launch. A preset never overrides desktop startup implicitly.

### Presets, parameter database and test engine

The parameter database is a local collection of parameter definitions and named, immutable input sets. Store the experiment's effective values so a past run remains interpretable after a default changes.

**Shared API from T1.** A C++ consumer can submit an explicit typed case and receive a typed result or diagnostics without invoking the CLI. T2 extends that API with replay and comparison. T3 adds catalogue and revision operations. The CLI translates command-line input, emits reports from Tools and maps results to process exit codes. GUI displays results and owns the editing experience. Neither adapter duplicates validation, runs physics or accesses the database directly. Test the library independently and compare adapter output with the same case.

**Live session isolation.** Loading, saving or running an experiment cannot mutate a desktop session. If a later screen offers “apply”, GUI may submit only explicitly selected, supported commands to Interaction. Reject unsupported live changes without silently editing startup files. Define the UX and execution strategy for long-running work before enabling it in the desktop.

**Decision (2026-12-27, author):** Tools stores preset revisions in SQLite. Publish each complete revision in one transaction with a unique `(preset ID, revision)` identity. A build with tools disabled must work without SQLite or a preset parser. The tools build remains Qt-free.

Exchange each preset revision as **versioned TOML**. The document carries the preset format version, catalogue version, identity and complete typed settings described below. Validate the entire document before publication. Reject unsupported versions and malformed records without applying desktop defaults. Compare decoded values for reimports so comments and key order do not affect identity. Keep the desktop [startup configuration](#startup-configuration) and the independently versioned scenario and report formats unchanged.

**Migration handoff completed (2026-12-27, `bmad-agent-architect`):** The [migration plan](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#tools-gate) applies the author's SQLite and versioned TOML decision. T3 follows T2 and verifies transactional recovery, strict import and replay in a fresh database.

```mermaid
erDiagram
    ParameterDefinition ||--o{ ParameterValue : validates
    PresetRevision ||--|{ ParameterValue : contains
    PresetRevision ||--o{ Scenario : initializes
    Scenario ||--|{ Checkpoint : expects
    Scenario ||--o{ RunReport : produces
```

| Record | Minimum logical data and rules |
|---|---|
| Parameter definition | Stable key, type, unit, domain, scope (simulation, pacing, observation), shipped value and fallback where applicable, catalogue version. Derive constraints from `parameterDefinitions()`. Labels and search metadata belong to tools. |
| Preset revision | Format version, stable preset ID, positive revision, name, catalogue version, complete typed initial settings: AV, resolution, alternation and fixed durations, handling and complementary observation flag. Represent fallback 1 as an explicit baseline case. Exclude preview, palette, camera, current frame and widget state. |
| Scenario | Version, case ID, exact preset revision or embedded equivalent, one drive mode (explicit advances or virtual elapsed samples), ordered commands and observations, expected values and tolerances. Use command ordinal as the primary order so multiple changes at one frame are unambiguous. |
| Run report | Format version, case and preset identity, resolved values, build/revision identifier, ordered command outcomes, checkpoint expected/actual values, tolerance, pass/fail and first divergence. Keep measured wall time outside deterministic comparisons. |

| Tools API | Acceptance requirement |
|---|---|
| `catalogue()` / `list()` / `get(id, revision)` | Query definitions and saved sets by stable identity. Missing revisions fail explicitly. Opening the catalogue must work without the GUI. |
| `validate(record)` / `saveRevision(record)` / `importRevision` / `exportRevision(id, revision)` | Reject missing, unknown, duplicate, incompatible or invalid fields. Validate the whole record before an atomic insert. Reimport of identical content is idempotent; same identity with different content fails. Preserve old revisions and round-trip typed values. |
| `run(scenario)` / `verify(scenario)` | Start from fresh state for each case. Enforce [T2 limits](../tickets/initiative-tools/tickets/epic-t2-scenarios/epic-t2-scenarios.md#requirements) before executing any case: 256 cases per batch and 2,048 operations per case. Use the production `Simulation` API. Drive by explicit advances or injected virtual elapsed samples for schedule tests. Never sleep, call Qt or wait for paint. |
| `compare(expected, actual)` | Compare integers, order, phases and roles exactly; use explicit absolute tolerances for continuous quantities. Reject non-finite observations. Derive expected results from independent examples or formulas. A production helper cannot be the sole oracle. |
| `chaos-headless` | Support validation, single and batch execution, and replay from a recorded input. Emit a versioned machine-readable report and separate diagnostics. Exit `0` for success, `1` for assertion failure, `2` for invalid input or I/O failure; errors take precedence. No display, Qt installation or ambient desktop config required. |

**Repeatable acceptance case:** use AV 0.5, N=2, alternation on and complementary display off. Start, advance 60, then 1: the source role is Paired at both observations, and emission index 2 first appears at frame 61 as Chosen. Pause, set AV to 1 and N to 5: remain Paused/61 with six emitted shells. Resume and advance 539: Held/600, `sourceX=10`, 50 emitted, 30 Chosen. Repeat from the same revision and compare deterministic report fields. A deliberately wrong expected count must fail at the named checkpoint.

The [S4 reference trace](../../../tests/simulation/fixtures.h) starts with AV 0.5. Desktop `Session::open` starts with AV 0. Set AV to 0.5 before Start in the desktop comparison. This adds one applied mutation. Compare domain observations across drivers and check revision counters within each driver; advancing several frames in one command also changes the number of commits.

## Capability map

| Foundation evidence | Preserved contract | Future owners | Decisions |
|---|---|---|---|
| [Space view](../tickets/initiative-chaos-simulation/tickets/epic-space-view/epic-space-view.md) · CAP-1 | Projection, light, orbit, zoom | Interaction, GUI | AD-15–16 |
| [Point emission](../tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md) · CAP-2 | Fixed emission centers, radius and [visible surfaces](../tickets/initiative-chaos-simulation/plan-remove-shell-visibility-cutoff.md) | Simulation, GUI | AD-13, AD-15 |
| [Run control](../tickets/initiative-chaos-simulation/tickets/epic-run-control/epic-run-control.md) · CAP-3 | Two cadence modes, bounded run | Simulation, interaction, GUI | AD-13–14 |
| [Source preview](../tickets/initiative-chaos-simulation/prd-epic-source-preview/prd-epic-source-preview.md#requirements) · CAP-7 | Moving source, pause, Held, same-time AV | Simulation, interaction, GUI | AD-13–16 |
| [Colors](../tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md#requirements) · CAP-10 | Session-only reciprocal palette | GUI | AD-15, AD-17 |
| [Resolution](../tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md#requirements) · CAP-9 | Immediate global resampling and fallback | Simulation, interaction, GUI | AD-13, AD-16–17 |
| [Alternating existence](../tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md#requirements) · CAP-8 | Schedule, gaps, boundaries and paired roles | Simulation, GUI, tools as verifier | AD-13, AD-15 |

**Continuing simulation ownership.** [`initiative-chaos-simulation`](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md) stays open as the simulation module owner. Its seven foundation epics remain the historical baseline. Its extraction epics S0–S4 are complete.

**Migration ownership.** [Interaction](../tickets/initiative-interaction-engine/initiative-interaction-engine.md) retains I1–I2 and owns façade isolation. [Tools](../tickets/initiative-tools/initiative-tools.md) owns T1–T3. [GUI](../tickets/initiative-gui/initiative-gui.md) owns G1–G3 and the final test optimization. The new Source Interaction initiative is proposed for structural work only. Its future research scope derives from parked CAP-4. Keep CAP-6 multiple sources with Simulation and distinguish CAP-5 future UI from desktop parity.

**Source traceability.** Each new sibling must include `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md` in its `sources:` frontmatter. Preserve closed epics and their evidence. Record new work through Sofia's program replan.

**Migration handoff · 2026-12-28 · `bmad-agent-architect`.** Apply the owner's five-module graph and controlled value sharing decision to [the existing Migration Plan](../migration-plan-chaos-modules/migration-plan-chaos-modules.md). Record I1–I2 as complete. Stage AD-19–23 checks and the no-interaction boundary, preserve independent T1/G1 starts after the shared prerequisites, gate T3 on parameter definitions, and retain joint proof before and after the test split. Include the Sofia replan proposal there. Keep new screens and scientific implementation outside parity.

## Explicitly deferred decisions

| Scope | Owner and trigger |
|---|---|
| GUI experiment screens, parameter editing, preset application and result presentation | GUI and product owners after the existing desktop and Tools migration. Specify UX and responsiveness before adding controls. Preserve the Tools-disabled desktop. |
| 1. Source twist (*csavarodás*) | Simulation owner after migration, once the author supplies behavior and examples. No formula or representation is assumed here. |
| 2. Multiple sources with interactions disabled | Simulation owner after twist. Define identity, per-source observations and compatibility with the single-source snapshot before changing the contract. |
| 3. Scientific interaction models | Research owner after uncoupled multiple sources. Specify laws, model inputs and outputs, expected observations and failure handling before implementing them in Source Interaction. |
| New control panel, log/settings screens, Step, different time horizon or automated parameter searches | Product and research owners when separately requested. Keep the reference endpoint and bounded runner until then. |
| Concurrency, shared snapshot buffers, GPU rendering or alternate camera precision | Module owner after measurements show a limit and the parity matrix covers the replacement. |

## Open questions

These decisions do not block boundary work, T1 or G1.

| Decision still needed | Proposed starting point | Owner and deadline |
|---|---|---|
| Which phases and increment should Step support? | [Paused only, one frame](#simulation-api-and-time). | Product owner before enabling Step in interaction or GUI. |
| How will progress on scientific interactions be judged? | Pick a falsifiable case with expected observations before implementing a hypothesis. | Research owner before opening the scientific work. |
