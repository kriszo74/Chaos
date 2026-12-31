---
title: "GUI testing guide"
owner: gui
status: active
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash); GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# GUI testing guide

**Owner:** GUI module owner. This guide is subordinate to the Integration-owned [central index](../../TESTING.md) and references its shared rules instead of overriding them.

## Owned behaviors and files

GUI owns the app, startup I/O, Qt events, hit testing, controls, focus, popups, palette (`src/gui/colors.cpp`), preview, projection, shading, timer and paint adapters. The desktop sources and Qt suite live in `src/gui/`; launcher scripts and `src/config.toml` stay in `src/`. `src/gui/CMakeLists.txt` owns the GUI targets.

Current GUI test files and entry points:

- `src/gui/space-view-test.cpp` — the current desktop Qt `QTest` suite.
- `src/gui/session-driver-test.cpp` — dedicated Qt session-driver and desktop lifecycle checks, invoked by selectors in `space-view-test`.
- `src/gui/session-input-presentation-test.cpp` — session-backed Qt input routing, hit targets/overlay consumption, camera phases, command path and coherent presentation checks, invoked by selectors in `space-view-test`.
- `src/gui/session-popup-test.cpp` — session-backed popup accessibility/focus, effects, coexistence and Held endpoint checks, invoked by selectors in `space-view-test`.
- `src/gui/main.cpp` — the `chaos` app and test-only `chaos-session-probe` entry (`CHAOS_SESSION_PROBE=1`).
- `src/gui/CMakeLists.txt` — registers `space-view`, `chaos`, and under `BUILD_TESTING` `space-view-test`, `chaos-session-probe`, `space-view` and `space-view-dpr2`.
- `tests/gui/portable-scripts-test.sh` — direct-run shell checks for `src/compile.sh` build-commit recording, `src/run-portable.sh`, `src/handoff.sh` and the shared `src/portable-config.sh` key-set helper; run `bash tests/gui/portable-scripts-test.sh`.

## Current desktop Qt suite

- `space-view-test` is the desktop Qt `QTest` executable registered as `space-view` and `space-view-dpr2` (`QT_SCALE_FACTOR=2`). It covers geometry/config/color, popup/preview/motion/run-control/held-endpoint behavior and `chaos-session-probe` process wiring, plus the session-backed input/presentation and popup topic checks. `chaos-session-probe` is built from `src/gui/main.cpp` with `CHAOS_SESSION_PROBE=1`. The suite keeps `QFINDTESTDATA("../config.toml")` lookup so `src/config.toml` stays the shipped startup fixture.
- Build all targets with `cmake --build build/space-view --parallel 3`.
- Run one desktop test function with `./build/space-view/space-view-test <function> [-platform offscreen]`; prefix `QT_SCALE_FACTOR=2` for DPR 2. For example, `./build/space-view/space-view-test geometryDesktopHelperForwardsCore -platform offscreen` and `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test geometryDesktopHelperForwardsCore -platform offscreen`.
- List the registered test functions with `QT_QPA_PLATFORM=offscreen ./build/space-view/space-view-test -functions`; the query still loads a Qt platform plugin, so pass `QT_QPA_PLATFORM=offscreen` when `libxcb-cursor0` is not on the loader path.
- Session adapter selectors: `sessionDriverLifecycleTest`, `sessionDesktopLifecycleTest`, `sessionDesktopDraftInputTest`, `sessionDriverDelayedPaintAndReadErrorTest`, `sessionDriverReentrantCancellationTest`, `sessionDriverStalePaintTokenTest`, `sessionDriverStaleWakeTokenTest`, `sessionDriverHeldEndpointTest` and `sessionDesktopHeldEndpointTest`. Run them at both DPRs; each endpoint selector runs both timing modes through frame 600 and takes at least 20 seconds.
- Session presentation topic selectors (G2): `sessionInputRoutingTest`, `sessionCameraPhasesTest`, `sessionCommandPathTest`, `sessionCoherentPresentationTest`, `sessionPopupAccessibilityFocusTest` and `sessionPopupEffectsCoexistenceTest`. Run them at both DPRs: `./build/space-view/space-view-test <selectors> -platform offscreen` and `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test <selectors> -platform offscreen`.
- The canonical full desktop run is `ctest --test-dir build/space-view --output-on-failure` from the central index; it runs both offscreen DPR suites and all Qt-free suites sequentially; the central index owns the current roster and count. Use `ctest --test-dir build/space-view -R '^space-view(-dpr2)?$' --output-on-failure` only for focused desktop registration checks, never to replace the full gate on the final code state.
- Recent full desktop runs have taken about 10–13 minutes; allow for longer runs and follow the central index's runtime estimate, foreground timeout and background continuation rule.

## Desktop fixture and parity checks

- Geometry, roles and startup rules are owned by their pure suites; Qt tests retain the independently named desktop checks against the Interaction seam and literal or independent oracle expectations: `geometryDesktopHelperForwardsCore` compares `Session::view().snapshot` geometry at every frame/AV/resolution plus invalid startup resolution fallback and virtual wake frame-0/Held-600 boundaries; `roleAdapterColorMapping` checks production `Session::view().roles` against literal Chosen/Paired/Hidden expectations across alternating/complementary configurations and palette source-role mapping; `startupDecoderLegacyParity` checks production Session settings and test-local file readers against the literal case values; `startupDecoderProbeWiring` checks the process edge. Rendered-surface coverage remains in the desktop suite.
- AD-18 ownership: `geometry-test`, `roles-test`, `startup-test`, `state-test`, `snapshot-test` and `schedule-test` own the simulation core; real-timer checks stay in `space-view-test`. The desktop app and probe open one Interaction `Session` through `EmissionClock::open`; `SessionDriver` owns the single `QChronoTimer` scheduling edge and `EmissionClock` is the Qt signal/state adapter that presents views and exposes phase/handling/commands. `SpaceView` resolves hit targets and dispatches pointer/wheel events and popup effects through the attached `SessionDriver`, derives projection, hit testing, preview, palette roles and paint from the presented `FrameView`, and has no legacy frame/phase/config writers or detached synthetic state; detaching closes popups, clears pending popup state and resets to the default presented view. Qt tests that need a specific frame, phase, AV, resolution, alternating, complementary or preview configuration build a fresh-session fixture view from startup config bytes and drive it deterministically with virtual monotonic wake deadlines. The fixture observes whichever `SessionDriver` is actually attached, records semantic camera inputs against it and replays that history across its own rebuilds, while never replacing an externally attached `EmissionClock` driver. Adapter-named desktop checks compare production `Session::view()` snapshots/roles (including startup resolution fallback and virtual wake frame/clamp boundaries) against independent test-local formulas or literal expected values, and startup decoding compares both the production Session settings and test-local file readers against the literal case expectations. `space-view-test` retains `cameraEngineParity` (the only Qt test consumer of the pure camera API, under its named test-only exception), real timer/paint/DPR checks and the session presentation and popup checks through the public Interaction facade.
- Named test-only exceptions for private camera/input parity access and the fresh-session Interaction fixture live in [tests/architecture/inventory.md](../architecture/inventory.md); keep those selectors and exceptions intact until their recorded triggers.

## Native X11 check

- Native GUI checks use `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run native GUI tests sequentially on `DISPLAY=:0`, never concurrently with another app window. The central index owns this cross-worktree display serialization rule.
- For popup, overlay, input, layout or minimum-size changes, follow `REVIEW.md` and run the native X11 check, not only the offscreen suites. Run each affected native selector sequentially in its own process after the manual check (Qt's accessible-interface cache can reuse stale entries when multiple window tests share one xcb process), for example:
  `for selector in resolutionPopupLayoutAndAccessibility resolutionPopupCoexistence resolutionPopupControlsAndMinimumView resolutionPopupKeyboardAndDismissal resizeKeepsSourceAndControlsAccessible colorControlKeyboardAndDirtyAv resolutionPopupRightClickPlacement popupAtMinimumViewSize clampPopupKeepsControlsAccessible sessionInputRoutingTest sessionCameraPhasesTest sessionCommandPathTest sessionCoherentPresentationTest sessionPopupAccessibilityFocusTest sessionPopupEffectsCoexistenceTest; do LD_LIBRARY_PATH="$PWD/build/toolchain/runtime/usr/lib/x86_64-linux-gnu" DISPLAY=:0 QT_QPA_PLATFORM=xcb ./build/space-view/space-view-test "$selector"; done`
- A plain xcb direct run can fail to load the Qt xcb plugin because the bundled `libxcb-cursor0` is not on the default loader path; prefix the selector command with `LD_LIBRARY_PATH="$PWD/build/toolchain/runtime/usr/lib/x86_64-linux-gnu"` as shown above (also needed during recovery rehearsals in a fresh worktree).

## Coverage boundary

- GUI owns the current desktop Qt suite (`src/gui/space-view-test.cpp`), rendered-surface checks, Qt event conversion, popup/focus/accessibility/layout, native X11 checks, real timer/paint observations, DPR 2 and `chaos-session-probe` process wiring until the final test optimization.
- GUI does not own primary pure Simulation or Interaction rules; those belong to the module guides. The session owns the live run and the G2 view; `SpaceView` presents the session's coherent view and effects. This guide does not invent Tools or Source Interaction suites.

## Outside-module checks

- Changes to shared Simulation or Interaction public/value headers require the provider suites, affected GUI parity selectors, the full desktop suite and the Qt-free core gate per the central index, and an Integration decision.
- Changes to the Simulation-owned shared fixture `tests/simulation/fixtures.h` require the central shared-fixture gate rule and an Integration decision; no GUI suite includes it directly, so rerun affected GUI parity checks only when Interaction/Simulation behavior or fixtures change.
- Guard details and exception ownership are in [tests/architecture/inventory.md](../architecture/inventory.md); do not edit central `TESTING.md`, allowlist, inventory, global shared files or add `tests/architecture/TESTING.md` from this guide.

## Conventions

- Add new tests next to their topic group in `src/gui/space-view-test.cpp` and keep existing tests green; when a UI layout or minimum view size changes, update geometry expectations in the same change. For popup, overlay or minimum-size changes, follow `REVIEW.md` and run the native X11 check, not only the offscreen suites.

## When to run

| Change type | Required suites or decision |
| --- | --- |
| Module-private GUI change (`src/gui/space-view-test.cpp`, current desktop `src/gui/` sources, popup/layout/rendering changes) | Focused `space-view-test <function> -platform offscreen` at default DPR and with `QT_SCALE_FACTOR=2` for iteration; the full desktop suite and Qt-free core gate once on the final code state per the central index; run the native X11 check for popup, overlay, input, layout or minimum-size changes; the G2 selectors are `sessionInputRoutingTest`, `sessionCameraPhasesTest`, `sessionCommandPathTest`, `sessionCoherentPresentationTest`, `sessionPopupAccessibilityFocusTest` and `sessionPopupEffectsCoexistenceTest`. |
| Portable launcher, handoff, config-helper or compile build-record shell change (`src/compile.sh`, `src/run-portable.sh`, `src/handoff.sh`, `src/portable-config.sh`, `tests/gui/portable-scripts-test.sh`) | `bash tests/gui/portable-scripts-test.sh`; `./src/compile.sh`; the Qt-free selector and `python3 tests/architecture/test_guards.py --root .` per the central index; full desktop suite once on the final code state per the central index. |
| Shared public API or value change affecting GUI (Simulation or Interaction headers under `src/*/include` or `src/*/values/include`) | Provider module suites, affected GUI parity selectors at both DPRs, the full desktop suite and the Qt-free core gate on the final code state per the central index, and an Integration decision. |
| Shared-fixture change (`tests/simulation/fixtures.h`) | No GUI suite consumes the fixture directly; Integration decides whether GUI parity selectors need a rerun, and the Simulation fixture owner runs the shared gate rule. |
| Global shared-file change (`TESTING.md`, root CMake, `AGENTS.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, shared scripts) | Do not edit here; requires an Integration decision and central gates. |
| Documentation-only change to this guide | No runtime suite rerun is required; run the documentation parity/scope check and request an Integration decision for any shared-index change. |
