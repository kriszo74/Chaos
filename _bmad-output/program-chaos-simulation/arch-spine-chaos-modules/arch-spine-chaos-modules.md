---
title: "Chaos: four-module architecture"
template: arch-spine
label: "Architecture Spine"
version: 1.0.0
category: delivery
status: final
created: "2026-12-27"
updated: "2026-12-28"
model: "GPT-6.3 Astra (openai/gpt-6.3-astra)"
baseline: "3cd9473"
sources:
  - AGENTS.md
  - REVIEW.md
  - TESTING.md
  - CMakeLists.txt
  - src/
  - tests/simulation/
  - _bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/epic-t3-presets/epic-t3-presets.md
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

# Chaos: four-module architecture

**Decision:** keep one C++17 codebase. The desktop and the headless runner each drive the same simulation through a typed API. The GUI receives one consistent view of the current frame through the interaction engine. Only the GUI needs Qt.

**Status · 2026-12-28:** S0–S4 are done and verified. The Qt-free [simulation core](../../../src/simulation/) is extracted. At `f4e6871`, [S4 verification](../tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/tickets/story-run-deterministic-state-and-retain-snapshots-result.md#verification-performed) passed 6/6 core and 8/8 desktop-build tests. The [owner accepted S4](../tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/epic-s4-simulation.md#notes). The [migration plan](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#initiative-order) tracks the remaining switches and their gates.

## Table of Contents

- [Context and inherited invariants](#context-and-inherited-invariants) · evidence and scope
- [Coupling radar](#coupling-radar) · baseline and remaining dependencies
- [Design paradigm and boundaries](#design-paradigm-and-boundaries) · dependency graph and owners
- [Invariants and decisions](#invariants-and-decisions) · decisions AD-12 through AD-18
- [Consistency conventions](#consistency-conventions) · units, errors and compatibility
- [Stack](#stack) · inherited toolchain
- [Structural seed and operations](#structural-seed-and-operations) · CMake, deployment and [test suites](#test-suites-by-responsibility)
- [Contract index](#contract-index) · [simulation](#simulation-api-and-time), [snapshot](#snapshot-and-emission), [interaction and GUI](#interaction-and-gui-api), [config](#startup-configuration), [tools](#presets-parameter-database-and-test-engine)
- [Capability map](#capability-map) · seven baseline epics, one continuing initiative and three new siblings
- [Explicitly deferred decisions](#explicitly-deferred-decisions) · scope limits
- [Open questions](#open-questions) · decisions needed later

## Context and inherited invariants

The [brief](../../brief-chaos-simulation/brief-chaos-simulation.md#scope) describes a research application for a small group and live presentations. The [program](../program-chaos-simulation.md#outcome) needs modules that can advance independently. The [foundation initiative](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md#invariants) defines five constraints: orthographic view without shadows (INV-1), moving first point (INV-2), distance as delay (INV-3), held endpoint (INV-4) and camera control throughout (INV-5). It specifies [qualitative success](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md#okrs). The numeric checks here come from behavior and tests; 60 Hz is a scheduling target.

Use the [glossary](../tickets/initiative-chaos-simulation/glossary.md): the **jelenpont** (current point) and **forrás** (source) are one entity. A **léthullám** (existence wave) has a geometric shell. An emission impulse spans one simulation time unit. The [foundation decisions](../tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md#invariants-and-decisions) AD-1 through AD-11 explain the delivered behavior. This spine preserves those observations and changes the future code owners, particularly the clock, view state and config readers.

**Scope change for future work.** The existing initiative continues as the simulation module owner. Three new sibling initiatives take over interaction, GUI and tools, revising the [earlier grouping](../program-chaos-simulation.md#notes) for the next round. The seven foundation epics remain historical. The term *interaction engine* here covers user input and camera/run commands. The [parked interaction research](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md#capabilities) still needs its own scientific decisions. No law for interactions between points follows from this design.

## Coupling radar

| At baseline `3cd9473` | Risk if moved as a file | Split by responsibility |
|---|---|---|
| [CMake](../../../CMakeLists.txt) puts all four source pairs in `space-view`, publicly linked to Widgets. | Even a geometry consumer requires Qt at configure time. | Define pure targets before Qt discovery. |
| [Emission declarations](../../../src/emission.h) and [implementation](../../../src/emission.cpp) mix geometry, `QColor`, five file readers, schedule and a `QObject` clock that holds `SpaceView&`. | A timer or palette dependency reaches the core. | Separate calculation, category, decoding, schedule and actual event delivery. |
| [SpaceView](../../../src/space-view.h) holds a copy of the phase and frame as well as AV, N, flags, palette, camera and popup state. [Projection and painting](../../../src/space-view.cpp) both call `simulationGeometry`. | A hit test, paint and control can observe different state. | Publish one snapshot; keep only presentation state and caches in the widget. |
| [RunControls](../../../src/run-controls.cpp) calls the clock; popups call view setters; the clock writes the view and listens for `framePainted`. | Two writers or an extra timer changes pause and Slowdown. | Route semantic inputs through one session; retain the Qt timer and paint acknowledgement at the edge. |
| [Startup](../../../src/main.cpp) also builds `chaos-session-probe`; [QTest](../../../src/space-view-test.cpp) sets synthetic frames, samples pixels and observes real timers. | Treating test helpers as a public write API defeats ownership. | Keep test adapters during migration and separate headless scenarios from widget checks. |

**Desktop at S4 (AD-12–14, AD-16):** [App and probe](../../../src/main.cpp) each read startup settings once and construct one Qt `EmissionClock`. It remains the sole live run owner until G1. The [desktop `FrameSchedule`](../../../src/emission.h) [delegates cadence](../../../src/emission.cpp) to the core. Neither executable creates a live `Simulation`. The probe still needs `QApplication` and a view, even offscreen. [SpaceView](../../../src/space-view.cpp) handles gestures and camera motion until G2. G3 removes the temporary [space-view → chaos-simulation link](../../../CMakeLists.txt).

## Design paradigm and boundaries

Target graph after G3. Arrows mean “depends on”. A return value travels back to the caller without a reverse dependency.

```mermaid
flowchart RL
    G["GUI · space-view / chaos"] --> I["Interaction · chaos-interaction"]
    I --> S["Simulation · chaos-simulation"]
    T["Tools · chaos-tools / chaos-headless"] --> S
    G --> Q["Qt 6 Widgets"]
```

| Module | Owns | Excludes |
|---|---|---|
| Simulation | One run's phase, logical frame, AV, global N, alternation, emission, geometry, pure cadence and classification, typed config rules | Qt types including `qint64`, file paths, elapsed-clock reads, camera, RGB, widgets, persistence |
| Interaction engine | One desktop `Session` containing the simulation; gesture arbitration, camera orientation and zoom, input → command mapping, orchestration of scheduling and repaint requests | Qt events, matrices, drawing, popup layout, alternate simulation state, tool storage |
| GUI | App entry point, startup file I/O, Qt event conversion, hit testing, controls, popup lifecycle, palette selection and [color pairs](../../../src/colors.cpp), preview, projection, shading, timer and paint adapters | Direct simulation calls, physics formulas, mutable camera policy, a second clock or preset database |
| Tools | Explicit scenarios, parameter catalogue and preset revisions, validation, deterministic runner, assertions, comparison, reports and CLI | GUI, Qt event loop, interaction engine, duplicate physics, automatic writes to desktop settings |

From G1, the app constructs one session per view. From T1, a tool case constructs its own simulation. Both call synchronously on their owner thread. There is no global simulation, worker thread, event bus or shared mutable object between processes. The [development model assignments](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#communication-and-decommission) apply only to engineering work.

## Invariants and decisions

### AD-12 — Enforce the dependency graph [ADOPTED]

- **Binds:** All four modules; all five invariants.
- **Prevents:** Hidden Qt dependencies and a desktop requirement for automated research.
- **Rule:** Only interaction and tools may call the simulation API in production. GUI consumes the interaction façade. Expose read-only values through that façade. Test the pure targets with Qt discovery disabled.

### AD-13 — One simulation writer

- **Binds:** Simulation, interaction, tools; motion, delay and held endpoint (INV-2–4).
- **Prevents:** Diverging phase/frame pairs and different answers in the desktop and CLI.
- **Rule:** Only `Simulation` commits run state. Publish a complete owned snapshot after a change. AV and N edits regenerate all waves at the same frame. Consumers may retain old snapshots.
- **Why:** The largest supported scene has 100 emitted shells. Owned values keep lifetime simple at that size.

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
- **Rule:** Qt resolves the physical target and consumes overlay events. Interaction resolves gestures and run intents, owns the camera and forwards domain commands. GUI presents the returned state and effects.

### AD-17 — Keep startup and experiments separate

- **Binds:** All modules; repeatable inputs for motion, delay and run length (INV-2–4).
- **Prevents:** A broken preset silently changing an experiment or AV leaking into the next app launch.
- **Rule:** Simulation owns reusable parsing and domain validation. Startup recovers independently by setting. Tools strictly validate explicit, versioned experiments before running. Only tools write their own records.

### AD-18 — Give each behavior one primary test owner [ADOPTED]

- **Binds:** All four modules and all five invariants. User decision, 2026-12-27; no product behavior changes.
- **Prevents:** Repeating the same assertion across layers while missing integration faults.
- **Rule:** Assign primary coverage to the module that owns the behavior. Derive expectations independently of the implementation under test. Retain overlap only when each check detects a distinct fault, such as a wrong shell role versus painting the right role in the wrong color. Set no test-count or layer-share quotas.

## Consistency conventions

| Concern | Contract |
|---|---|
| Names and units | English kebab-case files/targets; C++ value types in module namespaces. `Frame` is a signed 64-bit integer; `t` uses simulation units, active elapsed uses `std::chrono::nanoseconds`. AV is dimensionless. World quantities use `double`. |
| Mutation | Serialize commands in receipt order. Return `Applied`, `Unchanged` or `Rejected(reason)` synchronously. Invalid inputs leave state and schedule untouched. Only an explicit advance, an accepted Step or a due scheduled wake can move time forward. |
| Diagnostics | Use stable reason codes with field or command location, e.g. `invalid-av`, `wrong-phase`, `duplicate-key`. The GUI supplies user-facing text. The CLI keeps diagnostics separate from machine output. |
| Evolution | Public C++ source contracts ship together. Change producer, adapters and contract tests together. Version durable preset/scenario/report formats separately; reject unsupported versions explicitly. |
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
| `src/simulation/` · extracted | `chaos-simulation` static library, standard C++ headers only. Separate observable value headers from mutation and schedule APIs. |
| `src/interaction/` · proposed | `chaos-interaction` static library links simulation privately. Its public API re-exports only the core value headers it needs. Keep `Simulation` behind the session implementation. |
| `src/gui/` · proposed move | Keep `space-view` as the GUI library target, linked to interaction and Widgets. `chaos` and the test-only probe retain their entry point and config path. |
| `src/tools/` · proposed | `chaos-tools` library links simulation; `chaos-headless` links tools. Tools build independently of `BUILD_TESTING`. |

Keep the [desktop launcher](../../../src/run.sh), build directory, executable names and [startup file](../../../src/config.toml) stable. Scope Qt discovery, `qt_standard_project_setup`, automatic Qt generation and Qt Test to the GUI branch. Use ordinary CMake targets for the pure libraries and their tests. Check direct includes as well as link edges: a static library can still bring a transitive link dependency into the final binary.

Operations are local. Bound one standard run to 600 advances of one frame, 601 frame positions and 100 live shells. Stream headless cases and reports; bound batch inputs before execution. Store experiment inputs separately from disposable outputs. No remote services, production telemetry or metered runtime dependencies are required. The [verification gates](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#parity-and-verification-proof) cover both execution paths.

### Test suites by responsibility

Physically split the 9,374-line [baseline Qt suite](../../../src/space-view-test.cpp) by responsibility into separately compiled, individually runnable topic suites. Do not combine source fragments into one translation unit. Share only small test helpers. Organize Qt-free C++ suites by module and topic: simulation rules and cadence, interaction gestures and session effects, tools validation and replay. Inject virtual time for deterministic scheduling checks.

Keep the [focused function commands](../../../TESTING.md#suites-and-commands), `QFINDTESTDATA("config.toml")` lookup and adjacent `chaos-session-probe` working. Run meaningful Qt cases offscreen at default DPR and DPR 2. Retain native X11 checks and real timer, paint and load tests; virtual time cannot prove event delivery.

S0 recorded the baseline inventory and timings. At S4, [six Qt-free suites](../../../TESTING.md#test-file-layout) own geometry, roles, startup, schedule, state and snapshot checks (AD-18). Their [shared fixtures](../../../tests/simulation/fixtures.h) are test-only and independent of production helpers. Qt retains adapter, rendering and real timer checks. Tests may move, but none may be dropped until G3, T3 and the [joint desktop/CLI comparison](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#tools-gate) pass on the same revision.

The GUI owner then leads one final optimization story with all four modules. Map every proposed removal to a passing replacement before deleting any tests. Remove only verified duplicates, compare runtimes before and after, and parallelize only tests proven to run in isolation.

## Contract index

Status reflects the S4 implementation. The tables below define the target behavior.

| Contract | Owner | Consumer | Status |
|---|---|---|---|
| [Simulation and schedule](#simulation-api-and-time) | Simulation | Interaction, tools | S4 implemented [validation, commands and advancement](../../../src/simulation/simulation.h) and [pure cadence](../../../src/simulation/schedule.h). Step remains a separate proposal. |
| [Snapshot and roles](#snapshot-and-emission) | Simulation | Interaction, tools | S1 [geometry](../../../src/simulation/geometry.h), S2 [roles](../../../src/simulation/roles.h) and S4 [owned snapshots and classification](../../../src/simulation/snapshot.h) implemented (AD-13, AD-15). |
| [Session and presentation](#interaction-and-gui-api) | Interaction, GUI | Desktop | Proposed: I1 input and camera, I2 session and effects, G1–G3 desktop integration. |
| [Startup settings](#startup-configuration) | Simulation | Session, tools | S3 [decoder and diagnostics](../../../src/simulation/startup.h) implemented (AD-17). Session integration pending. |
| [Experiment records and runner](#presets-parameter-database-and-test-engine) | Tools | CLI, automated tests | Proposed T1–T3. |

**Missing API:** The [core headers](../../../src/simulation/) expose `parseStartup` and `validate`, but no `parameterDefinitions()`. This blocks deriving the [T3 catalogue](../tickets/initiative-tools/tickets/epic-t3-presets/epic-t3-presets.md#requirements) until the simulation owner supplies the definitions. Neither I1 nor T1 requires catalogue access.

**Snapshot evidence:** [Retention tests](../../../tests/simulation/snapshot-test.cpp) prove independence from subsequent mutations and producer lifetime. Consumers must treat observations as read-only; the public fields of [`Snapshot`](../../../src/simulation/snapshot.h) do not enforce this at compile time. The [wave field](../../../src/simulation/geometry.h) for `emissionIndex` below is named `emission` in C++.

### Simulation API and time

| Public operation | Result and invariants |
|---|---|
| `parameterDefinitions()` / `parseStartup(bytes or read error)` | Expose typed domains and defaults. Decode `StartupSettings` plus field diagnostics. Own no I/O. |
| `validate(config, initialAv)` / `Simulation::create(config, initialAv)` | Validate the simulation settings and initial AV; return a new simulation or field errors. A new simulation starts `Stopped` at frame 0. Desktop AV starts at 0. |
| `apply(command)` | Accepts `Start`, `Pause`, `Resume`, `Stop`, `SetAv(value)`, `SetResolution(level)` and, after its separate acceptance, `Step`. Returns outcome and revision. |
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

### Snapshot and emission

`Snapshot` is an owned, immutable observation, valid after later commands and after the producer is destroyed. It contains no borrowed memory, Qt handle, clock, camera, palette or storage path. It describes an observation, with no restore API.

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
| `Session::open(startupInput)` | Pass startup bytes or a read error to the simulation parser. Return a session, diagnostics and presentation settings. Construct exactly one simulation and one schedule. |
| `Session::dispatch(input, monotonicNow)` | Plain input values: pointer press/move/release/cancel with changed button, held-button mask, logical coordinates, hit target and drag threshold; wheel deltas; AV commit, level selection, Toggle, Stop and future Step. Return command outcome and GUI effects. |
| `Session::wake(token, now)` / `painted(token, now)` | A valid wake checks the schedule and advances any due frames. A paint acknowledgement can request the next wake. Return effects such as arm at an absolute monotonic deadline, cancel timer and request paint. Stale or repeated notifications have no effect. |
| `Session::view()` | Return the latest `FrameView`: snapshot, source and shell roles, camera orientation as a unit quaternion `(w,x,y,z)` and `log2Zoom`, preview count and display flag. A camera change updates the view without changing simulation revision. |
| GUI `present(frameView, effects)` | Apply the coherent view before notifying controls. Effects cover run start, phase change, popup request, repaint and scheduling. Use the same view for hit tests, preview, source position and shell paint. |

Qt supplies samples from a single monotonic clock. The session accumulates only Running intervals. In Drop, repaint the committed frame and arm the next deadline. In Slowdown, request paint at frame 0, on Resume and after each advance. Arm once after that frame is painted. Qt uses a precise single-shot timer on the GUI thread, with delay `max(0, deadline − now)` at the moment of arming.

Commit each session change before Qt handles its effects. Key acknowledgements by run, frame and scheduling generation; a same-frame AV, N, palette or camera repaint must neither lose a pending acknowledgement nor restart a live timer. Invalidate tokens on Pause, Stop, Held and new runs. Present the final Held frame even after a late timeout.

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
| `validate(record)` / `saveRevision(record)` / `exportRevision(id, revision)` | Reject missing, unknown, duplicate, incompatible or invalid fields. Validate the whole record before an atomic insert. Reimport of identical content is idempotent; same identity with different content fails. Preserve old revisions and round-trip typed values. |
| `run(scenario)` / `verify(scenario)` | Start from fresh state for each case. Run individual cases and ordered batches with bounded counts. Use the production `Simulation` API. Drive by explicit advances or injected virtual elapsed samples for schedule tests. Never sleep, call Qt or wait for paint. |
| `compare(expected, actual)` | Compare integers, order, phases and roles exactly; use explicit absolute tolerances for continuous quantities. Reject non-finite observations. Derive expected results from independent examples or formulas. A production helper cannot be the sole oracle. |
| `chaos-headless` | Support validation, single and batch execution, and replay from a recorded input. Emit a versioned machine-readable report and separate diagnostics. Exit `0` for success, `1` for assertion failure, `2` for invalid input or I/O failure; errors take precedence. No display, Qt installation or ambient desktop config required. |

**Repeatable acceptance case:** use AV 0.5, N=2, alternation on and complementary display off. Start, advance 60, then 1: the source role is Paired at both observations, and emission index 2 first appears at frame 61 as Chosen. Pause, set AV to 1 and N to 5: remain Paused/61 with six emitted shells. Resume and advance 539: Held/600, `sourceX=10`, 50 emitted, 30 Chosen. Repeat from the same revision and compare deterministic report fields. A deliberately wrong expected count must fail at the named checkpoint.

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

**Three new sibling initiatives.** After S4, `initiative-interaction-engine` takes over interaction extraction (I1–I2) and `initiative-tools` takes over tools (T1–T3) in parallel. `initiative-gui` takes over GUI extraction (G1–G3) after the session and presentation API pass contract tests at I2. GUI extraction does not wait on storage. Only the [final test optimization](#test-suites-by-responsibility) waits for joint proof. See [entry and exit gates](../migration-plan-chaos-modules/migration-plan-chaos-modules.md#initiative-order).

**Source traceability.** Each new sibling must include `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md` in its `sources:` frontmatter.

## Explicitly deferred decisions

| Scope | Owner and trigger |
|---|---|
| Scientific interaction hypotheses, multiple sources, rotation and a different time horizon | Research and simulation owners when an experiment specifies a law and expected observations. The single-source snapshot can then evolve with comparison fixtures. |
| New control panel, log/settings screens, GUI preset import and Step affordance | GUI and product owners before the corresponding UX work. Any new transport must preserve the dependency graph. |
| Concurrency, shared snapshot buffers, GPU rendering or alternate camera precision | Module owner after measurements show a limit and the parity matrix covers the replacement. |

## Open questions

Neither question blocks I1 or T1.

| Decision still needed | Proposed starting point | Owner and deadline |
|---|---|---|
| Which phases and increment should Step support? | [Paused only, one frame](#simulation-api-and-time). | Product owner before enabling Step in interaction or GUI. |
| How will progress on scientific interactions be judged? | Pick a falsifiable case with expected observations before implementing a hypothesis. | Research owner before opening the scientific work. |
