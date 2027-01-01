---
title: "Chaos: incremental migration to five modules"
template: migration-plan
label: "Migration Plan"
version: 2.0.0
category: risk-and-ops
status: final
created: "2026-12-27"
updated: "2026-12-31"
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
baseline: "3cd9473"
inspected_revision: "0b97810188c8a219f0e9c8a4544f9def15905e4a"
sources:
  - _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md
  - _bmad-output/brief-chaos-simulation/brief-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/program-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/tickets/tickets.toml
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/deferred-work.md
  - _bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/
  - _bmad-output/program-chaos-simulation/tickets/initiative-tools/
  - _bmad-output/program-chaos-simulation/tickets/initiative-gui/
  - AGENTS.md
  - TESTING.md
  - REVIEW.md
  - bmad-maintenance.md
  - CMakeLists.txt
  - src/
  - tests/simulation/
  - tests/interaction/
  - tests/tools/
---

# Chaos: incremental migration to five modules

## Table of Contents

- [Summary](#summary) · [initiative order](#initiative-order)
- [Scope and blast radius](#scope-and-blast-radius) · live consumers and baseline
- [Parity and verification proof](#parity-and-verification-proof) · [desktop](#desktop-gate), [test inventory](#test-inventory-and-timings), [behavior](#behavior-gates), [native GUI](#native-gui-gate), [build matrix](#qt-free-build-gate), [boundary checks](#boundary-and-file-guards), [tools](#tools-gate)
- [Rollback and point of no return](#rollback-and-point-of-no-return) · stop and recovery rules
- [Coexistence and backfill](#coexistence-and-backfill) · adapter lifetime and data
- [Cutover sequence](#cutover-sequence) · [core](#simulation-core), [shared prerequisites](#shared-prerequisites), [independent follow-ups](#independent-follow-ups), [interaction and GUI](#interaction-and-gui), [tools](#tools), [final test optimization](#final-test-optimization), [new behavior](#new-behavior)
- [Communication and decommission](#communication-and-decommission) · model assignments, completion and [Sofia REPLAN proposal](#sofia-replan-proposal)
- [Open questions](#open-questions) · decisions and evidence due

## Summary

**Owner decision · 2026-12-28:** adopt the [five-module graph](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#design-paradigm-and-boundaries) and [controlled value sharing, option B](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#public-and-internal-headers). This plan applies the [architecture handoff](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#capability-map). Only GUI uses Qt. Interaction drives the desktop. Tools runs isolated experiments through one library for the CLI and, later, the GUI. Only Simulation commits run state. Source Interaction supplies calculations to Simulation, not user input.

**Inspected at `9bd9fac`:** [S0–S4 and I1–I2 are complete](#scope-and-blast-radius). The Qt `EmissionClock` still owns the live run. Add the guards, isolate headers and split test documentation before starting T1, G1 and L1 in parallel. Expand each API, switch one responsibility at a time, then remove the old access. Keep `chaos`, both offscreen DPRs and the test-only `chaos-session-probe` working throughout.

**User decision, 2026-12-27:** apply [one primary test owner per behavior (AD-18)](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#invariants-and-decisions) from S0. Only after joint desktop/CLI parity may GUI lead the mandatory suite split and retire proven duplicates. Repeat the joint proof before accepting the migration.

**Release rule:** stop on a failed gate. Rehearse the green predecessor before switching owners or removing adapters. No planned outage, production backfill or loss of published revisions is acceptable. Code switches are reversible. Never delete the last readable data copy or its only decoder.

### Initiative order

**Current start gates.** The [program breakdown](../tickets/tickets.toml) lists Simulation, Interaction, Tools, GUI and Source Interaction. Historically, the [program record](../program-chaos-simulation.md#notes) cleared the S4 dependency for [T1](../tickets/initiative-tools/tickets/epic-t1-headless/tickets/story-run-one-explicit-headless-case.md#notes) and accepted I2 for [G1](../tickets/initiative-gui/tickets/epic-g1-session-switch/tickets/story-run-the-desktop-through-the-session.md#notes) at `60a32ae`. Those acceptances remain valid. The approved REPLAN added the separate P4 integrated shared-prerequisite proof as a start gate for T1, G1 and L1, followed by the 13.4 documentation-only split of [TESTING.md](../../../TESTING.md) into an Integration-owned central index and five module-owned guides ([13.4 story](../tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/tickets/story-split-test-documentation-by-owner.md)); the program record now records acceptance of P4 (story 13.3, clean candidate `3a9323`) and 13.4 (commit `bb4c725`), clears the combined Unknown gates in the T1, G1 and L1 entries and stories, and closes the shared-verification epic. T1, G1 and L1 are released; D1 is unblocked by the closed shared-verification epic including 13.4; L2 remains gated by the L1 boundary evidence. G1 still requires recovery rehearsal and native human verification. T1–T3, G1–G3 and Source Interaction remain unimplemented.

**Required order under the owner decision of 2026-12-28 and approved REPLAN.** The following gates supersede immediate starts in the previous plan. The [REPLAN proposal](#sofia-replan-proposal) records the planning handoff; the P4 and 13.4 start gates are now reflected in the Tools, GUI and Source Interaction initiatives and stories.

```mermaid
flowchart LR
    S["S4 and I2 accepted"] --> P["Guards + option B + isolated tests"]
    P --> Q["P4 integrated proof + 13.4 documentation split"]
    Q --> T["T1 library and CLI → T2 replay"]
    Q --> G["G1 ownership → G2 presentation → G3 cleanup"]
    Q --> D["Simulation definitions"]
    Q --> L["Source Interaction leaf → Simulation parity"]
    T --> R["T3 catalogue and presets"]
    D --> R
    G --> M["GUI file move"]
    M --> J["G3 + T3 + joint proof on one revision"]
    R --> J
    L --> J
    J --> O["GUI-led suite optimization"]
    O --> A["Repeat all three proofs on the optimized revision"]
```

After the [shared prerequisites](#shared-prerequisites) and the 13.4 documentation split, use up to four independent streams: Tools, GUI, Simulation definitions and the Source Interaction boundary. Serialize changes to the same Simulation files. Definitions gate **T3 only**. The fifth module and its no-interaction proof gate **joint acceptance**, not T1, G1 or either local closure. G3 and T3 do not wait on one another. Keep the desktop available; no migration gate depends on a scientific law.

## Scope and blast radius

**Current wiring after P3.** The [root CMake project](../../../CMakeLists.txt) already delegates to module files. It adds Simulation, Interaction and the Tools placeholder unconditionally, their tests under `BUILD_TESTING`, and GUI under `CHAOS_BUILD_GUI` (default on). Build directories and output names remain stable.

| Module | Actual state before the next switch |
|---|---|
| [Simulation](../../../src/simulation/CMakeLists.txt) and [Interaction](../../../src/interaction/CMakeLists.txt) | Static C++17 libraries. `chaos-interaction` privately links `chaos-simulation`. Simulation exports only `src/simulation/include` and `src/simulation/values/include`; Interaction exports only `src/interaction/include` and the approved `src/simulation/values/include` root. [Session](../../../src/interaction/include/chaos/interaction/session.h) hides its instance behind `Impl` and exposes Interaction-named aliases through [values.h](../../../src/interaction/include/chaos/interaction/values.h); [snapshot](../../../src/simulation/values/include/chaos/simulation/values/snapshot.h) and [startup](../../../src/simulation/values/include/chaos/simulation/values/startup.h) are value-only headers, while operations stay under `src/simulation/include/chaos/simulation/`. |
| [GUI](../../../src/gui/CMakeLists.txt) | Qt 6.12.1 Widgets and Qt setup are local to this branch. Sources are still in `src/`. `space-view` publicly links Widgets **and Simulation**. Only `space-view-test` links Interaction here. Qt Test and the probe are test-only. App and probe each read startup once and use one `EmissionClock`, not a live `Simulation`. The [schedule adapter](../../../src/emission.cpp) delegates cadence to the core. `SpaceView` still handles gestures and camera motion. |
| [Tools](../../../src/tools/CMakeLists.txt) and [tests](../../../tests/tools/CMakeLists.txt) | Placeholders only. No Tools switch, library, CLI, catalogue or store yet. |
| Source Interaction | No target or model yet. Add the independent boundary without changing the reference calculation. |

**Behavioral baseline and consumers.** Preserve the [foundation invariants](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md#invariants): orthographic view without shadows, moving first point, distance as delay, Held at `t = 10` and camera control in every phase. The reference run has 601 positions, 600 advances and at most 100 shells. This is a local desktop and research workflow, with no remote traffic, scheduled jobs or live data migration.

| Baseline dependency | What changes | What must survive |
|---|---|---|
| [CMake project](../../../CMakeLists.txt), [compile](../../../src/compile.sh) and [run](../../../src/run.sh) scripts | Narrow exports, add optional Tools and the leaf, remove the temporary link. | Normal configure/build launches the same `chaos` binary from `build/space-view`. Preserve the existing GUI library target name. |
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
| [I1 input and camera · `04d9a79`](../tickets/initiative-interaction-engine/tickets/epic-i1-input-camera/tickets/story-replay-pointer-input-and-camera-motion-result.md#auto-run-result) | 8/8 | 10/10 | [S0 input traces](../tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline-result.md#actual-input-event-traces), camera and gesture replay, focused Qt parity 7/7. Serial desktop 456.32 s. Live handling unchanged. |
| [I2 session · `19ffa4c`](../tickets/initiative-interaction-engine/tickets/epic-i2-session/tickets/story-drive-a-coherent-session-with-virtual-time-result.md#verification) | 9/9 | 11/11 | Startup, coherent `FrameView`, ordered dispatch, virtual Drop/Slowdown and stale tokens. Serial desktop 457.60 s, no skips. [Owner acceptance at `60a32ae`](../program-chaos-simulation.md#notes) on 2026-12-28; nine pure suites passed again on `main`. |

These are historical receipts, not fresh passes at `9bd9fac`. The Qt suite now has **9,985 lines** (9,374 at baseline, 9,837 at S4).

## Parity and verification proof

### Desktop gate

Run these commands from the repository root in order before merging **every** slice, including Tools. Follow [AGENTS.md](../../../AGENTS.md#running-and-verifying) and [TESTING.md](../../../TESTING.md#suites-and-commands).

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

Reserve the display across all worktrees. G1, G2, G3 and final optimization are human-in-the-loop (HITL). Record the person's sign-off or an explicit owner waiver in the result or deferred work before marking a story done. A waiver is not a passing observation. Neither automation nor S0 sign-off substitutes for a new check.

### Qt-free build gate

**Current [core gate](../../../TESTING.md#suites-and-commands).** Use a fresh directory separate from the desktop cache. Run the release check on a host without Qt.

1. `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON`
2. `cmake --build build/chaos-core --parallel 3`
3. Compare `ctest --test-dir build/chaos-core -N` with the required names below, then run `ctest --test-dir build/chaos-core --output-on-failure --no-tests=error`. Require all nine current suites plus every enabled addition. A nonempty or equally sized roster alone is insufficient.

**Required isolation matrix.** Add each row when its target lands. In addition to the combined builds, compile each module and run its own tests with only its declared dependency closure available. A successful root build does not prove isolation. Use fresh directories per configuration and repeat with `BUILD_TESTING=OFF`: all enabled product targets must build, but no test programs, probe or test registrations may remain.

| Target | Permitted direct Chaos providers | Testing on: required evidence |
|---|---|---|
| `chaos-source-interaction` | None | Independent public consumer and module suite without Simulation or Qt. Reject reverse dependencies. |
| `chaos-simulation` | Source Interaction only, private when used | [Six suites](../../../tests/simulation/CMakeLists.txt): `chaos-simulation`, `chaos-simulation-roles`, `chaos-simulation-startup`, `chaos-simulation-schedule`, `chaos-simulation-state`, `chaos-simulation-snapshot`. Add disabled-interaction parity and definition checks with those changes. |
| `chaos-interaction` | Simulation privately; only approved data re-exported | [Three suites](../../../tests/interaction/CMakeLists.txt): `chaos-interaction-camera`, `chaos-interaction-input`, `chaos-interaction-session`. Replay I2 and compile an isolated façade reader. |
| `chaos-tools` and `chaos-headless` from T1 | Library → Simulation privately; CLI → library only | Library and process checks with Interaction absent. Add replay and storage suites at T2 and T3. Run the CLI with tests on **and** off, `DISPLAY` and `WAYLAND_DISPLAY` unset and no ambient desktop settings. |
| `space-view` and desktop executables | GUI → Interaction from G1, optionally Tools for later features; legacy exception below | [Desktop gate](#desktop-gate), both DPRs, probe and applicable native checks. GUI must work without Tools, SQLite or the preset parser. When GUI experiments land, repeat with Tools enabled and compare the adapters. |

From T1, add `-DCHAOS_BUILD_TOOLS=ON` to the Qt-disabled configuration in `build/chaos-headless`; build all targets and run the same roster and CTest checks there. Also configure GUI on with Tools off and on, and GUI off with Tools off. `-DCHAOS_BUILD_TOOLS=OFF` must need neither storage dependency at T3. Keep Qt discovery, Qt autogeneration and Qt Test out of every pure build. Update [testing commands](../../../TESTING.md), [maintenance notes](../../../bmad-maintenance.md) and [repository instructions](../../../AGENTS.md) with each target, option or suite change.

### Boundary and file guards

The local [verification policy](../../../bmad-maintenance.md#automation-customizations) at inspection ran the desktop build, CTest and ticket trace. It did **not** enforce fresh Qt-free builds, graph or file scope. Local policy is ignored by Git. No tracked CI workflow, `CODEOWNERS` or protected `main` supplied that enforcement. Require version-controlled checks in each worktree's local verification and again on the integrated candidate. Do not reuse a different revision's result.

| Check | Evidence required for promotion |
|---|---|
| Graph and headers | One integration-owned allowlist covers paths, direct targets, edges, source owners, exports and exceptions. Check configured links and usage requirements, unknown targets, cycles, foreign sources and include roots. Compile every public header alone as a consumer. Inspect direct includes, compiler-resolved paths (including symlinks and `..`), qualified references, forward declarations and calls. Static transitive linkage grants no API permission. |
| Checker fixtures | Under `tests/architecture/`, require rejection of a forbidden link, cycle, direct GUI import of a Simulation value, transitive operation leak, relative internal include, reverse model edge and Qt in a pure target. Also reject a hidden forward declaration and a missing required suite. A legal `FrameView` reader must compile. Report target, source, resolved destination and violated rule. A negative fixture passing unexpectedly stops the merge. |
| File scope | Before commit and integration, compare the approved base and trusted task scope with committed, staged, unstaged and new paths, deletions and both sides of renames. Reject out-of-scope writes, including attempts to expand one's own policy or evidence paths. Prove rejection with a forbidden edit, deletion and rename; allow the assigned test and result. |

**Temporary production exception, GUI owner, expires at G3.** Inventory the `space-view → chaos-simulation` link and only the existing references: [emission.h](../../../src/emission.h) types, constants and schedule, [emission.cpp](../../../src/emission.cpp) geometry, shell roles, startup and cadence, [main.cpp](../../../src/main.cpp) startup, [space-view.cpp](../../../src/space-view.cpp) source role and [run-controls.h](../../../src/run-controls.h) `RunPhase` declaration. Shrink the exception as callers move. Reject any new access, writer, expired or unused entry. At G3 require zero direct production includes, qualified uses, declarations, calls and links from GUI to Simulation.

**Test-only access.** Name each consumer, fixture, operation, owner and removal or review trigger separately. Isolate `geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity` and `cameraEngineParity` in [Qt tests](../../../src/space-view-test.cpp) from production access. Record [input-test](../../../tests/interaction/input-test.cpp)'s direct Simulation link for phase isolation and the [session test](../../../tests/interaction/session-test.cpp)'s value and fixture use. Keep [S4 fixtures](../../../tests/simulation/fixtures.h) off production include paths. Transfer adapter checks to isolated test support as callers retire; review exceptions at G3 and during optimization. Never authorize a whole test tree or drop an assertion to clear a guard.

### Tools gate

From T1, submit the [reference case](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#presets-parameter-database-and-test-engine) directly through the typed library API and twice through the CLI in fresh processes. Each case gets a fresh `Simulation`. Compare typed results with decoded, versioned reports and the independent `referenceTrace`, `referenceShellSamples` and `endpointCounts`. Require zero deterministic differences for identical inputs and builds. Exclude measured wall time. Invalid input executes no commands. Diagnostics stay separate from machine output.

Start at AV 0.5, N=2, alternation on and complementary display off. Advance 60 then 1: the source is Paired at both frames; index 2 first appears at 61 as Chosen. Pause, set AV to 1 then N to 5: Paused/61, six shells. Resume and advance 539: Held/600, `sourceX=10`, 50 emitted, 30 Chosen. Expect exit `0` on success, `2` on invalid input or I/O error. From T2 inject a wrong count: exit `1` with the first divergent checkpoint. Error `2` takes precedence. Reject non-finite observations. Compare batches with isolated runs, including a valid case after a failed assertion.

At T2, use the [scenario counting rules](../tickets/initiative-tools/tickets/epic-t2-scenarios/epic-t2-scenarios.md#requirements). Count each command, virtual time sample and checkpoint once, including a multi-frame advance or multi-field checkpoint. Test 256 versus 257 cases per batch and 2,048 versus 2,049 operations per case separately. Exceeding either limit anywhere in the input must return `2` before any case runs. Process validated cases sequentially on CPU and stream their results. Large parameter searches and GPU acceleration remain future research work.

**T3 preset storage ([author’s decision, 2026-12-27](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#presets-parameter-database-and-test-engine)).** Use local SQLite for durable revisions and versioned TOML for preset exchange only. Keep desktop startup and the independently versioned scenario and report formats unchanged.

| Test | Pass condition |
|---|---|
| Save two revisions in an isolated SQLite store, export the earlier reference revision as TOML, import into a fresh SQLite database and replay in a new process. | The scenario resolves the exact `(preset ID, revision)`. Format and catalogue versions, name, typed settings and deterministic report fields match the originals. A missing revision fails explicitly. |
| Import malformed TOML, unsupported versions and records with missing, unknown, duplicate, incompatible or invalid fields. | Each import exits `2` without applying desktop defaults or changing the database. |
| Reimport with reordered keys and changed comments, then change a value under the same identity. | Equal decoded content adds no revision. Conflicting content fails without overwriting the original. |
| Interrupt publication and reopen SQLite. Try a write to a read-only destination. | All previous revisions remain readable. The new revision is either absent or complete and replayable. The read-only write exits `2`. |

**Joint G3/T3 proof:** on one integrated revision after the leaf parity check and GUI file move, rerun both local gates. Use the real desktop session in a Qt integration fixture with injected monotonic deadlines. Set AV from startup 0 to 0.5 before Start. Exercise both pacing modes and supply paint acknowledgements in Slowdown. Drive exactly to frames 60 and 61, pause at 61, apply AV then N, resume and finish at 600. Compare the CLI report against `FrameView` at both frames, after each paused edit and at Held. Check phase, frame, parameters, source, ordered shells and roles with the geometry tolerances above. Exclude local revision counters because the CLI may advance several frames in one call. Keep the existing session probe and separate real-time load tests unchanged. This test does not require a GUI experiment screen or a production GUI → Tools link. Repeat on the optimized revision.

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

| Order / owner | Coexistence rule | Stop if |
|---|---|---|
| 1 · Provider | Capture traces and independent expectations. Compare old and candidate paths side by side only in tests. | A second clock, widget update or persistent writer runs in the app. |
| 2 · GUI | Switch each adapter to one implementation. Keep signatures until callers migrate. By G1, use constructed views or fresh sessions for synthetic frame/phase pairs, forced baseline N=1 and startup-only flag changes. | A fixture can write behind the session or enters a production build. |
| 3 · Tools | Leave `src/config.toml` in place. No existing database, session archive or backfill queue needs conversion. Seed only explicit fixtures. | An experiment infers records from user config or Qt tests. |
| 4 · Tools | Validate the entire preset TOML document. Publish each complete revision in one SQLite transaction. Enforce unique `(preset ID, revision)` and compare decoded content on retry. List committed identities after a batch failure; retry only missing ones. Retain old revisions referenced by scenarios. | A retry duplicates data, overwrites a revision or exposes partial values. |

## Cutover sequence

The [verification record](#scope-and-blast-radius) closes S0–S4 and I1–I2. Their rows document the original switches and fallback paths, not new work. Run desktop and Qt-free gates on **each merge**. The named owner leads the switch and rollback.

### Simulation core

| Phase / owner | Entry | Change and compatibility path | Advance only if | Abort path |
|---|---|---|---|---|
| S0 · Core | Existing app | Record green baseline, [case inventory and timings](#test-inventory-and-timings), startup bytes, independent frame/role fixtures and event traces. Include native GUI evidence. | Desktop and native gates pass; inventory is complete and known baseline gaps are recorded. | Stop before extraction on any unexplained failure. |
| S1 · Core | S0 | Add a pure target and Qt-free test. Extract frame constants, value types and `simulationGeometry`. Keep the old Qt-facing helper forwarding to it. Scope Qt discovery to the desktop branch. | Geometry and Qt-free gates pass on a clean configure. | Revert target and helper switch together. |
| S2 · Core | S1 | Extract source phase and shell roles as pure functions of frame, emission index, N and flags. Keep `impulseRendering` as a Qt role-to-`QColor` wrapper. Reuse these rules in `classify` at S4. | Endpoint matrix, per-boundary and rendered-surface checks pass. | Restore the previous role adapter and rule. |
| S3 · Core | S2 | Extract startup decoding from `QFile` and regex readers. Compare identical bytes first. Switch app and probe to one startup read, retaining test wrappers. | Startup, session and shipped-byte checks pass. | Return app and probe to the five readers together. |
| S4 · Core | S3 | Extract the pure schedule, `Simulation`, command transitions and owned snapshots. Exercise them through a deterministic driver. Switch only compatible rule helpers; keep the existing Qt clock as the live run owner until G1. | Clock and state traces match, previous snapshots stay unchanged, standalone API passes. Publish fixtures for interaction and tools. | Keep the Qt owner; revert only the failing core change. |

### Shared prerequisites

These are new follow-ups, not corrections to closed stories. Stage the guard and header changes together if the initial scan exposes existing broad exports. Keep those failures visible until fixed. Do not release T1, G1 or L1 on a partial pass.

| Phase / owner | Entry | Change | Advance only if | Abort path |
|---|---|---|---|---|
| P1 · Integration | Accepted S4 and I2; recorded base and owners | Add the [graph and file guards](#boundary-and-file-guards), isolation matrix and local plus integration invocation. Inventory bridge and test exceptions. | Positive and negative fixtures give the expected results. Each current violation has an identified caller and correction in P2–P3. | Stop all three starts. Correct the checker or scope; do not broaden permissions. |
| P2 · Simulation | P1 inventory; consumer approval | Separate approved values from operations. Export a distinct values root, e.g. `src/simulation/values/include` with headers under `chaos/simulation/values/`, apart from the operational `src/simulation/include` with headers under `chaos/simulation/`. Keep `internal/` private. | Compile the [approved value set](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#public-and-internal-headers) without operational headers. No `classify`, `parseStartup`, commands, schedule, mutable aliases or helper calls leak. S4 snapshots and all consumers still pass. | Restore the previous definitions and matching includes together. Keep the starts closed. |
| P3 · Interaction | P2 values available | Publish the `Session` façade under `src/interaction/include/chaos/interaction/`. Propagate only the approved values root; use Interaction names for GUI-visible types. Hide gesture policy and the live instance. Remove broad `src/` exports. | A consumer reads `FrameView` and startup results through the façade alone. Retained copies cannot change live state. I1–I2 traces, tokens, diagnostics and the Qt suite pass. Direct GUI access to Simulation fails outside listed exceptions. | Restore the previous façade and consumers. Leave the live desktop unchanged. |
| P4 · Integration | P1–P3 candidate | Isolate the named test cases with their owners. Check product builds without tests and run the complete current matrix, guards and desktop gate on the integrated revision. | No lost selector, production test path, unapproved edge, missing suite or file violation. Record the revision and results before releasing T1, G1 and L1. | Retain checks and block all three starts until the corrected candidate passes. |
| 13.4 · Integration | P4 passed; current `TESTING.md` baseline | Replace `TESTING.md` with an Integration-owned central index and the five module-owned guides `tests/<module>/TESTING.md`; migrate current instructions, record the section map and ownership table, and preserve inbound anchors. Documentation paths only. | Every pre-split command, suite, selector, path, fixture, guard and native GUI reference is retained; both inbound anchors resolve; the ownership table is explicit; only allowed documentation paths changed. Record evidence before releasing T1, G1, L1 and D1. | Restore the prior `TESTING.md` and hold T1, G1, L1 and D1 until the documentation split passes. |

Use the same `src/<module>/include/chaos/<module>/`, `internal/` and `tests/<module>/` convention for new modules. GUI and CLI include only provider façades. They may not import or name Simulation directly, even when a value is transitively visible. Adding another re-export is an API change.

### Independent follow-ups

| Phase / owner | Entry | Change | Advance only if | Abort path |
|---|---|---|---|---|
| L1 · Source Interaction | P4 and 13.4; integration reserves root registration | Add `src/source-interaction/`, independent Qt-free `chaos-source-interaction`, its minimal public boundary and a module-local test. No speculative law, payload, registry or dummy model. | Build the target and compile its public surface without any other Chaos module. Run its own test. Reject a reverse include or link. | Withdraw the new target and registration together; leave S4 in place. |
| L2 · Simulation | L1 accepted | Own the [no-interaction path](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#source-interaction-contract). Skip evaluation. Simulation is the only permitted production consumer; keep any model dependency private. | Compare unchanged phases, frames, revisions, source, ordered waves and roles with the full S4 matrix and I2 replay. Preserve I2's initial `SetAv(0.5)` revision offset. Record zero unexplained differences before joint proof. | Return to the green single-source path. Keep joint acceptance closed, not the independent T1/G1 starts. |
| D1 · Simulation | P4 and 13.4; existing decoder and validation; independent of L1, T1 and G1 | Supply and test `parameterDefinitions()` on the operational API. Expose stable key, type, unit, domain, scope, catalogue version, shipped value and applicable fallback. Tools owns labels and search. | Compare definitions with independent startup and validation examples, including N=2 shipped, fallback 1, legal edits and fixed durations. No I/O, second validation policy or GUI exposure. | Withdraw definitions and dependent catalogue changes. Hold T3 only; T1, T2 and GUI need no catalogue. |

### Interaction and GUI

| Phase / owner | Entry | Change and compatibility path | Advance only if | Abort path |
|---|---|---|---|---|
| I1 · Interaction | S4 | Build the new plain-value input and camera API. Replay left and right presses at the same source position, left-held moves and cancellation. Compare orientation and zoom with the existing Qt path. | Camera checks and Qt-free interaction tests pass; no GUI headers in the target. | Keep live Qt gesture handling. |
| I2 · Interaction | I1 | Add `Session`, command mapping, scheduled effects, `FrameView` and the startup façade. Inject virtual time and paint completions. No desktop switch yet. | Replay both modes, pauses, stale callbacks, reentrant paint notifications and same-frame edits against S4 fixtures. | Retain I1 and the live Qt clock. |
| G1 · GUI | I2 accepted, P4 passed, 13.4 passed, [recovery rehearsal](#rollback-and-point-of-no-return) recorded | Link Interaction. Open one `Session` per view from startup bytes or read error in both app and probe. Switch run state, AV and N together. `EmissionClock` becomes a Qt timer/signal adapter. Dispatch setters and apply the view before notifications. | One Simulation writer, at most one armed timer, coherent frame/phase, startup and lifecycle. Test deadlines, keyed wake/paint effects, stale and reentrant callbacks, delayed rendering and Held in both modes. Pass native gate. | Revert app, probe and ownership switch as one unit. |
| G2 · GUI | G1 | Route Qt hit-tested events to Interaction. Use returned camera values and the same view for hit tests, projection, preview and paint. Keep popup focus and event consumption in Qt. | Rendering, camera, popup, native and session checks pass after each switch. | Revert the affected input or presentation adapter. |
| G3 · GUI | G2; zero production callers and rehearsed recovery per removal | Remove `setPhase`/`setSimulationFrame` write access once synthetic callers use fixtures. Remove redundant fields, the direct Simulation link, references and bridge exceptions. Keep signal/probe behavior covered. | Fresh desktop and non-Qt builds, behavior matrix, native pass and clean production graph, including a Tools-free desktop. | Restore last adapter and its callers from the green predecessor. |
| M1 · GUI | G3 local pass | Move desktop sources into `src/gui/` separately from behavior changes. Keep `src/config.toml`, launcher paths, binary locations and test selectors stable. Do not split the suite here. | Clean build, launch, config lookup, probe, both DPRs, native checks and graph still pass. Repeat G3 on the joint revision. | Undo only the relocation and its path changes. |

### Tools

| Phase / owner | Entry | Change and compatibility path | Advance only if | Abort path |
|---|---|---|---|---|
| T1 · Tools | S4 accepted, P4 passed and 13.4 passed | Build optional `chaos-tools` with typed requests, results and diagnostics. Validate and run explicit cases against Simulation. `chaos-headless` in `cli/` only translates input, writes reports and maps exits. | C++ caller needs no CLI. [Library and CLI agree](#tools-gate) without Qt, Interaction, display or desktop settings. Products run with testing on and off. | Disable Tools and restore the prior build. Desktop stays unchanged. |
| T2 · Tools | T1 | Extend the same API with ordered replay, assertions, comparison, virtual cadence inputs and batches. Compare against frozen S4 fixtures without a desktop session. | Failure injection, identical repeats, case isolation, endpoint matrix and both input limits pass through library and CLI. | Keep the single-case API and matching CLI. |
| T3 · Tools | T2 and accepted D1 definitions | Extend the API with catalogue, immutable SQLite revisions, versioned TOML exchange and replay by exact revision. Hide storage, parser and runner internals from adapters. | Pass [standalone Tools and storage checks](#tools-gate). Rehearse [storage recovery](#rollback-and-point-of-no-return) before durable publication. | Freeze writes and follow the storage recovery procedure. |

### Final test optimization

G3 and T3 can close independently. After L2 and M1, rerun G3 and T3 on one integrated revision. GUI and Tools run the [joint desktop/CLI comparison](#tools-gate) on that revision. The program owner records the date, revision and passing results before clearing the entry and story gates for the single [GUI-led optimization story](../tickets/initiative-gui/tickets/epic-test-optimization/tickets/story-optimize-cross-module-test-coverage-and-execution.md). Use that revision as the integrated pre-split baseline.

| Order / owner | Action | Advance only if | Abort path |
|---|---|---|---|
| 1 · GUI with module owners | Retire `src/space-view-test.cpp` as a container. Compile separate sources for rendering, input, popups and run lifecycle. Keep Simulation, Interaction, Tools and Source Interaction suites Qt-free and organized by topic. Share only small test-only helpers. | Each module and topic runs independently. No renamed monolith or source that includes test bodies into one translation unit. Update [TESTING.md](../../../TESTING.md#suites-and-commands) and affected command references. Run every module and a focused case per topic; verify existing focused commands, config lookup and the two-process probe. | Restore the last green layout and registrations if any case becomes inaccessible. |
| 2 · GUI and second reviewer | Reconcile S0 and extraction checks against the new selectors. Compare original assertions with independent expectations. Before deleting a duplicate, link it to a passing replacement covering the same fault, inputs, tolerance and relevant environment. | Zero unmapped behaviors. Demonstrate fault detection in isolation, then restore the green fixture. Retain overlap for distinct risks, including widget integration, real timers, paint and load. | Keep or restore the original check before merge if proof is missing or a fault escapes. |
| 3 · GUI | Run the full serial reference first. Then run isolated suites in parallel. Serialize competing display, clock-sensitive and writable-fixture workloads. | Logs, working directories and execution intervals demonstrate isolation and identical case outcomes. Report parallel time separately from the [three serial measurements](#test-inventory-and-timings). | Revert unsafe scheduling to serial and resolve any discrepancy before acceptance. |
| 4 · GUI with Tools | Repeat clean desktop, module isolation, guard, no-interaction, behavior and Tools gates on the optimized revision. Run both GUI DPRs, both timing modes and the sequential [native X11 gate](#native-gui-gate) with a person. | G3, T3 and the joint comparison pass again on that same revision, with no unexplained skips or lost coverage. | Stop acceptance and restore the last green tests and registrations. Repeat the failed gate and full verification after correction. |

### New behavior

**After final parity, separate from migration:**

| Order / owner | Entry and scope | Required evidence or stop |
|---|---|---|
| 1 · GUI | Agree UX and responsiveness first. Give the GUI access to parameter editing, presets, experiments and results through the same Tools API as the CLI. Never access the database or launch the CLI from GUI. | Compare the same cases across adapters. Loading, saving and running leave the live session and startup bytes unchanged. Only explicit supported commands go through Interaction. Keep the Tools-free build; disable the feature on divergence. |
| 2 · Simulation | Implement source twist (*csavarodás*) only after the author provides behavior and examples. | Check approved examples and the reference run. Retain the old calculation if either fails. |
| 3 · Simulation | After twist, define source identity and snapshot compatibility for multiple **uncoupled** sources. | Prove independent observations with interactions disabled and preserve single-source results. Stop on unintended coupling. |
| 4 · Source Interaction | After uncoupled sources, implement only author-defined laws with approved examples, inputs, outputs, failure handling and time semantics. | Simulation supplies read-only observations, validates results and alone commits state. Reject partial updates. Keep the no-interaction path if a model fails. No evaluation in view, paint or report code. |

**Step is a separate change after parity.** Once its semantics are accepted, the core owner adds and tests the transition, the interaction owner maps the command, and the GUI owner adds any approved control. Tools can then replay that command. Check Paused/0, Paused/599, invalid phases, repeated steps, both resume schedules and Held. Do not add a third control during extraction: today's `runControls` asserts two buttons.

## Communication and decommission

| Work | Model | Accountability |
|---|---|---|
| Architecture and decisive review | Astra 6.3 | Resolve contract conflicts; approve state ownership, timing, dependency and durable-format switches against recorded evidence. |
| Medium-risk implementation and review | Terra 6.1 | Integrate adapters and CMake changes; review interaction, widget and storage changes. Escalate contract changes to Astra. |
| Bulk implementation and tests | DeepSeek V4.1 Flash | Apply bounded extractions, fixtures, matrices and mechanical moves once the relevant contract is fixed. |

Exclude Solt from every assignment, including fallback. This allocation governs development and review only. The runtime has no model dependency.

**Parallel ownership.** Assign one branch, worktree and private build directory per active stream and configuration. Each owner writes its module source, tests, local CMake and authorized story evidence. GUI owns legacy desktop paths until moved. Integration serializes root CMake, shared verification, boundary policy and common docs. The fixture owner coordinates shared fixture edits. Before changing an API or re-export, obtain provider and affected consumer approval for semantics, compatibility, tests and rollback. Architecture changes also need architecture approval. One integrator merges compatible support before consumer switches and reruns the guards. No worker approves its own exception.

Worktrees separate checkouts; file guards detect changes, not writes. The shared filesystem owner and failed local `bwrap` namespace trial do not prove isolation. If strict prevention is required, use separate identities with ACLs or a sandbox and external Git integration. Demonstrate permitted builds and evidence writes alongside denied protected edits, replacement, deletion, policy changes and writes via shared Git metadata. This [hardening](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#parallel-development-and-write-protection) is separate from the mandatory checks.

Before each switch, publish the affected API, owner, previous green commit and rollback step in the implementation record. After it, record the test commands, modes, DPRs, native findings, input fixtures and any unresolved discrepancy. Tell desktop users about any intentional new interaction separately. Keep the migration itself behavior-preserving.

Remove a compatibility adapter only after one complete integrated verification cycle on the replacement, a caller search showing zero remaining production users and a successful recovery rehearsal. Keep the Qt integration checks even when equivalent calculations have pure tests. The historical [deferred work](../tickets/initiative-chaos-simulation/deferred-work.md) remains outside this migration.

**Complete when:** the [final test optimization](#final-test-optimization) story is complete, the post-split revision passes G3, T3 and the joint desktop/CLI comparison, and the final build matches the [five-module graph](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#design-paradigm-and-boundaries). Record both joint receipts, the guard results and the no-interaction proof. New screens, Step and scientific work are not release gates.

### Sofia REPLAN proposal

**2026-12-28 · Proposed ticket changes only.** Apply the [owner's decisions AD-12–23](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#invariants-and-decisions) to the program and open scope. Keep existing IDs, closed stories, retrospectives and evidence. P1–P4, L1–L2, D1 and M1 are runbook labels, not allocated ticket IDs.

| Container | Proposed change |
|---|---|
| [Program](../program-chaos-simulation.md) and [breakdown](../tickets/tickets.toml) | Add `INIT-05` / `initiative-source-interaction` as child 5. Update ownership, permitted edges, shared prerequisites, local closures and both same-revision proofs in capabilities, boundaries and Done when. Track P1, P2 and P4 as ordered stories in a shared verification epic under Simulation. Integration owns P1 and P4. Gate P4 on P3 evidence, not the whole Interaction initiative. |
| [Simulation](../tickets/initiative-chaos-simulation/initiative-chaos-simulation.md) · INIT-01 | Remain open. Preserve seven historical epics and S0–S4. Add P2 value isolation, D1 definitions and L2 disabled-interaction parity as independent follow-ups. Keep multiple sources (CAP-6) here. Trace parked research (CAP-4) to the new owner without activating a law. |
| [Interaction](../tickets/initiative-interaction-engine/initiative-interaction-engine.md) · INIT-02 | Preserve I1–I2. Add P3 façade isolation and its reader proof. Keep user input and live orchestration here, not model calculations. |
| [Tools](../tickets/initiative-tools/initiative-tools.md) · INIT-03 | Make shared C++ API and thin CLI the deliverables from T1. Keep T1 → T2 → T3 and require D1 only for T3. |
| [GUI](../tickets/initiative-gui/initiative-gui.md) · INIT-04 | Keep G1 → G2 → G3. Add M1 as a separate mechanical move after G3, before optimization. Expand optimization to five owners. Park GUI experiment features with future UI (foundation CAP-5), outside parity. |
| Source Interaction · proposed INIT-05 | Add L1 target, minimal public boundary and independent test. Name Simulation as sole consumer. No research implementation. Include `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md` in `sources:` as for every sibling, alongside the program and both architecture documents. |

**Seven open stories.** Update each affected epic, breakdown entry, story requirements and verification together. Retain the existing human gates and independent high-risk reviews.

| Story | Proposed entry and acceptance delta |
|---|---|
| [T1 explicit case](../tickets/initiative-tools/tickets/epic-t1-headless/tickets/story-run-one-explicit-headless-case.md) | Add P4 gate. Require a direct typed caller, CLI parity, tests on/off and no Interaction dependency. |
| [T2 replay](../tickets/initiative-tools/tickets/epic-t2-scenarios/tickets/story-replay-and-compare-bounded-scenarios.md) | After T1, exercise replay directly in C++ and through the CLI. Preserve ordering, limits and failure cases. |
| [T3 presets](../tickets/initiative-tools/tickets/epic-t3-presets/tickets/story-save-and-replay-immutable-presets.md) | After T2 plus D1 evidence. Verify definition provenance, private storage, replay and recovery. No GUI prerequisite. |
| [G1 switch](../tickets/initiative-gui/tickets/epic-g1-session-switch/tickets/story-run-the-desktop-through-the-session.md) | Add P4 gate, not a renewed I2 blocker. Require isolated fixtures, prior-green rehearsal, one writer, real Qt delivery and native sign-off. |
| [G2 presentation](../tickets/initiative-gui/tickets/epic-g2-presentation/tickets/story-route-input-and-paint-through-one-view.md) | After G1, verify façade-only input and observations, coherent paint and native parity. No file relocation or new controls. |
| [G3 cleanup](../tickets/initiative-gui/tickets/epic-g3-cleanup/tickets/story-remove-legacy-writers-after-parity.md) | After G2, expire production exceptions. Require zero callers, recovery, negative checks, Tools-free desktop and native proof. No T3 prerequisite. |
| [Optimization](../tickets/initiative-gui/tickets/epic-test-optimization/tickets/story-optimize-cross-module-test-coverage-and-execution.md) | Keep one story. Require M1, L2 and recorded joint evidence before entry. Extend suite ownership and isolation to the fifth module. Repeat all gates after the split. |

**Gate mechanics for the replan:**

1. Keep local `after` order in the initiative breakdown, epic frontmatter and matching story entries/files. Express P1 → P2 → P3 → P4 → 13.4, 13.4 → L1 → L2 and 13.4 → D1 at the named milestones; T1 and G1 also wait behind 13.4. Use local gates for cross-initiative evidence: a parent `after` waits for the entire provider initiative, while child `next` can bypass it. Never close an initiative to unlock one story.
2. Mirror each pending external prerequisite in the entry's `unknown` and the story's `Unknown:` note, following the [optimization entry](../tickets/initiative-gui/tickets/epic-test-optimization/tickets/tickets.toml) and story. P3 needs the P2 story receipt, not closure of the epic containing P4. Add P4 and 13.4 to all three parallel starts, D1 to T3 and extend the existing optimization gate. Do not run 13.4 in parallel with D1 because D1 documents its tests in the final Simulation guide. Do not reinstate the cleared S4 or I2 dependencies.
3. Before clearing both copies, the program owner records the date, integrated revision, provider result and passing checks for P4 and 13.4. Check program and child status, trace and next selections against the intended order. A missing receipt keeps that gate closed. Record post-split results separately before migration acceptance.

## Open questions

| Item | Owner and trigger | Effect on order |
|---|---|---|
| Step behavior | Product owner before enabling Step in interaction or GUI. See the [open Step decision](../arch-spine-chaos-modules/arch-spine-chaos-modules.md#open-questions). | Gates only the new Step change. |
| Desktop responsiveness | [S0 native baseline recorded](#scope-and-blast-radius). If an objective input-to-display limit is needed, the product owner must define the hardware and threshold before using it as a release criterion. | G1 still requires its own native check. The baseline establishes no latency guarantee. |
| Scientific acceptance | Research owner supplies a falsifiable case before model work. Research and Simulation owners settle history, multi-frame advances, Drop, edits, replay and invalid results before a history-dependent law. | No effect on the structural leaf, reference run or migration. |
