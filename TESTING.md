---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Testing

## Suites and commands

- `ctest --test-dir build/space-view --output-on-failure` runs the default offscreen suite and the DPR 2 offscreen suite (`QT_SCALE_FACTOR=2`); both must pass before a story is done.
- Run one test function while iterating: `./build/space-view/space-view-test <function> [-platform offscreen]`; prefix `QT_SCALE_FACTOR=2` for DPR 2.
- `cmake --build build/space-view --parallel 3` builds all targets, including the tests and `chaos-session-probe` (a test-only two-process probe compiled from `src/main.cpp` with `CHAOS_SESSION_PROBE=1`).
- Native GUI checks use `DISPLAY=:0 QT_QPA_PLATFORM=xcb ./src/run.sh`; run native GUI tests sequentially on `DISPLAY=:0`, never concurrently with another app window.

## Test file layout

`src/space-view-test.cpp` is a single large `QTest` suite (about 4,400 lines). It loads topics in order; find a test with `grep` instead of reading the whole file:

- geometry, config and pure rule tests: `geometryDerivation` through `configIndependenceForColors`;
- color tests: `paletteDefinition` through `resolutionChangeColorComposition`;
- popup, preview, motion, run-control and held-endpoint tests: `sourcePopup` through the end of the class.

Shared helpers at the top of the file: `projectLogical`, `previewTopPoint`, `colorAtLogical`, `colorDistance`, `colorSwatch`, `compositeOver`, `relativeLuminance`, `contrastRatio`, `hueDistanceDegrees`, `strongestPixelNear`, `shellColorMatches`, `sceneRegion`, `referenceScene`, `checkFixedPoint`, `checkProjection`, `checkHeldGeometry`.

## Conventions

- Exact counts and category rules are asserted against the production rule helpers (`simulationGeometry`, `impulseRendering`) at `N = 1/2/5/10`; rendered-surface expectations are asserted by sampling a `SpaceView` image with the helpers above, comparing against a reference scene rendered by the same public API.
- Add new tests next to their topic group in `src/space-view-test.cpp` and keep existing tests green; when a UI layout or minimum view size changes, update the geometry expectations in the same change.
- For popup, overlay or minimum-size changes, follow `REVIEW.md` and also run the native X11 check, not only the offscreen suites.
