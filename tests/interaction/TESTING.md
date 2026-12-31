---
title: "Interaction testing guide"
owner: interaction
status: active
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash); GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Interaction testing guide

**Owner:** Interaction module owner. This guide is subordinate to the Integration-owned [central index](../../TESTING.md) and references its shared rules instead of overriding them.

## Owned behaviors and files

Interaction owns one desktop `Session`, gestures, semantic keyboard and run commands, camera, scheduling orchestration and repaint requests. It excludes Qt events, drawing, popup layout, alternate simulation state and tool storage. The public façade is `src/interaction/include` (`chaos/interaction/{values.h,input.h,session.h}`); private policy and implementations stay under `src/interaction/internal/`.

Owned test files are the three suites under `tests/interaction/`; `tests/interaction/CMakeLists.txt` registers them.

## Suites and commands

| Executable | CTest case | Owned test file and scope |
| --- | --- | --- |
| `camera-test` | `chaos-interaction-camera` | `tests/interaction/camera-test.cpp`: private `Camera` policy and orbit/zoom oracles. |
| `input-test` | `chaos-interaction-input` | `tests/interaction/input-test.cpp`: private `InputEngine` pointer/gesture policy and phase isolation. |
| `session-test` | `chaos-interaction-session` | `tests/interaction/session-test.cpp`: public `Session` façade, dispatch, `FrameView`, virtual time and callbacks. |

Direct and focused commands after the Qt-free build (`build/chaos-core`, or `build/space-view` for the desktop build):

- `./build/chaos-core/camera-test`, `./build/chaos-core/input-test`, `./build/chaos-core/session-test` — each plain C++ executable runs all checks in its own test file.
- `ctest --test-dir build/chaos-core -R '^chaos-interaction-camera$' --output-on-failure`, `ctest --test-dir build/chaos-core -R '^chaos-interaction-input$' --output-on-failure` and `ctest --test-dir build/chaos-core -R '^chaos-interaction-session$' --output-on-failure` run one owned suite.
- During iteration, use the shared iteration selector or Qt-free core gate from the central index; the full desktop and Qt-free gates remain governed by the central index.

## Fixture use

- Interaction consumes the Simulation-owned test-only shared fixture `tests/simulation/fixtures.h` via `../simulation/fixtures.h` and maps its phase/role/outcome types to Interaction aliases. It has no production includes or helper calls.
- `input-test` includes the shared fixture for phase isolation; `session-test` includes it for replay assertions and names the `chaos::simulation::fixtures` namespace. The named test-only exceptions in [tests/architecture/inventory.md](../architecture/inventory.md) cover these accesses and `input-test`'s direct Simulation link.
- Shared fixture changes follow the central shared-fixture gate rule and require rerunning the Interaction suites.

## Evidence mappings

- I1 S0-intent replay mapping:

  | S0 intent | Pure replay coverage | Qt-only residual checks |
  |---|---|---|
  | background drag | `camera-test` `checkBackgroundDragGolden`; `input-test` `checkBackgroundDragReplay` | Qt event conversion and live orbit parity (`liveInputAndBackground`, `cameraEngineParity`) |
  | diagonal coalescing | `camera-test` `checkDiagonalSplitGolden`, `checkOrbitMatrixAndOracle` | Qt event coalescing (`diagonalOrbitIgnoresEventCoalescing`) and live parity |
  | vertical crossing/reversal | `camera-test` `checkVerticalReversalGolden`, `checkOrbitMatrixAndOracle` | live restart path (`orbitThroughVerticalAndRestart`) and parity |
  | wheel/fallback/limits | `camera-test` `checkWheelGoldenAndMatrix`; `input-test` `exercisePhaseIsolation` wheel dispatch | Qt wheel conversion/limits (`wheelDirectionAndLimits`) and parity |
  | source click/threshold | `input-test` `checkSourceClickAndThreshold`, `checkSourceDragAnchor`, custom 50/4 thresholds, diagonal Manhattan cases; S0 golden axis values in `camera-test`/`input-test` | 24x24 source hit box, Qt event conversion, `QApplication::startDragDistance` default, popup routing/consumption and live threshold parity (`cameraEngineParity`) |
  | cancellation | `input-test` `checkCancellation` | live event routing/consumption remains Qt-only |
  | right press | `input-test` `checkRightPressAndOverlay` | popup placement/geometry, control-bar/popup ignore rules and overlay routing/consumption (`resolutionPopupRightClickPlacement` and related Qt popup checks) |
  | overlay | `input-test` `checkRightPressAndOverlay` (ignored targets and Left release clearing) | live overlay press routing/consumption and popup coexistence routing (`gui-popup-test` and `gui-run-lifecycle-test` checks) |
  | phase isolation | `input-test` `checkPhaseIsolationWithS4Fixtures` | live Qt timer/paint ownership and phase presentation remain in the GUI topic suites |

- I2 S0/S4 evidence mapping (pure `chaos-interaction-session`; no desktop wiring):

  | S0/S4 evidence | Pure session coverage | Retained Qt live-owner residual checks |
  |---|---|---|
  | S4 reference trace (`Start`/`Pause`/edits/`Resume`/`Held`/`Stop`; trace starts at AV 0.5, preconditioned by `SetAv(0.5)` from session AV 0.0 with +1 revision offset) | `runReferenceTrace(false/true)` across both display flags plus `checkDispatchOrderCoherenceAndValidation` | Desktop session-driver and `EmissionClock` lifecycle checks remain in `gui-run-lifecycle-test` |
  | session-reachable frame deadlines, early wake, Drop/Slowdown due frames and 600 cap | `checkDropDeadlinesEarlyWakeDelayedAndCap`, `checkSlowdownPaintAndArming`, `checkPauseResumeFractionalSlot`, `checkTimeArithmeticEdges` | Pure schedule deadlines are owned by `schedule-test` (`chaos-simulation-schedule`); real timer deadlines and delayed rendering remain in `gui-run-lifecycle-test` (`delayedRendering`, timing-mode checks); `frameDeadlines` is retired |
  | delayed rendering and paint acknowledgement | `checkSlowdownPaintAndArming`, `checkSlowdownFullRunAndResume` | Real `framePainted` delivery, paint timing and rendering remain Qt-owned |
  | pause/held/fractional slot and restart reset | `checkPauseResumeFractionalSlot`, `checkSlowdownFullRunAndResume`, `checkTokenLifecycleAndInvalidation` | Live pause/held timers and run-control presentation remain in `gui-run-lifecycle-test` |
  | stale, repeated, wrong-kind, prior-generation/run/frame callbacks and same-frame edits | `checkTokenLifecycleAndInvalidation`, `checkSlowdownPaintAndArming`, `checkCameraInEveryPhaseAndPendingPaint` | Real reentrant paint/timer delivery and DPR 2 behavior remain in `gui-run-lifecycle-test` |
  | startup bytes/read error/invalid config | `checkOpenDiagnosticsAndInitialView` | `QFile`/probe lookup stays in `main.cpp` and `gui-run-lifecycle-test` |
  | camera/zoom in every phase | `checkCameraInEveryPhaseAndPendingPaint` | Live `SpaceView` gestures and `cameraEngineParity` remain in `gui-input-test` |

  The pure session suite does not exercise desktop wiring. The desktop and probe open an Interaction `Session` through `EmissionClock::open`; `SessionDriver` owns the timer scheduling edge and `SpaceView` routes input through the attached driver. The GUI topic suites run at both offscreen DPRs.

## Coverage boundary

- Interaction owns pure pointer/gesture/camera policy, the public `Session` façade, dispatch order, coherent `FrameView` values, virtual-time scheduling, tokens, callbacks and retained-view copies.
- Interaction does not own Qt event conversion, widget hit testing, popup placement/focus/accessibility, painting/rendering, real timers or DPR 2 presentation. Those live in the split desktop topic suites under the GUI guide; `space-view-test` is only the compatibility dispatcher. The Qt-only residual column above records each boundary.
- `camera-test` and `input-test` include the private Interaction policy headers; `session-test` and production consumers use the public façade only. `input-test` links `chaos-simulation` and includes its operation header/fixture only for named phase-isolation checks under the test-only exceptions recorded in `tests/architecture/inventory.md`.

## Outside-module checks

- Changing public Interaction headers under `src/interaction/include` requires the three Interaction suites, affected GUI/consumer checks per the central shared gate rule and an Integration decision.
- Changing Simulation API/value headers or `tests/simulation/fixtures.h` requires the Simulation guide's suites plus the Interaction suites and an Integration decision.
- Guard policy details and test-only exception ownership live in [tests/architecture/inventory.md](../architecture/inventory.md); do not edit the central `TESTING.md`, allowlist, inventory or global shared files from this guide. Live Qt residual checks belong in [tests/gui/TESTING.md](../gui/TESTING.md).

## When to run

| Change type | Required suites or decision |
| --- | --- |
| Module-private Interaction change (for example `src/interaction/internal/`, an Interaction test file or this guide) | Owned Interaction suites `chaos-interaction-camera`, `chaos-interaction-input` and `chaos-interaction-session` (or the affected focused suites); run the guard entry and final gates per the central index. |
| Shared Interaction API/value change (`src/interaction/include/**`) | All three Interaction suites, affected GUI checks in [tests/gui/TESTING.md](../gui/TESTING.md), the guard entry and an Integration decision. |
| Consumed shared Simulation API/value change (`src/simulation/include/**`, `src/simulation/values/include/**`) | All three Interaction suites plus the provider Simulation suites and an Integration decision. |
| Shared-fixture change (`tests/simulation/fixtures.h`) | All consuming Interaction suites (`input-test`, `session-test` and any fixture-backed replay checks), Simulation suites and an Integration decision. |
| Global shared-file change (`TESTING.md`, root CMake, `AGENTS.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, shared scripts) | Do not edit here; requires an Integration decision and central gates. |
| Documentation-only change to this guide | No runtime suite rerun is required; run the documentation parity/scope check and request an Integration decision for any shared-index change. |
