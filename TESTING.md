---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Testing

## Build options

- `CHAOS_BUILD_GUI` (default `ON`) gates Qt discovery and all GUI targets (`space-view`, `chaos`, `space-view-test`, `chaos-session-probe`). With `-DCHAOS_BUILD_GUI=OFF`, the standard C++ `chaos-simulation` and `chaos-interaction` libraries and their non-Qt tests remain available.
- `BUILD_TESTING` (default `ON`) is independent of `CHAOS_BUILD_GUI`. Qt-free builds register the nine behavior suites and `chaos-architecture-guards`; `space-view` and `space-view-dpr2` require both `BUILD_TESTING=ON` and `CHAOS_BUILD_GUI=ON`.
- `chaos-simulation` exports `src/simulation/include` and `src/simulation/values/include`; implementations stay under `src/simulation/internal/`. `chaos-interaction` exports the public façade root `src/interaction/include` (`chaos/interaction/{values.h,input.h,session.h}`) and the approved Simulation value root `src/simulation/values/include`; policy and implementations stay under `src/interaction/internal/`. Boundary rules, exceptions, fixtures and P2/P3 receipts are in `tests/architecture/inventory.md`.

## Suites and commands

- Full desktop suite (once, on the final code state): `ctest --test-dir build/space-view --output-on-failure` runs the two offscreen Qt suites and the ten Qt-free suites (12 total). It takes about 8–9 minutes, must run sequentially, and uses a 600000 ms foreground timeout with background continuation if it exceeds the cap. Do not rerun it for receipt-only or documentation-only commits.
- Iteration selector: `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` (the ten Qt-free suites, about 1 minute), plus focused test functions.
- Qt-free core gate: `cmake -S . -B build/chaos-core -DCHAOS_BUILD_GUI=OFF -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON && cmake --build build/chaos-core --parallel 3 && ctest --test-dir build/chaos-core --output-on-failure --no-tests=error`. It must succeed without Qt discovery.
- Architecture/task-scope guards: policy is `tests/architecture/allowlist.json`; `guard.py` checks graph/exports/includes/closures/references and git scope; `test_guards.py` (`chaos-architecture-guards`) runs positive/negative fixtures and the live reader/negative compile checks. Run `python3 tests/architecture/test_guards.py --root .`. Local verification is `tests/architecture/run-local-verification.sh <scope.json>`; integration is `tests/architecture/run-integration-check.sh <scope.json>` (also runs the isolation matrix). On a clean candidate, commit code and the trusted scope record first, run local verification and integration once, then make receipt/inventory/result updates as a record-only commit; do not rerun the full desktop suite or integration for that record-only commit. Detailed rules, reader/negative fixtures and receipts are in `tests/architecture/inventory.md`.
- Run a suite directly as `./build/chaos-core/<exe>` (or `./build/space-view/<exe>`), or via `ctest --test-dir build/chaos-core -R '^<ctest-name>$' --output-on-failure`.

| Executable | CTest case | Owner / scope |
| --- | --- | --- |
| `geometry-test` | `chaos-simulation` | `tests/simulation/geometry-test.cpp`: geometry matrix, clamping and oracle. |
| `roles-test` | `chaos-simulation-roles` | `tests/simulation/roles-test.cpp`: source/shell classification and independent oracles. |
| `startup-test` | `chaos-simulation-startup` | `tests/simulation/startup-test.cpp`: `parseStartup` rules, fallbacks and diagnostics. |
| `schedule-test` | `chaos-simulation-schedule` | `tests/simulation/schedule-test.cpp`: `FrameSchedule` deadlines and virtual-time trace. |
| `state-test` | `chaos-simulation-state` | `tests/simulation/state-test.cpp`: `Simulation` lifecycle, validation, commands and immutability. |
| `snapshot-test` | `chaos-simulation-snapshot` | `tests/simulation/snapshot-test.cpp`: owned snapshots and `classify`. |
| `camera-test` | `chaos-interaction-camera` | `tests/interaction/camera-test.cpp`: private `Camera` policy and orbit/zoom oracles. |
| `input-test` | `chaos-interaction-input` | `tests/interaction/input-test.cpp`: private `InputEngine` pointer/gesture policy and phase isolation. |
| `session-test` | `chaos-interaction-session` | `tests/interaction/session-test.cpp`: public `Session` façade, dispatch, `FrameView`, virtual time and callbacks. |

- `space-view-test` is the desktop Qt `QTest` executable registered as `space-view` and `space-view-dpr2` (`QT_SCALE_FACTOR=2`). It covers geometry/config/color, popup/preview/motion/run-control/held-endpoint behavior and `chaos-session-probe` process wiring. `chaos-session-probe` is built from `src/main.cpp` with `CHAOS_SESSION_PROBE=1`.
- Run one desktop test function with `./build/space-view/space-view-test <function> [-platform offscreen]`; prefix `QT_SCALE_FACTOR=2` for DPR 2. Build all targets with `cmake --build build/space-view --parallel 3`.
- Native GUI checks use `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run native GUI tests sequentially on `DISPLAY=:0`, never concurrently with another app window.

## Evidence mappings

- `tests/simulation/fixtures.h` is a test-only, repo-relative shared fixture header (same-directory suites use `"fixtures.h"`; interaction uses `../simulation/fixtures.h`). It provides the reference trace, frame-600 endpoint counts, shell-role samples, schedule deadlines/cases, source boundaries, validation/rejection cases and reason codes, with no production includes or helper calls. Interaction consumers map its phase/role/outcome types to Interaction aliases.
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
  | overlay | `input-test` `checkRightPressAndOverlay` (ignored targets and Left release clearing) | live overlay press routing/consumption and popup coexistence routing (`space-view-test` popup checks) |
  | phase isolation | `input-test` `checkPhaseIsolationWithS4Fixtures` | live Qt timer/paint ownership and phase presentation remain in Qt suites until G1/G2 |

- I2 S0/S4 evidence mapping (pure `chaos-interaction-session`; no desktop wiring):

  | S0/S4 evidence | Pure session coverage | Retained Qt live-owner residual checks |
  |---|---|---|
  | S4 reference trace (`Start`/`Pause`/edits/`Resume`/`Held`/`Stop`; trace starts at AV 0.5, preconditioned by `SetAv(0.5)` from session AV 0.0 with +1 revision offset) | `runReferenceTrace(false/true)` across both display flags plus `checkDispatchOrderCoherenceAndValidation` | Desktop `SpaceView`/`EmissionClock` lifecycle remains unchanged until G1 |
  | session-reachable frame deadlines, early wake, Drop/Slowdown due frames and 600 cap | `checkDropDeadlinesEarlyWakeDelayedAndCap`, `checkSlowdownPaintAndArming`, `checkPauseResumeFractionalSlot`, `checkTimeArithmeticEdges` | Real timer deadlines and delayed rendering remain in `space-view-test` (`frameDeadlines`, `delayedRendering`, timing-mode checks) |
  | delayed rendering and paint acknowledgement | `checkSlowdownPaintAndArming`, `checkSlowdownFullRunAndResume` | Real `framePainted` delivery, paint timing and rendering remain Qt-owned until G1/G2 |
  | pause/held/fractional slot and restart reset | `checkPauseResumeFractionalSlot`, `checkSlowdownFullRunAndResume`, `checkTokenLifecycleAndInvalidation` | Live pause/held timers and run-control presentation remain in `space-view-test` |
  | stale, repeated, wrong-kind, prior-generation/run/frame callbacks and same-frame edits | `checkTokenLifecycleAndInvalidation`, `checkSlowdownPaintAndArming`, `checkCameraInEveryPhaseAndPendingPaint` | Real reentrant paint/timer delivery and DPR 2 behavior remain in `space-view-test` |
  | startup bytes/read error/invalid config | `checkOpenDiagnosticsAndInitialView` | `QFile`/probe lookup stays in `main.cpp` and `space-view-test` until G1 |
  | camera/zoom in every phase | `checkCameraInEveryPhaseAndPendingPaint` | Live `SpaceView` gestures and `cameraEngineParity` remain in `space-view-test` until G2 |

  The session suite deliberately does not switch the desktop: `EmissionClock` remains the only live run owner, `SpaceView` keeps its Qt gesture handler, and both offscreen DPR suites must pass unchanged.

## Conventions

- Test oracles derive expected values from the specification formulas or predicates, not by repeating production expressions or calling production helpers; use production helpers only for explicit adapter-parity and legacy regression checks.
- Geometry, roles and startup rules are owned by their pure suites; Qt tests retain legacy classification/adapter checks (`geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity`, `startupDecoderProbeWiring`) and rendered-surface coverage.
- AD-18 ownership: `geometry-test`, `roles-test`, `startup-test`, `state-test`, `snapshot-test` and `schedule-test` own the simulation core; the desktop `FrameSchedule` adapter, `EmissionClock` and real-timer checks stay in `space-view-test`. `camera-test` and `input-test` include the private Interaction policy headers; `session-test` and production consumers use the public façade only. `space-view-test` retains the live Qt gestures, `cameraEngineParity` (the only Qt test consumer of the pure camera API, under its named test-only exception) and real timer/paint/DPR checks; `SpaceView` and `EmissionClock` remain the live desktop path until G1/G2.
- Add new tests next to their topic group in `src/space-view-test.cpp` and keep existing tests green; when a UI layout or minimum view size changes, update geometry expectations in the same change. For popup, overlay or minimum-size changes, follow `REVIEW.md` and run the native X11 check, not only the offscreen suites.
