---
title: 'Visible fixed point'
type: feature
ticket: 1
created: '2026-12-23'
status: built
model: 'GPT-6.3 Astra (openai/gpt-6.3-astra)'
baseline_revision: '18c6eff1e8ca3ac31cb140ca2841c08e305634a9'
route: oneshot
route_source: auto
risk: medium
review: quick
review_source: pinned
lenses_ran: [quick]
review_loop_iteration: 0
context: [_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md]
---

<frozen-after-approval reason="human-owned intent — do not modify unless human renegotiates">

## Intent

**Traces:** REQ-01 (origin), REQ-02 (immovable point), REQ-03 (solid sphere), REQ-04 (six pixels), REQ-05 (turquoise), INV-2 (fixed first point).

**Problem:** The orthographic space view is empty. The viewer needs a visible, fixed reference for the source of future emissions.

**Approach:** Render one opaque turquoise (#40E0D0) sphere at world (0,0,0). Keep its diameter at six screen pixels throughout orbit and zoom. Preserve the existing controls and projection. Expanding shells belong to story 2.2, Expanding existence.

</frozen-after-approval>

## Implementation Notes

The existing frame, painter and offscreen Qt test target cover the change in three source files. The space view implementation is present; its plan remains at `built`.

- `src/space-view.h` fixes the first point at the world origin. `src/space-view.cpp` projects it with the existing camera and draws an opaque, shaded circular silhouette. The fixed light determines the gradient focus. Snap to the nearest physical pixel boundary so odd viewport dimensions do not spread the six-pixel diameter across seven pixels.
- `src/space-view-test.cpp` initially failed against the empty view. It now checks the origin, the rendered turquoise center, the filled shape, the background and the foreground bounds during a drag, at both zoom limits and after resize. Corner pixels have slight antialias coverage, so the shape check allows that coverage.
- The Qt 6.12.1 build and all six test cases passed at display scales 1, 1.25, 1.3, 1.5, 1.75 and 2. The application started offscreen. With no desktop display available, inspection used the Qt minimal platform's 960 × 640 backing store and a magnified crop. The center was #40E0D0.
- Added a note to story 2.2 (Expanding existence) to measure the point at simulation time zero once expanding shells share the foreground.

## Plan Change Log

## Review Triage Log

Quick review: 0 high, 1 medium, 0 low, 0 false, 0 maybe-false.

- Medium — defer the remaining manual space-view check from story 1.1. Inspected Qt minimal frames at startup, during drag and after zoom: shading shifted with orbit, no cast shadow appeared, and all three bounds were 6 × 6 at (157,117) in a 320 × 240 viewport. `liveInputAndBackground` verifies repaint before release and a projection change with identical zoomed pixels. Assess live response and visible scale on a desktop with a shell in story 2.2; the fixed point alone cannot show world scale.

## Verification

- `cmake --build build/space-view --parallel 3` — build the application and Qt tests.
- `ctest --test-dir build/space-view -V` — test world position and camera input, sample the rendered color and measure the filled silhouette at startup and across zoom levels. Repeat with `QT_SCALE_FACTOR=2`.
- Inspect a rendered frame and launch the application with the offscreen platform.
