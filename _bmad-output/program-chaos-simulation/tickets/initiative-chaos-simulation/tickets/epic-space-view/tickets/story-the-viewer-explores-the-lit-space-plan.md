---
title: 'The viewer explores the lit space'
type: feature
ticket: 1
created: '2026-12-23'
status: built
model: 'GPT-6.3 Astra (openai/gpt-6.3-astra)'
baseline_revision: 'ecacfd2c1fcfdcd26c1a7e0fad16b6bce42f35a5'
route: full
route_source: auto
risk: low
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
context: [README.md, AGENTS.md]
---

<frozen-after-approval reason="human-owned intent — do not modify unless human renegotiates">

## Intent

**Traces:** E01-REQ-01 (orbit), E01-REQ-02 (zoom), E01-REQ-03 (fixed light), E01-REQ-04 (live response), INV-1 (projection), INV-5 (viewer control).

**Problem:** The project has no executable view. Camera and light state must work before the first simulation point exists.

**Approach:** Open a single Qt view onto a world lit by one stationary light. Orbit about the origin on mouse drag and adjust the orthographic scale on wheel input.

**Decision:** The window shall show only a uniform, nearly black, slightly blue background reminiscent of outer space. Keep the viewport empty during orbit and zoom. Do not draw a grid, axes, light marker or other visible content.

**Verification decision:** The author approved programmatic checks of camera movement, zoom and the stationary light in this story. Defer visual confirmation of these effects until the first simulation point appears.

## Boundaries & Constraints

**Always:** INV-1 requires orthographic projection and shadows disabled. INV-5 requires live viewer control; this epic implements camera orbit and zoom and explicitly defers control of the light.

**Never:** Add free flight, light controls, simulation points, expanding spheres, animation, run controls, or settings. Do not install dependencies, change the toolchain, write source in `build/`, or perform Git writes.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| E01-REQ-01 | Orbit | Mouse drag | WHEN the mouse is dragged, the view shall rotate about (0,0,0). | A new drag starts at the new press position. |
| E01-REQ-01 | Target | Continuous orbit | WHILE orbiting, the origin shall stay centered. | Keep orientation valid through vertical views. |
| E01-REQ-02 | Enlarge | Forward wheel | WHEN scrolling forward, the view shall zoom in. | Keep scale finite. |
| E01-REQ-02 | Reduce | Backward wheel | WHEN scrolling backward, the view shall zoom out. | Keep scale positive; ignore zero vertical input. |
| E01-REQ-03 | World lighting | Orbit and zoom | WHILE the view changes, the single light shall retain its world position. | Keep the background independent of lighting. |
| E01-REQ-04, INV-5 | Responsiveness | Ongoing drag or scroll | WHILE input continues, the camera state shall update before the gesture ends. | No release event required for repaint. |
| INV-1 | Projection | Any orientation or window size | The view shall preserve equal scale at different depths. | Skip empty viewports and preserve aspect on resize. |

</frozen-after-approval>

## Code Map

- `README.md` — use the two shell exports and Qt version check in the Qt 6.12.1 section. The local Qt distribution includes Widgets, Gui, Test and the offscreen platform plugin.
- `CMakeLists.txt`, `src/` — new. No existing targets, presets, tests or linter. `.gitignore` already excludes `build/`; preserve `build/toolchain/`.

## Tasks & Acceptance

**Execution:**
- [x] `CMakeLists.txt`, `src/main.cpp` — define the C++ application target and open the Qt view.
- [x] `src/space-view.h`, `src/space-view.cpp` — render the empty background and prepare the orthographic view with one fixed world-space light and no shadows.
- [x] `src/space-view.cpp` — update orbit and zoom on Qt input events and request immediate redraws.
- [x] `src/space-view-test.cpp`, `CMakeLists.txt` — add one focused offscreen test target with the installed Qt tools. Exercise the matrix including drag restart, vertical rotation, wheel reversal, zero delta, extreme scale and resize.

**Acceptance Criteria:**
- E01-REQ-03: The renderer shall configure exactly one light for the scene.
- INV-1: The renderer shall cast no shadows.
- E01-REQ-04: WHILE the camera moves, the window shall remain uniformly near-black with a slight blue tint.

## Implementation Notes

- Include one short model attribution near the top of each new source file, including CMake. Use English for source comments and documentation.
- `SpaceView` opens at 960 × 640 with a `#03050c` background. Left drag rotates at 0.5 degrees per logical pixel; eight wheel steps double the scale. The frame holds the world light at (4, 6, 8) and disables shadows. Only the background needs painting until surfaces exist.
- Qt 6.12.1: `cmake -S . -B build/space-view`, `cmake --build build/space-view --clean-first --parallel 3` and `ctest --test-dir build/space-view -V` passed. `liveInputAndBackground` checked orbit, light stability, repaint and pixels; `orbitThroughVerticalAndRestart`, `wheelDirectionAndLimits` and `resizePreservesScale` checked camera and projection edge cases. No skipped tests.

## Plan Change Log

## Review Triage Log

Quick review: 0 high, 1 medium, 0 low, 0 false, 0 maybe-false.

| Verdict | Route | Evidence and correction |
|---|---|---|
| Medium | Patch | `src/space-view.cpp:51–56`: composing pitch and yaw per event makes a straight diagonal drag depend on event delivery. A (360, 360) drag applies two half-turns and leaves the eye in place; two half-length moves change it. Use a single rotation axis per displacement and compare both deliveries in a regression test. |

Fixed with `QQuaternion::fromAxisAndAngle`. After a clean rebuild, all five offscreen test cases passed at both 1× and 2× display scale, including `diagonalOrbitIgnoresEventCoalescing`.

## Design Notes

Use Qt's 3D math for rotation about the origin and a uniform viewport scale for zoom. A rotation quaternion avoids singular camera up vectors. Redraw on input and resize; this scene has no independent motion.

## Verification

- Apply the README environment in each shell. `build/toolchain/Qt/6.12.1/gcc_64/bin/qmake -query QT_VERSION` must report `6.12.1`.
- Configure and build the application and test target in a separate generated directory under `build/`. Run the registered check with Qt's offscreen plugin because this shell has no display.
- Dispatch drag and wheel events to the view. Check the transforms during input, origin centering, scale at equal and different depths, and the light's unchanged world position. Compare the rendered background before and after interaction for a uniform blue-black fill.
- Deferred manual check: once the first simulation point appears, visually confirm orbit, zoom, real-time response, orthographic shape, absence of shadows and fixed illumination.
