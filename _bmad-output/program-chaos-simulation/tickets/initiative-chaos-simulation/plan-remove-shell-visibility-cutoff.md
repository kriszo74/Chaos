---
title: 'Keep expanding shell surfaces visible beyond the viewport'
type: bugfix
ticket: ''
created: '2026-12-23'
model: 'GPT-6.3 Astra (openai/gpt-6.3-astra)'
status: built
baseline_revision: '6d043f34eb4fba38f1ff5a52fcf0e461dfb0ce7c'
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

**Problem:** A translucent shell disappears when its rim leaves the viewport, although its projected surface still covers the image.

**Approach:** Remove that visibility cutoff. Preserve diffuse lighting, 20% compositing, natural attenuation, age-based expansion, zoom and the opaque fixed point. Introduce no distance, time or camera cutoff.

**Success:** The same surface contributes to shared pixels before and after the rim crosses the last corner, including after resize and zoom. Large ages retain the outer surfaces.

</frozen-after-approval>

## Implementation Notes

One change to the Qt painter in `src/space-view.cpp` and its regression cases in `src/space-view-test.cpp` covers the goal. The simulation already retains all emission ages.

- Draw the oldest outer layers last, starting from the original emission history. Use the same transformed brush over the physical viewport when it fits inside a shell. The existing attenuation optimization skips inner contributions below half an 8-bit channel level in ideal compositing, with an antialiasing margin.
- Three tests failed against the former renderer. The updated build passed all 17 Qt checks at 1×, 1.3× and 2×. The tests cover the last corner, resize, overlap, zoom recovery, and a billion seconds of simulated expansion.
- Qt minimal backing-store captures at 960 × 640 showed pixel (8,8) returning to the background after the first rim left the view before the change. With the fix, the pixel retained the surface color through the crossing. The fixed point stayed turquoise. The capture run does not measure desktop presentation speed.
- After review, all 17 Qt checks passed at 1×, 1.3×, 1.5×, 2× and 4×. `git diff --check` passed.

## Plan Change Log

## Review Triage Log

Quick review: 0 high, 2 medium, 1 low, 0 false, 0 maybe-false.

- Medium — patched. At minimum zoom the first version painted 97 unnecessary antialiasing layers even with 28 full-viewport surfaces. Skip the margin when the 28th outer layer covers the image. At frame 3,000,000 the 960 × 640 offscreen grab took 268 ms before and 59 ms after at 1×. This still exceeds the 16.7 ms frame budget; the existing frame-handling policy applies under load.
- Medium — patched. The original orbit test exercised only visible rims. `surfaceAcrossViewportBoundary` now checks a lighting difference across a covering shell and a change during orbit.
- Low — patched. Updated the retrospective's test references and dated the file counts to the reviewed baseline.

## Verification

- `cmake --build build/space-view --parallel 3` — build the application and Qt tests.
- `ctest --test-dir build/space-view -V` — verify surface continuity and prior behavior. Repeat at fractional and double display scales.
- Run the application on Qt's minimal platform and sample the backing store as the oldest rim leaves the viewport.
