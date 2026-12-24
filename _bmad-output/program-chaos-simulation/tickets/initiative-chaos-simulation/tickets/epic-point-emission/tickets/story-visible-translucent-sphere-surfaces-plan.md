---
title: 'Visible translucent sphere surfaces'
type: bugfix
ticket: 3
created: '2026-12-23'
status: done
model: 'GPT-6.3 Astra (openai/gpt-6.3-astra)'
baseline_revision: '8d8f1aa753f5163b60afbd9c867946a58b823f33'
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

**Traces:** REQ-11 (shell appearance), INV-3 (distance as delay).

**Problem:** Emissions currently appear as hollow rings. The viewer needs to see translucent spherical surfaces, including where they overlap.

**Approach:** Render a thin, shaded turquoise surface at 20% opacity across each visible sphere's projected interior. Keep inner spheres visible through outer layers. Preserve the fixed point, emission timing, age-based radii, zoom, orbit and frame handling.

</frozen-after-approval>

## Implementation Notes

The existing Qt painter and offscreen tests cover this correction in `src/space-view.cpp` and `src/space-view-test.cpp`. Retain the emission model and the built plan for Expanding existence.

- `src/space-view-test.cpp`: replaced the requirement for empty pixels inside the rim. Isolate a 40-pixel sphere at frame 40 and a 100-pixel sphere at frame 50 with doubled zoom. Compare their contributions to the nested image at frame 100 with initial zoom. Check orbit away from the point so its own shading cannot mask a flat shell.
- The new interior and orbit assertions both failed against the old renderer. `src/space-view.cpp` now shades each projected surface with a radial gradient focused toward the scene light. All stops use 20% opacity. Paint from inner to outer and keep the opaque point on top. Retain the existing visibility rule that drops a shell from rendering once its rim passes the farthest corner; zoom can reveal it again.
- The application and tests built successfully. All 15 Qt cases passed at 1×, 1.3×, 1.5×, 2× and 4×. The offscreen launch succeeded. Qt minimal captures showed a shaded interior in a single sphere and five distinguishable nested surfaces with a bright fixed center.
- User decision during review: retain 20% opacity per layer and accept natural attenuation. Skip only contributions below half an 8-bit channel level in ideal compositing. Preserve all simulated ages. The renderer recomputes the visible range on every paint and keeps extra layers for antialiased edges. Qt's per-layer rounding can differ from ideal arithmetic.
- Final verification: all 16 cases passed at all five scales. The build, offscreen launch and whitespace check succeeded. Visual checks used captured frames without a desktop session.
- Follow-up to the user's visual reference: the final renderer uses a uniform turquoise brush at 20% opacity. Only overlaps change the interior color. Removed the shell highlight, dark band and bright rim; retained lighting on the fixed point. The tests now check uniformity throughout the interior and unchanged shell colors during orbit. All 16 cases passed at 1× and 2×, and a Qt minimal capture showed five uniform bands.
- Subsequent user refinement: introduce subtle diffuse lighting to show curvature without a glossy highlight or rim. `src/space-view.cpp` reconstructs front hemisphere normals from the orthographic projection and uses the world light's direction at the common origin. `src/space-view.h` caches the shading across radii until orbit changes the light direction in view space. Opacity stays at 20%. `src/space-view-test.cpp` verifies gradual falloff and a change of illumination during orbit. Both checks failed on the uniform version; all 16 cases passed with diffuse lighting at 1×, 1.5× and 2×. Inspected single and nested surfaces in Qt minimal captures.
- Trace reconciliation (2026-12-24): the approved [story](story-visible-translucent-sphere-surfaces.md#requirements) also covers REQ-19 (diffuse shell lighting), REQ-20 (lighting during orbit), and REQ-21 (no specular or artificial rim lighting). The lighting refinement and its verification are recorded above. REQ-22 (surface beyond the viewport) was added later; its implementation and verification are recorded in the [follow-up plan](../../../plan-remove-shell-visibility-cutoff.md). The earlier viewport-culling note describes the original build, not the current behavior.

## Plan Change Log

- The user's reference supersedes the original shading choice. Preserve the existing background, fixed point and layer opacity; use uniform shell surfaces without lighting effects.
- The user then requested gentle curvature cues. Replace uniform brightness with diffuse lighting from sphere normals; retain constant opacity and omit specular and rim effects.

## Review Triage Log

- Medium — halt for a rendering decision. At frame 2280 and ¼ zoom in a 960 × 640 viewport, 37 outer surfaces transmit only 0.026% of the innermost sphere's contribution. A temporary Qt probe measured green-channel differences of 0, 0, 0 and −1 across its 15-pixel radius. Exact 20% compositing loses the inner boundary at this density.
- High — halt for the same decision. At frame 216000 and 1/512 zoom the synchronous renderer draws 3600 positive-radius surfaces. A single offscreen 960 × 640 grab took 4461 ms in the temporary probe. Dropping frames cannot unblock the GUI during this draw.
- Medium — patched. Neighboring colors differ inside a gradient. `checkSurfaceEdge` now requires a sharp outward green-channel decrease of at least six levels on all four axes. The complete default suite and focused 2× tests passed after the change.
- Resolution of both halted findings: accepted natural attenuation and bounded the work by skipping fully obscured inner surfaces after 28 covering layers plus an antialiasing margin. `denseSurfaces` verifies attenuation, the one-hour radius and recovery after zoom. The same 960 × 640 grab at 1/512 zoom took 102 ms in the final single-suite run. This extreme case still exceeds the 16.7 ms frame budget; the configured timing policy handles overload.

## Verification

- `./src/compile.sh` and `cmake --build build/space-view --parallel 3` — build the application and test target.
- `ctest --test-dir build/space-view -V` — verify surface color and opacity away from the point and rim, overlapping shells, growth, orbit, zoom, reappearance and prior regressions. Repeat with `QT_SCALE_FACTOR=2`.
- Launch `./src/run.sh -platform offscreen` and inspect rendered frames with one and multiple shells using Qt's minimal platform. Verify soft curvature, translucency, the absence of a shiny rim and the fixed point visually.
