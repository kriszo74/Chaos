---
title: "Chaos: incremental migration to four modules"
template: migration-plan
label: "Migration Plan"
version: 1.0.0
category: risk-and-ops
status: final
created: "2026-12-27"
updated: "2026-12-28"
model: "GPT-6.3 Astra (openai/gpt-6.3-astra)"
baseline: "3cd9473"
sources:
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - _bmad-output/brief-chaos-simulation/brief-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/program-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/tickets/tickets.toml
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/deferred-work.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/
  - _bmad-output/program-chaos-simulation/tickets/initiative-tools/tickets/
  - _bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g1-session-switch/
  - _bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-test-optimization/epic-test-optimization.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-test-optimization/tickets/story-optimize-cross-module-test-coverage-and-execution.md
  - AGENTS.md
  - TESTING.md
  - REVIEW.md
  - CMakeLists.txt
  - src/
  - tests/simulation/
---

# Chaos: incremental migration to four modules

## Table of Contents

- [Summary](#summary) · [initiative order](#initiative-order)
- [Scope and blast radius](#scope-and-blast-radius) · live consumers and baseline
- [Parity and verification proof](#parity-and-verification-proof) · [desktop](#desktop-gate), [test inventory](#test-inventory-and-timings), [behavior](#behavior-gates), [native GUI](#native-gui-gate), [Qt-free build](#qt-free-build-gate), [tools](#tools-gate)
- [Rollback and point of no return](#rollback-and-point-of-no-return) · stop and recovery rules
- [Coexistence and backfill](#coexistence-and-backfill) · adapter lifetime and data
- [Cutover sequence](#cutover-sequence) · [core](#simulation-core), [interaction and GUI](#interaction-and-gui), [tools](#tools), [final test optimization](#final-test-optimization), [new behavior](#new-behavior)
- [Communication and decommission](#communication-and-decommission) · model assignments and completion
- [Open questions](#open-questions) · decisions and evidence due

## Summary

**Status · 2026-12-28:** S0–S4 are [done and verified](#scope-and-blast-radius). The Qt-free simulation core is available to interaction and tools. The desktop [FrameSchedule adapter](../../../src/emission.h) [delegates to the core](../../../src/emission.cpp); Qt `EmissionClock` remains the sole live run owner until G1. The [architecture spine](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#contract-index) distinguishes implemented and proposed contracts.

Switch the desktop to the engine in small steps, then remove the transitional interfaces. Keep `chaos`, both offscreen suites and `chaos-session-probe` working at every merge.

**User decision, 2026-12-27:** apply [one primary test owner per behavior (AD-18)](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#invariants-and-decisions) from S0. Only after joint desktop/CLI parity may GUI lead the mandatory suite split and retire proven duplicates. Repeat the joint proof before accepting the migration.

**Release rule:** each change has one owner, one authoritative implementation per responsibility and a recorded green predecessor. A failed gate stops the affected change. The existing app remains available throughout; there is no production data conversion or planned outage. Durable tool data introduces a separate compatibility obligation.

### Initiative order

**Continuing ownership.** The [program](../program-chaos-simulation.md) retains the [existing initiative](../tickets/tickets.toml). [`initiative-chaos-simulation`](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md) stays open as the simulation module owner. Its seven foundation epics remain the historical baseline. Its five extraction epics S0–S4 are complete.

**Three new siblings.** The interaction, tools and GUI initiatives take over their respective extraction work under the same program. Each must include `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md` in its `sources:` frontmatter. This plan creates no tickets and changes no active initiative.

```mermaid
flowchart LR
    S["1 · Simulation core<br/>S0–S4"] --> I["2a · Interaction engine<br/>I1–I2"]
    S --> T["2b · Tools<br/>T1–T3"]
    I --> G["3 · GUI integration<br/>G1–G3"]
    G --> J["G3 + T3 + joint proof<br/>Same revision"]
    T --> J
    J --> O["4 · GUI-led test optimization<br/>Repeat joint proof"]
```

| Start | Initiative and outcome | Extraction epics | Entry condition | Exit proof |
|---|---|---|---|---|
| 1 | `initiative-chaos-simulation` — reproducible Qt-free run and snapshot | S0–S4 | Current desktop baseline recorded at S0 | S4: app uses extracted rules; standalone core tests, state transitions and snapshot fixtures pass. |
| 2a | `initiative-interaction-engine` — normalized input, run intents, camera and scheduling policy | I1–I2 | S4 public API and fixtures | I2: session returns coherent views and effects under scripted events, including delayed and stale callbacks. |
| 2b | `initiative-tools` — headless test engine, presets and parameter database | T1–T3 | S4 public API and fixtures | T3: replay from a saved revision in a fresh process without Qt; invalid data cannot damage older revisions. |
| 3 | `initiative-gui` — Qt controls, popups and rendering driven through the session | G1–G3 | I2 tested façade and camera values | G3: desktop parity, native checks and final dependency graph; legacy write paths removed. |
| 4 | `initiative-gui` with all module owners | [Test optimization](../tickets/initiative-gui/tickets/epic-test-optimization/epic-test-optimization.md) | Recorded G3, T3 and joint proof on one revision | Separate runnable suites, reconciled coverage, measured timings and repeated joint proof. |

Tools and interaction can start together. For a single implementer, deliver the core, interaction, GUI and tools in that order; the first headless case can run immediately after S4. Maintenance of the working Qt app continues during all four initiatives. Coordinate shared build-file edits through the core owner and retest after merging concurrent changes. No initiative needs a finished research model.

**Entry check · 2026-12-28.** The [program record](../program-chaos-simulation.md#notes) confirms independent starts. The [S4 fixtures](../../../tests/simulation/fixtures.h) supply test expectations only; the production dependency is `chaos-simulation`.

| Work | Architectural verdict | Evidence and remaining dependency |
|---|---|---|
| [I1 input and camera](../tickets/initiative-interaction-engine/tickets/epic-i1-input-camera/tickets/story-replay-pointer-input-and-camera-motion.md#verification) | Ready | [S0 input traces](../tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-result.md#actual-input-event-traces) cover gestures and camera motion. `referenceInitial` and `referenceTrace` supply all four phases and revisions for checking that camera input leaves simulation state unchanged. |
| [T1 headless case](../tickets/initiative-tools/tickets/epic-t1-headless/tickets/story-run-one-explicit-headless-case.md#verification) | Ready | [Validation, creation, commands and advances](../../../src/simulation/simulation.h) plus [snapshot classification](../../../src/simulation/snapshot.h) support the explicit case. `referenceTrace`, `referenceShellSamples` and `endpointCounts` cover frames 60/61, both paused edits and Held/600 (50 emitted, 30 Chosen). The [missing parameter definitions](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#contract-index) affect the T3 catalogue only. |
| [G1 desktop switch](../tickets/initiative-gui/tickets/epic-g1-session-switch/tickets/story-run-the-desktop-through-the-session.md#notes) | Blocked on I2 | The [tested session façade](../tickets/initiative-interaction-engine/tickets/epic-i2-session/tickets/story-drive-a-coherent-session-with-virtual-time.md#verification) is pending: coherent `FrameView` with camera values, timer and paint effects in both modes, and stale callback handling. |

**Recommendation for up to four workstreams:** Start I1 and T1 independently. Use spare capacity for isolated core verification and desktop maintenance while G1 waits. Give each stream a separate Git worktree and private build directories per configuration. Have the core owner integrate shared [CMakeLists.txt](../../../CMakeLists.txt) edits one at a time and rerun the applicable gates on the merged revision. Reserve `DISPLAY=:0` exclusively across worktrees for each [native GUI gate](#native-gui-gate); close the app before running native tests.

## Scope and blast radius

| Baseline dependency | What changes | What must survive |
|---|---|---|
| [CMake project](../../../CMakeLists.txt), [compile](../../../src/compile.sh) and [run](../../../src/run.sh) scripts | Split the `space-view` static library by responsibility; make Qt discovery conditional. | Normal configure/build launches the same `chaos` binary from `build/space-view`. Preserve the existing GUI library target name. |
| [emission.h](../../../src/emission.h) and [emission.cpp](../../../src/emission.cpp) | Extract frame math, emission, classification, startup rules and run transitions. | Keep compatible reader/helper entry points until all callers move. `QColor`, Qt timers and `SpaceView&` stay at the Qt edge. |
| [space-view.h](../../../src/space-view.h), [space-view.cpp](../../../src/space-view.cpp), [controls](../../../src/run-controls.cpp) and [palette](../../../src/colors.cpp) | Move gesture and camera policy to interaction; render one published frame. | Preserve source hit testing, color/AV feedback, popup interaction, accessibility, projection, repaint order and held state. |
| [main.cpp](../../../src/main.cpp) and [config.toml](../../../src/config.toml) | Pass startup input through a single decoder. | Keep `CHAOS_CONFIG_PATH`, probe-only `CHAOS_SESSION_PROBE=1`, its argument/output contract and the seven shipped keys. No automatic persistence. |
| [Qt suite](../../../src/space-view-test.cpp) | Add independent contract tests by module and topic. Split the legacy suite in the final story. | Preserve focused case selection, `QFINDTESTDATA("config.toml")`, the adjacent probe executable, object names, timer observations, signals, widget and pixel assertions. |

The [foundation](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md#done-when) and [alternating existence retrospective](../tickets/initiative-chaos-simulation/tickets/epic-alternating-existence/epic-alternating-existence-retrospective.md#verdict) supply behavioral evidence for seven epics and 19 completed stories. Preserve the final moving source, pause, Held/600 and current popup sizes when older plans disagree.

**Verification record.** `3cd9473` is the planning reference (26 selected functions passed at each DPR). The [S0 green predecessor](../tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-result.md#predecessor-revision-and-working-tree) was `f5a920b`. Desktop CTest totals include the pure suites enabled at each stage.

| Completed phase | Qt-free CTest | Desktop CTest | Additional evidence |
|---|---|---|---|
| [S0 baseline](../tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-result.md#desktop-gate-run-order) | — | 2/2 | [Native xcb and X11 observation](../tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-result.md#native-gui-baseline); owner visual sign-off recorded separately on 2026-12-27 in [DW-5](../tickets/initiative-chaos-simulation/deferred-work.md). |
| [S1 geometry](../tickets/initiative-chaos-simulation/tickets/epic-s1-geometry/tickets/story-extract-geometry-behind-the-desktop-helper-result.md#verification-performed) | 1/1 | 3/3 | Qt helper forwards to the pure geometry implementation. |
| [S2 roles](../tickets/initiative-chaos-simulation/tickets/epic-s2-roles/tickets/story-classify-shells-without-qt-result.md#verification-performed) | 2/2 | 4/4 | Qt maps semantic roles to colors. |
| [S3 startup](../tickets/initiative-chaos-simulation/tickets/epic-s3-startup/tickets/story-read-startup-settings-through-one-decoder-result.md#verification-performed) | 3/3 | 5/5 | App and probe each read once; five legacy wrappers delegate to the decoder. |
| [S4 simulation · `f4e6871`](../tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/tickets/story-run-deterministic-state-and-retain-snapshots-result.md#verification-performed) | 6/6 | 8/8 | State, owned snapshots and schedule verified; both offscreen DPRs passed, zero skips, focused desktop 7/7. [Owner accepted closure on 2026-12-28](../tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/epic-s4-simulation.md#notes). |

## Parity and verification proof

### Desktop gate

Run these commands from the repository root in order at S0 and before merging **every** slice, including tools. Follow [AGENTS.md](../../../AGENTS.md#running-and-verifying) and [TESTING.md](../../../TESTING.md#suites-and-commands).

| Order | Command | Required evidence |
|---|---|---|
| 1 | `./src/compile.sh` | Normal desktop configuration succeeds and builds `chaos`. |
| 2 | `cmake --build build/space-view --parallel 3` | All targets build, including `space-view-test`, `chaos-session-probe` and every new enabled test. |
| 3 | `ctest --test-dir build/space-view -N` | Keep `space-view` and `space-view-dpr2` through joint proof. After the split, verify default and DPR 2 registrations for the GUI topics. Register each Qt-free rule suite once per build configuration, without a DPR variant. |
| 4 | `ctest --test-dir build/space-view --output-on-failure` | All registered cases pass, both Qt scale factors execute, no newly skipped checks. Run sequentially (`CTEST_PARALLEL_LEVEL=1`); this remains the reference after the split. |
| 5 | `git diff --exit-code "$green_revision" -- src/config.toml` | No unexpected startup-file changes. Compare bytes before and after the runs as well, including local edits. |

Set `green_revision` to the recorded predecessor commit. At S0 use the clean baseline revision. The [last epic's full runs](../tickets/initiative-chaos-simulation/tickets/epic-alternating-existence/epic-alternating-existence-retrospective.md#epic-summary) took about 6–8 minutes; allow at least 1000 seconds for the command and extend as the suite grows. Use `./build/space-view/space-view-test frameDeadlines -platform offscreen` and the `QT_SCALE_FACTOR=2` variant for focused iteration. A focused pass cannot replace the full run.

### Test inventory and timings

1. **S0:** Inventory every case, including data rows and distinct behaviors within a case. Record the original selector, behavior, primary module, fault detected, inputs, independent expectation and tolerance, relevant DPR, platform and timing conditions. Identify overlapping checks and the distinct fault or environment each protects, or flag a possible duplicate. Record case outcomes and elapsed times by case and suite.
2. **Every later story:** Extend the inventory in the story result. Map original checks to current executable selectors and record new checks by [module and topic](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#test-suites-by-responsibility). GUI maintains the legacy suite. Tests may move with traceability, but no story may drop, disable or weaken checks through G3, T3 and the first joint proof. Keep all applicable parity gates.
3. **Comparable runs:** At S0, on the green integrated revision immediately before the split, and after optimization, use the same host, build settings and serial procedure. Record revision, toolchain, commands, environment, executed cases, skips and coverage changes. Report build time separately from full test wall time and break down results by suite and DPR where applicable. Explain regressions and added coverage; no speed, test-count or layer-share quota applies.

### Behavior gates

Keep the current production-helper and reference-scene checks. Add independent expectations before replacing each helper. The [last rendering result](../tickets/initiative-chaos-simulation/tickets/epic-alternating-existence/tickets/story-complementary-manifestation-display-with-shared-boundary-colors-and-color-only-distinction-result.md) explains why agreement between two users of the same helper can conceal a fault.

| Gate | Exact evidence and pass condition | Existing QTest anchors |
|---|---|---|
| Geometry from S1 | For frames 0…600, AV `0, 0.5, 1, 2, 7.25` and N `1,2,5,10`, compare the [emission equations](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#snapshot-and-emission) against geometry values. Exact ordered indices and counts; absolute error ≤ `1e-9` for the tested doubles. No zero radii. | `geometryDerivation`, `resolutionCadenceGeometry` |
| Roles from S2 | Repeat the S1 matrix with both flags varied independently. Require exact source and ordered shell roles at every frame. From S4 apply both matrices to snapshots and `classify`. | `alternatingBoundariesGapsAndMotion`, `jelenpontPhaseColorAndBoundary`, `complementaryDisplayImpulseRendering` |
| Startup from S3 | Compare all five legacy reader results against the new decoder on the same bytes. Include absent/unreadable file, malformed line, duplicate and quoted keys, numeric durations `1.0` and `01` alongside invalid `resolution = 02`, bad durations alongside valid display and the shipped file. Exact agreement. | `configuration`, `previewConfiguration`, `startupResolutionAndAlternatingConfiguration`, `alternatingConfigurationAndIndependence`, `configIndependenceForColors` |
| Run state | Trace start, pause at 0 and near 600, same-frame AV/N edits, resume, overshoot, Held edits, Stop and new run. Compare `(phase, frame, AV, N, sourceX, roles)` at each input. A retained snapshot stays unchanged. Test rejection of negative, NaN and infinite AV. | `previewHiddenWhileRunningAndPausedAtZero`, `pauseNearEndpointResumeHeld`, `newRunFromHeld`, `resolutionFullRunLoadAndHeldLifecycle` |
| Scheduling | For slots 1…600, test one ns before and exactly at each deadline. With delayed rendering, Drop may skip to 600; Slowdown paints distinct frames `0…600` in order. Preserve existing first-deadline check `15…18 ms`, spread ≤ `3 ms` across N in its harness. Extra repaint does not restart a pending timer. | `frameDeadlines`, `delayedRendering`, `runControls`, `resolutionTimingModesAndLoad`, `alternatingTimingModes` |
| Camera and controls | Replay diagonal drag as one and multiple events, vertical crossing, reversal, source-click threshold, angle/pixel wheel fallback, both zoom limits and zero-size resize. Match the existing matrix comparison `< 1e-5` where used. No simulation delta. | `diagonalOrbitIgnoresEventCoalescing`, `orbitThroughVerticalAndRestart`, `wheelDirectionAndLimits`, `previewAndGestures`, `resizePreservesScale` |
| Rendering | Set the phase explicitly before every grab. Project independent expected centers; sample inside, edge and outside. Retain the 1.5 physical-pixel extent check, existing light/opacity tolerances, paired-color parity, hidden interiors, shared boundaries and surfaces covering the viewport. Test all ten palette entries at the rule level. | `complementaryDisplaySurfaceParity`, `phaseImpulseRenderingAndOmission`, `resolutionChangeColorComposition`, `surfaceAcrossViewportBoundary`, `heldEndpointSceneAndPopup` |
| Session | Restart via two independent probe processes. AV returns from 7.25 to 0; palette returns to index 0. Config flags come from the supplied file. Stop and a new run within one process retain AV, N, camera and palette. | `restartDoesNotPersistAv`, `restartDoesNotPersistColor`, `resolutionPopupSessionRetentionAndConfig`, `stopResetsAndRetainsState` |

**Endpoint oracle at frame 600.** Counts are shell roles before viewport clipping. Verify every column with and without a same-frame AV edit. With alternation off, either display flag produces all Chosen. With alternation on and display off, Hidden equals emitted minus Chosen.

| N | Emitted | Alternation on, display off: Chosen | Both on: Chosen / Paired |
|---:|---:|---:|---:|
| 1 | 10 | 10 | 5 / 5 |
| 2 | 20 | 15 | 10 / 10 |
| 5 | 50 | 30 | 25 / 25 |
| 10 | 100 | 55 | 50 / 50 |

### Native GUI gate

At baseline, desktop cutover and every popup, overlay, input, layout or minimum-size change, apply [REVIEW.md](../../../REVIEW.md#always-check). Run the following sequentially on `DISPLAY=:0` with no competing app window.

1. Run `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`. Open both popups, drag and zoom, pause, change AV and N, resume, reach Held, restart and Stop. Resize from 960×640 to 260×432. Confirm 244×184 and 244×136 popups, 8 px inset, reachable controls, source hit target and expected occlusion priorities. Close the app.
2. Run `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./build/space-view/space-view-test resolutionPopupLayoutAndAccessibility resolutionPopupCoexistence resolutionPopupControlsAndMinimumView resolutionPopupKeyboardAndDismissal resizeKeepsSourceAndControlsAccessible colorControlKeyboardAndDirtyAv`. Add the affected test functions. If xcb cannot load, resolve the local runtime library path as in the [native resolution receipt](../tickets/initiative-chaos-simulation/tickets/epic-resolution-increase/tickets/story-set-global-resolution-from-the-right-click-popup-result.md). Record the environment and rerun.
3. Check overlay press consumption, one-pixel alignment, group/label relationships, announcements, decorative exclusions, keyboard focus after window reactivation and Escape order. Verify natural Held leaves both popups in place. Record pass/fail for each. An unavailable display leaves this gate pending.

### Qt-free build gate

The [core gate](../../../TESTING.md#suites-and-commands) is operational with six required suites at S4. Use a fresh build directory separate from the desktop cache. `CHAOS_BUILD_GUI` defaults on; `CHAOS_BUILD_TOOLS` is proposed for T1. Keep `BUILD_TESTING` orthogonal to both.

1. From S1: `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`. Use a host without Qt in the release check. Build with `cmake --build build/chaos-core --parallel 3`.
2. Run `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error`. Require the core contract suites (geometry, roles, startup, schedule, state and snapshot at S4), then interaction tests from I1. No Qt suite is expected here.
3. From T1: configure `build/chaos-headless` using the same options plus `-DCHAOS_BUILD_TOOLS=ON`. Build all targets and run CTest there. Run the CLI with `DISPLAY` and `WAYLAND_DISPLAY` unset. Repeat with `BUILD_TESTING=OFF` in a fresh directory to prove the CLI is a product target.
4. Inspect direct target links and exported includes against the [dependency graph](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#design-paradigm-and-boundaries). Fail on a Qt include, Qt autogeneration or Qt linkage in any pure target, any GUI import of simulation mutation headers, or any tools → interaction dependency. During extraction allow only the temporary GUI → simulation bridge listed below. Remove it at G3.
5. At T3, configure and build with `-DCHAOS_BUILD_TOOLS=OFF` without SQLite or the preset TOML parser installed. Only tools may require either dependency. Repeat the headless build with tools enabled and Qt disabled.

### Tools gate

Run the [reference scenario](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#presets-parameter-database-and-test-engine) twice in fresh processes. Compare the canonical report fields in order; require zero differences for identical builds and inputs. Exercise one failing expectation and one invalid record. Expect exit codes `0`, `1`, `2` respectively. A batch produces the same case results as isolated runs, even after a failure.

At T2, use the [scenario counting rules](../tickets/initiative-tools/tickets/epic-t2-scenarios/epic-t2-scenarios.md#requirements). Accept 256 cases per batch and 2,048 operations per case. Test each boundary separately. Exceeding either limit anywhere in the input must return `2` before any case runs. Process validated cases sequentially on CPU and stream their results. Large parameter searches and GPU acceleration remain future research work.

**T3 preset storage ([author’s decision, 2026-12-27](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#presets-parameter-database-and-test-engine)).** Use local SQLite for durable revisions and versioned TOML for preset exchange only. Keep desktop startup and the independently versioned scenario and report formats unchanged.

| Test | Pass condition |
|---|---|
| Save the reference preset in SQLite, export it as TOML, import into a fresh SQLite database and replay in a new process. | The scenario resolves the exact `(preset ID, revision)`. Format and catalogue versions, name, typed settings and deterministic report fields match the originals. A missing revision fails explicitly. |
| Import malformed TOML, unsupported versions and records with missing, unknown, duplicate, incompatible or invalid fields. | Each import exits `2` without applying desktop defaults or changing the database. |
| Reimport with reordered keys and changed comments, then change a value under the same identity. | Equal decoded content adds no revision. Conflicting content fails without overwriting the original. |
| Interrupt publication and reopen SQLite. Try a write to a read-only destination. | All previous revisions remain readable. The new revision is either absent or complete and replayable. The read-only write exits `2`. |

**Joint G3/T3 proof:** use the real desktop session in a Qt integration fixture with injected monotonic deadlines. Supply paint acknowledgements in Slowdown. Drive exactly to frames 60 and 61, pause at 61, apply AV then N, resume and finish at 600. Compare the CLI report against `FrameView` at both frames, after each paused edit and at Held. Check phase, frame, parameters, source, ordered shells and roles with the geometry tolerances above. Exclude local revision counters because the CLI may advance several frames in one call. Keep the existing session probe and separate real-time load tests unchanged.

## Rollback and point of no return

| Order | Trigger and owner | Recovery and proof |
|---|---|---|
| 1 | Slice owner: any failed, unavailable required or newly skipped gate, unexplained diff, dependency violation, lost input or second writer | Stop promotion. Record commit, toolchain, DPR, mode, inputs, first divergent command/frame and expected versus actual values. Preserve failing data. |
| 2 | Module owner: before switching each writer or deleting its adapter | Rehearse the previous green revision in an isolated checkout with a fresh build. Run the desktop gate and the affected behavior/native or headless checks. Record the known-good revision. |
| 3 | Module owner: failure during a switch | Keep the old path active if the candidate is test-only. Otherwise revert the smallest switching commit and its dependents in reverse order. Rebuild all consumers together. Do not reset unrelated work. |
| 4 | Tools owner: storage mismatch or interrupted publication | Stop writes. Preserve the affected database and verified backup. Restore the backup into a fresh SQLite database and import any additional readable revisions via versioned TOML. Before switching back, compare IDs, revisions, versions, typed values and deterministic replay reports against the verified records. |
| 5 | Decisive reviewer: resume | Require a green predecessor, a reproducible regression test and a corrected slice passing all applicable gates. A retry alone cannot explain a discrepancy. |

There is **no irreversible step in the code extraction**. No live session needs migration between binaries. Once tools publish the first durable revision, retain a compatible reader/exporter and a restorable copy. Deleting the last readable copy or the only decoder would be the point of no return. This plan forbids both. Any later destructive format conversion needs its own recovery decision.

## Coexistence and backfill

```mermaid
flowchart LR
    A["Existing desktop callers"] --> B["Qt compatibility functions"]
    B --> C["One active implementation per operation"]
    C --> D["Published result"]
    F["Recorded inputs in tests"] --> L["Legacy output or frozen fixture"]
    F --> N["Candidate implementation"]
    L --> X["Compare with independent expectations"]
    N --> X
```

1. Capture input traces and independent expectations before moving a rule. Run old and candidate logic side by side only in tests. No second clock, widget update or persistent writer runs in the app.
2. Switch each public adapter to one implementation. Keep the legacy function signature while its callers migrate. From G1, isolate synthetic frame/phase pairs, forced baseline N=1 and startup-only flag changes in a test fixture. It may present a constructed view or initialize a fresh session. It cannot change a live run behind the session's back.
3. Leave `src/config.toml` in place. There is no existing preset database, session archive or backfill queue. Do not infer records from user config or Qt tests. Seed only explicitly supplied tool fixtures.
4. Validate the entire preset TOML document before publishing one complete revision in a single SQLite transaction. Enforce uniqueness on `(preset ID, revision)` and compare decoded content on retry. A failed batch lists committed identities; retry only missing ones. Keep old revisions referenced by scenarios.

## Cutover sequence

Each row can span several small changes. Run the desktop gate on **each merge** and the Qt-free gate from S1. Columns below add specific evidence. The named module owns the switch and its rollback.

### Simulation core

| Phase / owner | Entry | Change and compatibility path | Advance only if | Abort path |
|---|---|---|---|---|
| S0 · Core | Existing app | Record green baseline, [case inventory and timings](#test-inventory-and-timings), startup bytes, independent frame/role fixtures and event traces. Include native GUI evidence. | Desktop and native gates pass; inventory is complete and known baseline gaps are recorded. | Stop before extraction on any unexplained failure. |
| S1 · Core | S0 | Add a pure target and Qt-free test. Extract frame constants, value types and `simulationGeometry`. Keep the old Qt-facing helper forwarding to it. Scope Qt discovery to the desktop branch. | Geometry and Qt-free gates pass on a clean configure. | Revert target and helper switch together. |
| S2 · Core | S1 | Extract source phase and shell roles as pure functions of frame, emission index, N and flags. Keep `impulseRendering` as a Qt role-to-`QColor` wrapper. Reuse these rules in `classify` at S4. | Endpoint matrix, per-boundary and rendered-surface checks pass. | Restore the previous role adapter and rule. |
| S3 · Core | S2 | Extract startup decoding from `QFile` and regex readers. Compare identical bytes first. Switch app and probe to one startup read, retaining test wrappers. | Startup, session and shipped-byte checks pass. | Return app and probe to the five readers together. |
| S4 · Core | S3 | Extract the pure schedule, `Simulation`, command transitions and owned snapshots. Exercise them through a deterministic driver. Switch only compatible rule helpers; keep the existing Qt clock as the live run owner until G1. | Clock and state traces match, previous snapshots stay unchanged, standalone API passes. Publish fixtures for interaction and tools. | Keep the Qt owner; revert only the failing core change. |

### Interaction and GUI

| Phase / owner | Entry | Change and compatibility path | Advance only if | Abort path |
|---|---|---|---|---|
| I1 · Interaction | S4 | Build the new plain-value input and camera API. Replay left and right presses at the same source position, left-held moves and cancellation. Compare orientation and zoom with the existing Qt path. | Camera checks and Qt-free interaction tests pass; no GUI headers in the target. | Keep live Qt gesture handling. |
| I2 · Interaction | I1 | Add `Session`, command mapping, scheduled effects, `FrameView` and the startup façade. Inject virtual time and paint completions. No desktop switch yet. | Replay both modes, pauses, stale callbacks, reentrant paint notifications and same-frame edits against S4 fixtures. | Retain I1 and the live Qt clock. |
| G1 · GUI | I2 | Pass startup bytes through `Session::open` in both app and probe. Switch run state, AV and N together. `EmissionClock` becomes the Qt timer/signal adapter; setters dispatch commands. Retain control wiring and paint acknowledgement. Feed legacy render getters from one published view. | Exactly one writer, one armed timer at most, coherent frame/phase notifications, startup, desktop lifecycle and both timing modes pass. | Revert the ownership switch as one unit. |
| G2 · GUI | G1 | Route hit-tested events to interaction. Replace local camera math with returned camera values. Make projection, preview and painting consume the same snapshot and roles. Split popup and painter files separately after parity. | Rendering, camera, popup, native and session checks pass after each switch. | Revert the affected input or presentation adapter. |
| G3 · GUI | G2 | Remove legacy `setPhase`/`setSimulationFrame` write access once all synthetic callers use fixtures. Migrate remaining helper consumers, remove temporary GUI → simulation calls and redundant fields. Keep signal/probe behavior covered. | Fresh desktop and non-Qt builds, behavior matrix, native pass, no forbidden production include or link. | Restore last adapter and its callers from the green predecessor. |

### Tools

| Phase / owner | Entry | Change and compatibility path | Advance only if | Abort path |
|---|---|---|---|---|
| T1 · Tools | S4 | Build a new CLI and in-memory runner against the core. Accept explicit cases; implement the reference run, validation and machine-readable outcome. | Qt-free CLI runs with testing on and off, no display, repeatable output, exit 0 on success and 2 on invalid input. | Disable the optional tools target; desktop stays unchanged. |
| T2 · Tools | T1 | Add ordered scenario replay, assertions, comparison, virtual cadence inputs and batches. Compare against frozen S4 fixtures without requiring a desktop session. | Independent failure injection, identical repeated runs, case isolation and endpoint matrix pass. | Keep the single-case runner. |
| T3 · Tools | T2 | Add the parameter catalogue, immutable SQLite preset revisions, versioned TOML import/export and replay by exact revision. | Pass the [standalone tools and storage checks](#tools-gate) and rehearse [storage recovery](#rollback-and-point-of-no-return). The joint proof waits for both G3 and T3. | Freeze writes and follow the storage recovery procedure. |

### Final test optimization

G3 and T3 can close independently. Once both local gates pass on one revision, GUI and tools run the [joint desktop/CLI comparison](#tools-gate) on that revision. The program owner records the date, revision and passing results before clearing the entry and story gates for the single [GUI-led optimization story](../tickets/initiative-gui/tickets/epic-test-optimization/tickets/story-optimize-cross-module-test-coverage-and-execution.md). Use that revision as the integrated pre-split baseline.

| Order / owner | Action | Advance only if | Abort path |
|---|---|---|---|
| 1 · GUI with module owners | Retire `src/space-view-test.cpp` as a container (9,374 lines at baseline, 9,837 at S4). Compile separate sources for rendering, input, popups and run lifecycle. Keep simulation, interaction and tools suites Qt-free and organized by topic. Share only small test-only helpers. | Each module and topic runs independently. No renamed monolith or source that includes test bodies into one translation unit. Update [TESTING.md](../../../TESTING.md#suites-and-commands) and affected command references. Run every module and a focused case per topic; verify config lookup and the two-process probe. | Restore the last green layout and registrations if any case becomes inaccessible. |
| 2 · GUI and second reviewer | Reconcile S0 and extraction checks against the new selectors. Compare original assertions with independent expectations. Before deleting a duplicate, link it to a passing replacement covering the same fault, inputs, tolerance and relevant environment. | Zero unmapped behaviors. Demonstrate fault detection in isolation, then restore the green fixture. Retain overlap for distinct risks, including widget integration, real timers, paint and load. | Keep or restore the original check before merge if proof is missing or a fault escapes. |
| 3 · GUI | Run the full serial reference first. Then run isolated suites in parallel. Serialize competing display, clock-sensitive and writable-fixture workloads. | Logs, working directories and execution intervals demonstrate isolation and identical case outcomes. Report parallel time separately from the [three serial measurements](#test-inventory-and-timings). | Revert unsafe scheduling to serial and resolve any discrepancy before acceptance. |
| 4 · GUI and tools | Repeat clean desktop, Qt-disabled, behavior and tools gates on the optimized revision. Run both GUI DPRs, both timing modes and the sequential [native X11 gate](#native-gui-gate) with a person. | G3, T3 and the joint comparison pass again on that same revision, with no unexplained skips or lost coverage. | Stop acceptance and restore the last green tests and registrations. Repeat the failed gate and full verification after correction. |

### New behavior

**Step is a separate change after parity.** Once its semantics are accepted, the core owner adds and tests the transition, the interaction owner maps the command, and the GUI owner adds any approved control. Tools can then replay that command. Check Paused/0, Paused/599, invalid phases, repeated steps, both resume schedules and Held. Do not add a third control during extraction: today's `runControls` asserts two buttons. If postponed, the four modules remain usable.

## Communication and decommission

| Work | Model | Accountability |
|---|---|---|
| Architecture and decisive review | Astra 6.3 | Resolve contract conflicts; approve state ownership, timing, dependency and durable-format switches against recorded evidence. |
| Medium-risk implementation and review | Terra 6.1 | Integrate adapters and CMake changes; review interaction, widget and storage changes. Escalate contract changes to Astra. |
| Bulk implementation and tests | DeepSeek V4.1 Flash | Apply bounded extractions, fixtures, matrices and mechanical moves once the relevant contract is fixed. |

Exclude Solt from every assignment, including fallback. This allocation governs development and review only. The runtime has no model dependency.

Before each switch, publish the affected API, owner, previous green commit and rollback step in the implementation record. After it, record the test commands, modes, DPRs, native findings, input fixtures and any unresolved discrepancy. Tell desktop users about any intentional new interaction separately. Keep the migration itself behavior-preserving.

Remove a compatibility adapter only after one complete integrated verification cycle on the replacement, a caller search showing zero remaining production users and a successful recovery rehearsal. Keep the Qt integration checks even when equivalent calculations have pure tests. The historical [deferred work](../tickets/initiative-chaos-simulation/deferred-work.md) remains outside this migration.

**Complete when:** the [final test optimization](#final-test-optimization) story is complete, the post-split revision passes G3, T3 and the joint desktop/CLI comparison, and the final build matches the [four-module graph](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#design-paradigm-and-boundaries). An unfinished scientific hypothesis or unapproved Step UI does not delay the extraction.

## Open questions

| Item | Owner and trigger | Effect on order |
|---|---|---|
| Step behavior | Product owner before enabling Step in interaction or GUI. See the [open Step decision](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#open-questions). | Gates only the new Step change. |
| Desktop responsiveness | [S0 native baseline recorded](#scope-and-blast-radius). If an objective input-to-display limit is needed, the product owner must define the hardware and threshold before using it as a release criterion. | G1 still requires its own native check. The baseline establishes no latency guarantee. |
