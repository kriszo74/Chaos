---
title: "The jelenpont moves with AV"
ticket: 2
status: built
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
interactive: true
review: medium
baseline_revision: "c1645663f8a44ab857b8917b025ca59a2ed58d53"
---

## Implementation

- `src/emission.cpp:13` derives the source position and every wave center/radius from `(frame, AV)` in world units: source `(AV * t, 0, 0)`, wave `e` center `(AV * e, 0, 0)`, radius `t - e`; frame 600 yields radius 10 before reset. Frame 0 has no positive-radius waves.
- `src/space-view.cpp:283` uses one `60 * 2^log2Zoom / devicePixelRatio` logical-pixel world scale for projection, hit testing, popup anchors, and painting. `SpaceFrame::pointPositionWorld` is now the derived moving source.
- `src/space-view.cpp:298` renders every positive-radius wave at its own projected center, with diffuse shading computed from that wave center toward the fixed world light and cached per light input. It removes the old concentric-only layer cutoff.
- `src/emission.cpp:112` and `src/emission.cpp:149` route Stop and the `t = 10` endpoint through one `EmissionClock::reset()` to stopped frame 0, retaining AV and view state.
- `src/space-view.cpp:245`, `src/space-view.cpp:258`, and `src/space-view.cpp:163` close the popup on Stop/Pause/Resume/outside control clicks and on new runs, while the automatic endpoint leaves an open popup in place. The preview is drawn only when stopped at frame 0 and is hidden immediately on run start.
- `src/space-view.cpp:191` clamps the fixed popup inside the 8 px inset and clears the source hit target and run controls. When both cannot stay clear at the minimum view size, the fallback keeps the controls unobstructed and lets the moving source pass behind the popup.

Ruling: When the source hit target and run controls cannot both stay clear of the fixed popup at the minimum view size, keep the controls unobstructed and allow the source to pass behind the popup - controls must stay clickable and the UX allows the source to pass behind the fixed popup - if the product prefers the source over the controls, flip the fallback priority.

## Verification

- `cmake --build build/space-view --parallel 3`: passed.
- `ctest --test-dir build/space-view --output-on-failure`: 2/2 targets passed (`space-view` 23.59 s; `space-view-dpr2` 25.38 s) after the final popup-clamp fix.
- Native UI, `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`: launched the real application, opened the source popup, set AV `0.5` through the field, started the run, pressed Stop, and compared screenshots. Running state differed (18982 pixels), Stop restored the exact stopped preview (0 pixel difference), and the app log stayed empty.
- Native DPR 1 and 2 test runs both exercise the new geometry, projection, wave-image, reset, popup, and minimum-size clamp tests; 26 test functions passed per target (including init/cleanup).

## Verification & AC Proof

| ID | Implementation (file:line) | Executed Test / Command | Observed Result |
| --- | --- | --- | --- |
| REQ-04 | `src/emission.cpp:13` | `geometryDerivation` (`src/space-view-test.cpp:194`); `projectedMotion` (`src/space-view-test.cpp:459`) | At frame 0 every AV gives source X 0, no waves, and projected origin at view center. |
| REQ-05 | `src/emission.cpp:13`; `src/space-view.cpp:283` | `geometryDerivation`; `projectedMotion`; native AV 0.5/1 runs | Source X equals AV × t; projected motion follows +x at the uniform world scale; native run screenshots show motion. |
| REQ-06 | `src/emission.cpp:13`; `src/space-view.cpp:298` | `geometryDerivation` AV 0 case; `movingWaveForms` | AV 0 leaves every center at the origin with concentric radii and the source at the origin. |
| REQ-07 | `src/emission.cpp:13`; `src/space-view.cpp:335` | `geometryDerivation`; `movingWaveForms` | Each wave center equals AV × its emission time; rendered waves use those centers. |
| REQ-08 | `src/emission.cpp:13`; `src/space-view.cpp:345` | `geometryDerivation` at frames 60, 61, 300, 599, 600 and AV 0, 0.5, 1, 2 | Centers stay at emission positions; the t = 0 wave radius equals t regardless of AV, with radius 10 at frame 600. |
| REQ-09 | `src/emission.cpp:13`; `src/space-view.cpp:320` | `geometryDerivation`; `movingWaveForms` AV 0 vs 0.5 at frame 180 | Right rim gap is 0.5 vs left 1.5; rendered +x sample shows extra past-space density. |
| REQ-10 | `src/emission.cpp:13`; `src/space-view.cpp:335` | `geometryDerivation`; `projectedMotion`; `movingWaveForms` AV 1 | Every wave forward edge equals the source screen position; horizon edge radius is preserved and drawn at 120 physical pixels. |
| REQ-11 | `src/emission.cpp:13`; `src/space-view.cpp:335` | `geometryDerivation`; `movingWaveForms` AV 2 | Source outruns all waves; adjacent centers detach (`gap > radius shrink`); rendered wave sits behind the source with a background gap. |
| REQ-12 | `src/emission.cpp:149`; `src/emission.cpp:154`; `src/space-view.cpp:163` | `stopResetsAndRetainsState`; `runControls`; native Stop | Stop returns frame 0, origin, no waves, popup closed, preview restored. |
| REQ-13 | `src/emission.cpp:112`; `src/emission.cpp:154` | `runControls` full run in Drop and Slowdown; endpoint geometry test | Reaching frame 600 resets to frame 0, origin, no waves, popup state preserved; frame 600 is not displayed. |
| REQ-14 | `src/emission.cpp:154`; `src/space-view.cpp:155` | `stopResetsAndRetainsState`; native AV 0.5/1 | AV stays 0.5 after Stop and matches the native field state. |
| REQ-15 | `src/emission.cpp:154` | `runControls` AV 0.5 endpoint reset | AV stays 0.5 after the t = 10 reset. |
| REQ-16 | `src/emission.cpp:154`; `src/space-view.cpp:245` | `stopResetsAndRetainsState`; `runControls` | `worldToView` and projection before/after Stop and endpoint are equal. |
| REQ-22 | `src/space-view.cpp:258`; `src/space-view.cpp:266`; `src/emission.cpp:112` | `stopResetsAndRetainsState`; `runControls`; `clampPopupKeepsControlsAccessible` | Stop button closes the popup; an open popup stays visible at the same position through the automatic endpoint; controls remain clickable. |
| REQ-53 | `src/space-view.cpp:266` | `stopResetsAndRetainsState` | A primary click outside the popup and source, including the Stop control click, closes the popup. |
| REQ-24 | `src/space-view.cpp:163`; `src/space-view.cpp:167` | `stopResetsAndRetainsState`; `runControls` | Clicking Play from stopped with the popup open closes it immediately. |
| REQ-34 | `src/space-view.cpp:163`; `src/space-view.cpp:360` | `stopResetsAndRetainsState` in Drop and Slowdown | Preview visible while stopped at AV 0.5; immediately invisible at running t = 0 and on the new run; returns after Stop. |
| INV-2 | `src/emission.cpp:13`; `src/space-view.cpp:283` | `geometryDerivation`; `projectedMotion`; `movingWaveForms` | First point starts at the origin and moves along +x at AV × expansion rate with uniform projection. |
| INV-3 | `src/emission.cpp:13`; `src/space-view.cpp:345` | `geometryDerivation`; `movingWaveForms` | Distance reached is wave radius; the t = 0 wave expands at one world unit per simulation time unit and fixed centers preserve delay. |
| INV-4 | `src/emission.cpp:112`; `src/emission.cpp:154` | `runControls` in Drop and Slowdown modes | The run ends at frame 600 / t = 10 and resets; Slowdown paints frames 0..599 then reset frame 0, never frame 600. |

## Review

- Executed `medium` independent two-pass review with a fresh default host subagent on the session model (no reviewer target configured; default host fallback). Covered `src/emission.{h,cpp}`, `src/space-view.{h,cpp}`, `src/space-view-test.cpp`, `src/main.cpp`, `src/run-controls.{h,cpp}`, `CMakeLists.txt`, `src/config.toml`, repo guides, ticket, UX companion, and architecture.
- Confirmed finding fixed: `clampPopup` kept the clamped current position when no candidate cleared both the source hit target and run controls at the minimum view size. The fallback now clears controls, and `clampPopupKeepsControlsAccessible` reproduces the tilted-source open/resize cases at DPR 1 and 2. Full verification reran after the fix.
- Rejected/non-blocking: hover cursor updates on the next mouse move (Qt hover behavior, low impact); extreme finite AV float overflow is contrived and not in the verified range; an endpoint painting only reset frame 0 is the bounded-run contract; shading cache invalidation covers orientation and AV inputs; keyboard activation is not part of the click contract.
- Coverage gaps: none for the selected medium depth.
