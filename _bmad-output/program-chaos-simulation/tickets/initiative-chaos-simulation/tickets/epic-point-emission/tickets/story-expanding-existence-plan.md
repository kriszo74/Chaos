---
title: 'Expanding existence'
type: feature
ticket: 2
created: '2026-12-23'
status: built
model: 'GPT-6.3 Astra (openai/gpt-6.3-astra)'
baseline_revision: '3c2918fa19a565e4b44475fb3e2c6813efa2d599'
route: full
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

**Traces:** REQ-05 (color), REQ-06 (start), REQ-07 (interval), REQ-08 (birth), REQ-09 (rate), REQ-10 (zoom), REQ-11 (opacity), REQ-12 (continuity), REQ-13 (reappearance), REQ-14 (cadence), REQ-15 (configuration), REQ-16 (fallback), REQ-17 (real time), REQ-18 (slowdown), INV-3 (distance as delay).

**Problem:** The fixed point is visible, but the viewer cannot see how far its existence has propagated.

**Approach:** Emit expanding, concentric spherical shells automatically. Let the viewer select how the simulation handles slow rendering before launch.

## Boundaries & Constraints

**Always:** INV-3: Each radius shall represent elapsed simulation time since that shell's emission. Preserve the six-pixel fixed point, orbit, lighting and orthographic zoom.

**Never:** Add camera delay, run controls, a ten-second cutoff, extra points or point animation.

## I/O & Edge-Case Matrix

| ID | Scenario | Input / State | Expected Output / Behavior | Error Handling |
|---|---|---|---|---|
| REQ-06 | Launch | Time 0 | When the app starts, it shall emit the first sphere. | Automatic |
| REQ-07 | Schedule | Seconds 0–10 inclusive | While running, the source shall emit once per simulated second (11 by second 10). | Include skipped instants |
| REQ-08 | Birth | Any emission | When emitted, a sphere shall have zero radius. | May be occluded |
| REQ-09, INV-3 | Propagation | Initial zoom | Each radius shall grow 60 horizontal pixels per simulated second (1 at age 1/60 s). | Continue under point |
| REQ-10 | Zoom | Fixed age | When zoom doubles, projected radii shall double. | Preserve age |
| REQ-12 | Long run | Beyond 10 s | While running, existing shells shall keep expanding. | Keep emitting |
| REQ-13 | Outside view | Zoom out | When visible again, a shell shall appear at its current age. | Retain history |
| REQ-15 | Config edit | During run | When starting, the app shall read `src/config.toml` once. | Apply edits on restart |
| REQ-16 | Bad config | Missing file or invalid setting | If configuration fails, the app shall start in frame-drop mode. | No startup failure |
| REQ-17 | Frame drop | Slow rendering | While dropping frames, simulation time shall track elapsed real time. | Skip stale frames |
| REQ-18 | Slowdown | Slow rendering | While overloaded, slowdown shall display every successive simulation frame. | Simulation falls behind wall time |

</frozen-after-approval>

## Code Map

- `src/main.cpp` constructs `SpaceView`; start the clock here so standalone views stay at time zero.
- `src/space-view.cpp` projects the origin in `paintEvent`, compensates for device scale and draws the point. Reuse its center, color and `log2Zoom_`. Leave input and matrices intact.
- `CMakeLists.txt` builds C++17 `space-view`, `chaos` and the offscreen Qt test. `src/run.sh` launches from the repository root.
- Follow the existing model attribution comment near the top of each new source file. Leave generated files untouched.

## Tasks & Acceptance

**Execution:**
- [x] `src/emission.h`, `src/emission.cpp`, `CMakeLists.txt` — implement testable frame selection and age-based shell radii; register sources and locate the source config independently of working directory.
- [x] `src/space-view.h`, `src/space-view.cpp` — render visible shell outlines behind the point at a supplied simulation frame.
- [x] `src/config.toml`, `src/emission.cpp`, `src/main.cpp` — document and read `frame_handling = "drop"` or `"slowdown"` on startup; pace repaint requests.
- [x] `src/space-view-test.cpp` — exercise the matrix with deterministic times, temporary configs, controlled rendering delays and pixel samples. Preserve `checkFixedPoint` and `liveInputAndBackground` at frame zero.

**Acceptance Criteria:**
- REQ-05: Each shell shall use the point's turquoise `#40E0D0`.
- REQ-11: Each visible shell shall appear as a thin outline composited at 20% opacity.
- REQ-14: Under sufficient capacity, the application shall target 60 displayed frames per second.

## Implementation Notes

- `Shells` computes each age from the frame number. `SpaceView` draws one-pixel antialiased outlines newest first, stopping beyond the viewport diagonal. The opaque point is drawn last.
- `EmissionClock` uses a monotonic timer. Slowdown waits for `framePainted` before scheduling another simulation frame. CMake supplies the source file path; the reader handles the documented single setting and comments.
- Matrix audit: `emissionAges` covers birth through second 12, `projectedShells` checks compositing, orbit and zoom, and `shellsReturnAtCurrentAge` checks offscreen continuity. `configuration` checks fallback, `frameDeadlines` checks 600 deadlines, and `delayedRendering` tests restart and both modes under 55 ms delays.
- Qt 6.12.1 build succeeded. Offscreen CTest reported 14 passes and no skips at 1× and 2×. The application stayed running during the offscreen smoke test. No desktop display was available for hands-on interaction.
- After all four review patches, the complete suite passed at 1×, 1.25×, 1.3×, 1.5×, 1.75×, 2× and 4× (14 passes per run). The offscreen launch succeeded. Qt minimal backing-store captures showed the fixed point alone, then radii of 15 and 75 pixels, then 27, 87 and 147 pixels. The existing desktop interaction check remains open.

## Plan Change Log

## Review Triage Log

Quick review: 0 high, 4 medium, 0 low, 1 false, 0 maybe-false.

- Medium — patch. `EmissionClock` sampled elapsed time before `update()` queued the drop-mode paint. A busy GUI thread could render the sampled frame late. Request an immediate repaint on the timer tick.
- False — reject. No application caller invokes `grab()` or `render()` on the timed view. Only standalone views in tests use `grab()`. In the application's single GUI thread the timer cannot advance inside `paintEvent` or before Qt returns from processing the backing-store update. Physical presentation by the desktop compositor remains outside the test's observations.
- Medium — patch. `readFrameHandling` compared raw key bytes and rejected equivalent single- or double-quoted TOML keys. Accept both spellings and exercise them in `configuration`.
- Medium — patch. The deterministic deadlines and minimum frame jump did not bound actual timer speed. Compare the live frame number with a separate monotonic clock under load and during normal operation.
- Medium — patch. Reproduced the comparison failure in `shellsReturnAtCurrentAge` at 4×: the physical half diagonal was 800 pixels, so two additional shells were still visible. Control the physical extent before comparing frames.

## Design Notes

Derive radii from integer frame differences. Skip outlines beyond the farthest corner without storing a growing list. Use physical pixels like the point. Schedule against monotonic 60 Hz deadlines. In slowdown, wait for a paint before advancing; input repaints must never advance time.

## Verification

- `./src/compile.sh` and `cmake --build build/space-view --parallel 3` — build the app and tests.
- `ctest --test-dir build/space-view -V` and `QT_SCALE_FACTOR=2 ctest --test-dir build/space-view -V` — all cases pass at both scales.
- `./src/run.sh -platform offscreen` — check startup and inspect successive rendered frames. On a desktop, check responsive orbit, lighting, zoom and shell reappearance.
