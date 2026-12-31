---
title: "GUI testing guide"
owner: gui
status: active
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash); GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# GUI testing guide

**Owner:** GUI module owner. This guide is subordinate to the Integration-owned [central index](../../TESTING.md) and references its shared rules instead of overriding them.

## Owned behaviors and files

GUI owns the app, startup I/O, Qt events, hit testing, controls, focus, popups, palette (`src/gui/colors.cpp`), preview, projection, shading, timer and paint adapters. The desktop sources and Qt suites live in `src/gui/`; launcher scripts and `src/config.toml` stay in `src/`. `src/gui/CMakeLists.txt` owns the GUI targets.

Current GUI test files and entry points:

- `src/gui/gui-test-support.h` — shared test-only support header in an anonymous namespace: constants, `FixtureView`/`ObservedView`, config/session helpers, geometry/role/impulse oracles and pixel/render helpers. It carries no test bodies and includes no internal Interaction headers.
- `src/gui/gui-rendering-test.cpp` — rendering topic QTest executable `gui-rendering-test`: resolution forms, palette definitions/recolor, geometry/role adapter parity, projected motion, wave forms, translucent surfaces, boundary coverage and preview circle geometry.
- `src/gui/gui-input-test.cpp` — input topic QTest executable `gui-input-test`: camera/gesture parity, live input, wheel limits, projection and resize checks. This is the only Qt suite source including `../interaction/internal/{camera,input}.h`, for `cameraEngineParity`; it also links the session-backed `sessionInputRoutingTest`, `sessionCameraPhasesTest`, `sessionCommandPathTest` and `sessionCoherentPresentationTest` wrappers.
- `src/gui/gui-popup-test.cpp` — popup topic QTest executable `gui-popup-test`: color control, popup accessibility/keyboard/dismissal/clamping, source and resolution popups, and session-backed `sessionPopupAccessibilityFocusTest`/`sessionPopupEffectsCoexistenceTest` wrappers.
- `src/gui/gui-run-lifecycle-test.cpp` — run-lifecycle topic QTest executable `gui-run-lifecycle-test`: startup/configuration/probe checks, run controls, held endpoint, timing modes, load and lifecycle checks, plus the nine session-driver/lifecycle wrapper selectors.
- `src/gui/space-view-test-dispatch.cpp` — thin `space-view-test` dispatcher (no test bodies). It routes focused function names, `-functions` and QtTest options to the sibling `gui-*-test` executables, normalizes parenthesized selectors, forwards the process environment, rejects `-o`/`-output` when more than one topic would run, and exits non-zero on an unknown selector.
- `src/gui/dispatcher-compat-test.sh` — CTest-invoked dispatcher compatibility script (`space-view-dispatcher`): selector listing/normalization, multi-topic DPR1/DPR2 focused runs, unknown-selector rejection, single-topic output forwarding, multi-topic `-o`/`-output` rejection, and CTest resource-lock/DPR metadata checks.
- `src/gui/session-driver-test.cpp` — dedicated Qt session-driver and desktop lifecycle checks, linked into `gui-run-lifecycle-test` and invoked by selectors through the dispatcher or topic executable.
- `src/gui/session-input-presentation-test.cpp` — session-backed Qt input routing, hit targets/overlay consumption, camera phases, command path and coherent presentation checks, linked into `gui-input-test`.
- `src/gui/session-popup-test.cpp` — session-backed popup accessibility/focus, effects, coexistence and Held endpoint checks, linked into `gui-popup-test`.
- `src/gui/main.cpp` — the `chaos` app and test-only `chaos-session-probe` entry (`CHAOS_SESSION_PROBE=1`).
- `src/gui/CMakeLists.txt` — registers `space-view`, `chaos`, and under `BUILD_TESTING` `gui-rendering-test`, `gui-input-test`, `gui-popup-test`, `gui-run-lifecycle-test`, the `space-view-test` dispatcher, `chaos-session-probe`, the eight topic CTest cases `space-view-{rendering,input,popup,run-lifecycle}{,-dpr2}`, and `space-view-dispatcher`.
- `tests/gui/portable-scripts-test.sh` — direct-run shell checks for `src/compile.sh` build-commit recording, `src/run-portable.sh`, `src/handoff.sh` and the shared `src/portable-config.sh` key-set helper; run `bash tests/gui/portable-scripts-test.sh`.

## Split desktop Qt suites

- The former `src/gui/space-view-test.cpp` monolith is retired. The four topic executables are compiled separately; none includes another topic's test body. `gui-test-support.h` shares only support helpers.
- CTest registers each topic at both DPRs: `space-view-rendering`, `space-view-input`, `space-view-popup` and `space-view-run-lifecycle` at default DPR, plus `-dpr2` variants with `QT_SCALE_FACTOR=2`. All eight topic cases lock the shared `desktop-display` resource; only the run-lifecycle cases also lock `clock`. The `space-view-dispatcher` compatibility case also locks `desktop-display` (and not `clock`). The 16 Qt-free suites stay separate and lock-free; the full desktop roster has 25 registrations (8 topic cases + 1 dispatcher case + 16 Qt-free).
- Only the config/startup selectors in `gui-run-lifecycle-test.cpp` use `QFINDTESTDATA("../config.toml")`; their lookup works from `src/gui/` so `src/config.toml` stays the shipped startup fixture. `chaos-session-probe` is built from `src/gui/main.cpp` with `CHAOS_SESSION_PROBE=1` beside the test executables, and the popup/run-lifecycle topic targets depend on it.
- Build all targets with `cmake --build build/space-view --parallel 3`; the dispatcher depends on the four topic targets, and `gui-popup-test`/`gui-run-lifecycle-test` depend on `chaos-session-probe`.
- Legacy focused selector commands stay compatible: `./build/space-view/space-view-test <function> [-platform offscreen]` and `QT_SCALE_FACTOR=2 ./build/space-view/space-view-test <function> [-platform offscreen]`. The dispatcher queries the sibling topic binaries with `-functions` (offscreen query environment), normalizes parenthesized selectors, groups selectors by topic, forwards QtTest options and the process environment, rejects `-o`/`-output` when more than one topic would run, and exits non-zero for an unknown selector.
- List every selector: `QT_QPA_PLATFORM=offscreen ./build/space-view/space-view-test -functions`. List a topic directly with `QT_QPA_PLATFORM=offscreen ./build/space-view/gui-rendering-test -functions` (likewise `gui-input-test`, `gui-popup-test`, `gui-run-lifecycle-test`).
- Focused per-topic commands: `./build/space-view/gui-rendering-test geometryDesktopHelperForwardsCore -platform offscreen`, `./build/space-view/gui-input-test cameraEngineParity -platform offscreen`, `./build/space-view/gui-popup-test sourcePopup -platform offscreen` and `./build/space-view/gui-run-lifecycle-test sessionDriverLifecycleTest -platform offscreen`; prefix `QT_SCALE_FACTOR=2` for DPR 2.
- Dispatcher runtime compatibility: `ctest --test-dir build/space-view -R '^space-view-dispatcher$' --output-on-failure` runs `src/gui/dispatcher-compat-test.sh`.
- Session adapter selectors keep their existing names: nine session-driver/desktop lifecycle selectors live in `gui-run-lifecycle-test`; the four session presentation selectors live in `gui-input-test`; the two session popup selectors live in `gui-popup-test`. Run them through the dispatcher or directly on their topic executable at both DPRs; each endpoint selector runs both timing modes through frame 600 and takes at least 20 seconds.
- The canonical full desktop run is `ctest --test-dir build/space-view --output-on-failure` from the central index; it runs the nine GUI cases (eight topic cases plus `space-view-dispatcher`) and the 16 Qt-free suites. The orchestrator `[verify]` owns that single full gate; use focused selectors or one topic case during iteration.
- Recent full desktop runs of the split suites are recorded in the story result/verification journal; allow for longer runs and follow the central index's foreground timeout and background continuation rule.

## Retired duplicate selectors

The following pure-rule/oracle self-checks were removed only after their replacements passed:

| Retired selector | Passing replacement |
| --- | --- |
| `geometryDerivation` | `chaos-simulation` (`geometry-test`), `geometryDesktopHelperForwardsCore` |
| `resolutionCadenceGeometry` | `chaos-simulation` (`geometry-test`), `geometryDesktopHelperForwardsCore` |
| `frameDeadlines` | `chaos-simulation-schedule` (`schedule-test`), plus retained real-timer checks in run-lifecycle |
| `configuration` | `chaos-simulation-startup` (`startup-test`), `startupDecoderLegacyParity` |
| `previewConfiguration` | `chaos-simulation-startup` (`startup-test`), `startupDecoderLegacyParity` |
| `startupResolutionAndAlternatingConfiguration` | `chaos-simulation-startup` (`startup-test`), `startupDecoderLegacyParity` |
| `complementaryDisplayImpulseRendering` | `chaos-simulation-roles` (`roles-test`), `phaseImpulseRenderingAndOmission` |

All other baseline selectors, names, assertions and tolerances are retained in the topic executable named above.

## Desktop fixture and parity checks

- Geometry, roles and startup rules are owned by their pure suites; Qt tests retain the independently named desktop checks against the Interaction seam and literal or independent oracle expectations: `geometryDesktopHelperForwardsCore` in `gui-rendering-test.cpp` compares `Session::view().snapshot` geometry at every frame/AV/resolution plus invalid startup resolution fallback and virtual wake frame-0/Held-600 boundaries; `roleAdapterColorMapping` checks production `Session::view().roles` against literal Chosen/Paired/Hidden expectations across alternating/complementary configurations and palette source-role mapping; `startupDecoderLegacyParity` in `gui-run-lifecycle-test.cpp` checks production Session settings and test-local file readers against the literal case values; `startupDecoderProbeWiring` checks the process edge. Rendered-surface coverage remains in the desktop topic suites.
- AD-18 ownership: `geometry-test`, `roles-test`, `startup-test`, `state-test`, `snapshot-test` and `schedule-test` own the simulation core; real-timer checks stay in the desktop topic suites (primarily `gui-run-lifecycle-test`). The desktop app and probe open one Interaction `Session` through `EmissionClock::open`; `SessionDriver` owns the single `QChronoTimer` scheduling edge and `EmissionClock` is the Qt signal/state adapter that presents views and exposes phase/handling/commands. `SpaceView` resolves hit targets and dispatches pointer/wheel events and popup effects through the attached `SessionDriver`, derives projection, hit testing, preview, palette roles and paint from the presented `FrameView`, and has no legacy frame/phase/config writers or detached synthetic state; detaching closes popups, clears pending popup state and resets to the default presented view. Qt tests that need a specific frame, phase, AV, resolution, alternating, complementary or preview configuration build a fresh-session fixture view from startup config bytes and drive it deterministically with virtual monotonic wake deadlines. The fixture (`gui-test-support.h`) observes whichever `SessionDriver` is actually attached, records semantic camera inputs against it and replays that history across its own rebuilds, while never replacing an externally attached `EmissionClock` driver. Adapter-named desktop checks compare production `Session::view()` snapshots/roles (including startup resolution fallback and virtual wake frame/clamp boundaries) against independent test-local formulas or literal expected values, and startup decoding compares both the production Session settings and test-local file readers against the literal case expectations. `gui-input-test.cpp` retains `cameraEngineParity` (the only Qt test consumer of the pure camera API, under its named test-only exception), the session presentation checks through the public Interaction facade, and input-topic real timer/paint/DPR checks; popup and popup-session checks live in `gui-popup-test.cpp`, with run-lifecycle checks in `gui-run-lifecycle-test.cpp`.
- Named test-only exceptions for private camera/input parity access and the fresh-session Interaction fixture live in [tests/architecture/inventory.md](../architecture/inventory.md); the camera/input exception names `src/gui/gui-input-test.cpp`, and the fixture exception names `src/gui/gui-test-support.h` and `src/gui/gui-rendering-test.cpp`. Keep those selectors and exceptions intact until their recorded triggers.

## Native X11 check

- Native GUI checks use `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run native GUI tests sequentially on `DISPLAY=:0`, never concurrently with another app window. The central index owns this cross-worktree display serialization rule.
- For popup, overlay, input, layout or minimum-size changes, follow `REVIEW.md` and run the native X11 check, not only the offscreen suites. Run each affected native selector sequentially in its own process after the manual check (Qt's accessible-interface cache can reuse stale entries when multiple window tests share one xcb process), for example:
  `for selector in resolutionPopupLayoutAndAccessibility resolutionPopupCoexistence resolutionPopupControlsAndMinimumView resolutionPopupKeyboardAndDismissal resizeKeepsSourceAndControlsAccessible colorControlKeyboardAndDirtyAv resolutionPopupRightClickPlacement popupAtMinimumViewSize clampPopupKeepsControlsAccessible sessionInputRoutingTest sessionCameraPhasesTest sessionCommandPathTest sessionCoherentPresentationTest sessionPopupAccessibilityFocusTest sessionPopupEffectsCoexistenceTest; do LD_LIBRARY_PATH="$PWD/build/toolchain/runtime/usr/lib/x86_64-linux-gnu" DISPLAY=:0 QT_QPA_PLATFORM=xcb ./build/space-view/space-view-test "$selector"; done`
- A plain xcb direct run can fail to load the Qt xcb plugin because the bundled `libxcb-cursor0` is not on the default loader path; prefix the selector command with `LD_LIBRARY_PATH="$PWD/build/toolchain/runtime/usr/lib/x86_64-linux-gnu"` as shown above (also needed during recovery rehearsals in a fresh worktree).

## Coverage boundary

- GUI owns the split desktop Qt topic suites (`src/gui/gui-rendering-test.cpp`, `gui-input-test.cpp`, `gui-popup-test.cpp`, `gui-run-lifecycle-test.cpp`) with shared test-only `gui-test-support.h`, rendered-surface checks, Qt event conversion, popup/focus/accessibility/layout, native X11 checks, real timer/paint observations, DPR 2 and `chaos-session-probe` process wiring. The `space-view-test` target is only the compatibility dispatcher, checked by `src/gui/dispatcher-compat-test.sh`.
- GUI does not own primary pure Simulation or Interaction rules; those belong to the module guides. The session owns the live run and the G2 view; `SpaceView` presents the session's coherent view and effects. This guide does not invent Tools or Source Interaction suites.

## Outside-module checks

- Changes to shared Simulation or Interaction public/value headers require the provider suites, affected GUI parity selectors, the full desktop suite and the Qt-free core gate per the central index, and an Integration decision.
- Changes to the Simulation-owned shared fixture `tests/simulation/fixtures.h` require the central shared-fixture gate rule and an Integration decision; no GUI suite includes it directly, so rerun affected GUI parity checks only when Interaction/Simulation behavior or fixtures change.
- Guard details and exception ownership are in [tests/architecture/inventory.md](../architecture/inventory.md); do not edit central `TESTING.md`, allowlist, inventory, global shared files or add `tests/architecture/TESTING.md` from this guide.

## Conventions

- Add new tests next to their topic group in the matching `src/gui/gui-<topic>-test.cpp` (`rendering`, `input`, `popup` or `run-lifecycle`) and keep existing tests green; share only test support in `src/gui/gui-test-support.h`, never test bodies. When a UI layout or minimum view size changes, update geometry expectations in the same change. For popup, overlay or minimum-size changes, follow `REVIEW.md` and run the native X11 check, not only the offscreen suites.

## When to run

| Change type | Required suites or decision |
| --- | --- |
| Module-private GUI change (`src/gui/gui-*-test.cpp`, `src/gui/gui-test-support.h`, current desktop `src/gui/` sources, popup/layout/rendering changes) | Focused `space-view-test <function> -platform offscreen` or the owning `gui-<topic>-test` at default DPR and with `QT_SCALE_FACTOR=2` for iteration; the full desktop suite and Qt-free core gate once on the final code state per the central index; run the native X11 check for popup, overlay, input, layout or minimum-size changes; the G2 selectors are `sessionInputRoutingTest`, `sessionCameraPhasesTest`, `sessionCommandPathTest`, `sessionCoherentPresentationTest`, `sessionPopupAccessibilityFocusTest` and `sessionPopupEffectsCoexistenceTest`. |
| Portable launcher, handoff, config-helper or compile build-record shell change (`src/compile.sh`, `src/run-portable.sh`, `src/handoff.sh`, `src/portable-config.sh`, `tests/gui/portable-scripts-test.sh`) | `bash tests/gui/portable-scripts-test.sh`; `./src/compile.sh`; the Qt-free selector and `python3 tests/architecture/test_guards.py --root .` per the central index; full desktop suite once on the final code state per the central index. |
| Shared public API or value change affecting GUI (Simulation or Interaction headers under `src/*/include` or `src/*/values/include`) | Provider module suites, affected GUI parity selectors at both DPRs, the full desktop suite and the Qt-free core gate on the final code state per the central index, and an Integration decision. |
| Shared-fixture change (`tests/simulation/fixtures.h`) | No GUI suite consumes the fixture directly; Integration decides whether GUI parity selectors need a rerun, and the Simulation fixture owner runs the shared gate rule. |
| Global shared-file change (`TESTING.md`, root CMake, `AGENTS.md`, `tests/architecture/allowlist.json`, `tests/architecture/inventory.md`, shared scripts) | Do not edit here; requires an Integration decision and central gates. |
| Documentation-only change to this guide | No runtime suite rerun is required; run the documentation parity/scope check and request an Integration decision for any shared-index change. |
