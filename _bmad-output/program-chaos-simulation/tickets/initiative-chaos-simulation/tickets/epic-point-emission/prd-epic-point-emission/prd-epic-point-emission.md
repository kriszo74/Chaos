---
title: "A point emits its existence"
template: prd-epic
label: "Epic PRD"
version: 1.2.0
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
status: final
created: "2026-12-23"
updated: "2026-12-23"
sources:
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md"
  - "_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md"
  - "src/main.cpp"
  - "src/space-view.h"
  - "src/space-view.cpp"
  - "src/space-view-test.cpp"
  - "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/tickets/story-expanding-existence-plan.md"
---

# A point emits its existence

## Table of Contents

- [Context](#context) — purpose, scope, inherited constraints
- [Invariants](#invariants) — binding rules
- [Journeys and flows](#journeys-and-flows) — viewing the point and its emission
- [Requirements](#requirements) — testable behavior
- [Rules, edge cases and failure modes](#rules-edge-cases-and-failure-modes) — occlusion, timing, configuration
- [Instrumentation](#instrumentation) — verification
- [Seams](#seams) — space view and run control
- [Changes to the parent](#changes-to-the-parent) — propagation clarification
- [Chunky story slice map](#chunky-story-slice-map) — proposed slices and coverage
- [Open questions](#open-questions) — unresolved details

## Context
This epic makes one point's expanding existence visible, so the viewer can see how far it propagates over time. It owns the emission slice of **point appearance (CAP-2)** in the [initiative](../../../initiative-chaos-simulation.md#capabilities), subject to **fixed first point (INV-2)** and **distance as delay (INV-3)** in its [invariants](../../../initiative-chaos-simulation.md#invariants).

The epic also covers the point's visible appearance.

The initiative has no tiered OKRs. Multiple points, run controls, pulsation, and rotation are outside this epic, as stated in the [epic ticket](../epic-point-emission.md#boundaries).

## Invariants

Inherit [fixed first point (INV-2) and distance as delay (INV-3)](../../../initiative-chaos-simulation.md#invariants); no additional local invariant is defined.

## Journeys and flows
The point emits one sphere per second to represent continuous existence. The spheres appear as thin shells with 20% opacity in the same turquoise color as the point, so the viewer can see the inner spheres. Each shell's spherical surface is visible across its projected interior, not just as a circular outline; the result must read as a translucent sphere rather than a ring. Subtle diffuse lighting from the scene light reveals the curvature without a glossy highlight or artificial rim light. As the viewer orbits, the shading changes with the view of the fixed light. Overlapping translucent shells naturally reduce the visibility of inner shells. The program is designed for 60 frames per second, or 600 frames over 10 seconds.

For this epic, emission starts automatically when the application starts and continues beyond 10 seconds. User-controlled start and the stop at 10 seconds belong to the later run-control epic.

Emitted spheres continue expanding for as long as the application runs. A shell's outline can leave the viewport while its projected surface still covers the view. The surface remains visible, subject to accumulated opacity. Zoom can bring the outline back into view at its current radius.

When the machine cannot sustain the target frame rate, a setting in the program's own `src/config.toml` chooses between dropping frames and slowing the simulation. The program reads it at startup; changes take effect at the next start. The default is frame dropping, so the 10-second simulation keeps pace with real time. In slowdown mode, every simulation frame is displayed, so 10 seconds of simulation can take longer than 10 seconds of real time.

If `src/config.toml` is missing or its frame-handling setting is invalid, the program starts in the default frame-dropping mode.

During the first 10 seconds, 10 spheres are emitted at simulation times 0 through 9 seconds. In this epic's uninterrupted run, another sphere is emitted at 10 seconds and emission continues; the later run-control epic owns the 10-second cutoff.

The fixed point appears as a solid turquoise (`#40E0D0`) sphere, initially 6 pixels in diameter on screen. Zoom does not change its displayed diameter. The diameter can be revisited later based on the visual result. Emitted shells use the same color. A newly emitted sphere exists and expands immediately, even when the point obscures it.

At the application's initial zoom, a sphere's radius increases by 1 pixel per frame along the horizontal x-axis at the planned 60 frames per second. Zoom changes the apparent growth rate, not the underlying expansion.

The first sphere has zero radius at simulation time 0 and is not visible. At 1/60 second, it extends 1 pixel in each of the negative and positive x directions at the initial zoom.

The viewer observes the event from outside; delayed visibility at the camera is not intended. The distant-observer example in the brief was an analogy. Each sphere's radius shows how far the point's existence has propagated since that sphere was emitted.

**UJ-1 — View the fixed point:** The viewer starts the application and sees the turquoise point at the origin. The viewer changes zoom; the point stays 6 pixels across and cannot be moved. (REQ-01–REQ-05)

**UJ-2 — Watch existence propagate:** The viewer starts the application; the first sphere begins with radius zero. At 1/60 simulated second its horizontal radius is 1 pixel at initial zoom. A new sphere starts each simulated second; existing spheres keep expanding, including outside the view. A shell's surface remains visible when its outline leaves the viewport, subject to accumulated opacity. Zoom changes the apparent size of the shells. Their diffuse shading reveals their curvature and changes as the viewer orbits. (REQ-06–REQ-13, REQ-19–REQ-22)

**UJ-3 — Choose timing under load:** The viewer selects a frame-handling mode in the program's configuration before startup. The default drops frames to maintain real-time progression; the alternative slows simulation time to display every frame. Missing or invalid settings use the default. (REQ-14–REQ-18)

## Requirements

- **REQ-01 — Fixed point:** The simulation shall position the point at the origin (0,0,0).
- **REQ-02 — Point movement:** The simulation shall prevent the viewer from moving the point.
- **REQ-03 — Point appearance:** The simulation shall display the point as a solid sphere.
- **REQ-04 — Point size:** The simulation shall display the point at 6 pixels in diameter regardless of zoom.
- **REQ-05 — Shared color:** The simulation shall color the point and emitted shells turquoise `#40E0D0`.
- **REQ-06 — Automatic start:** WHEN the application starts, the simulation shall begin emitting spheres.
- **REQ-07 — Emission interval:** WHILE the simulation advances, the simulation shall emit a sphere every simulated second.
- **REQ-08 — Initial sphere:** WHEN the simulation emits a sphere, the simulation shall give the sphere zero initial radius.
- **REQ-09 — Expansion rate:** At initial zoom, the simulation shall increase each sphere's projected horizontal radius by 60 pixels per simulated second.
- **REQ-10 — Zoom scaling:** WHEN the viewer changes zoom, the simulation shall scale the apparent radius of each emitted sphere with the view.
- **REQ-11 — Shell appearance:** The simulation shall display each sphere as a thin, 20%-opaque spherical surface across its projected interior, not just its outline.
- **REQ-12 — Continuing expansion:** WHILE the application runs, the simulation shall continue expanding emitted spheres.
- **REQ-13 — Off-screen spheres:** WHEN an emitted sphere leaves the view, the simulation shall preserve its expansion so it can reappear.
- **REQ-14 — Frame-rate target:** The simulation shall target 60 displayed frames per second.
- **REQ-15 — Configurable frame handling:** The simulation shall read frame-handling mode from the program's `src/config.toml` at startup.
- **REQ-16 — Frame-drop default:** IF `src/config.toml` is missing or its frame-handling setting is invalid, THEN the simulation shall use frame dropping.
- **REQ-17 — Frame-drop timing:** WHILE frame dropping is selected, the simulation shall advance in real time.
- **REQ-18 — Slowdown timing:** WHILE simulation slowdown is selected, the simulation shall display every simulation frame, slowing simulation time when necessary.
- **REQ-19 — Shell lighting:** The simulation shall illuminate each shell with diffuse shading from the scene light to reveal its spherical curvature.
- **REQ-20 — Orbit lighting:** WHEN the viewer orbits the camera, the simulation shall update shell shading to reflect the changed view of the fixed light.
- **REQ-21 — Shell highlights:** The simulation shall render shells without specular highlights or artificial rim lighting.
- **REQ-22 — Surface beyond the viewport:** WHEN a shell's outline leaves the viewport, the simulation shall continue rendering its projected surface within the viewport.

## Rules, edge cases and failure modes
| Case | Expected behavior |
| --- | --- |
| New shell hidden by the point | The sphere exists and expands from emission even if the point obscures it. |
| Shell viewed in projection | The visible spherical surface extends across the projected interior; an outline-only ring does not satisfy the requirement. Inner spheres remain visible through translucent shells, subject to accumulated opacity. |
| Camera orbits a shell | The scene light stays fixed in world space; the visible shading changes with camera orientation. Shading conveys curvature without glossy highlights, artificial rim light, or cast shadows. |
| Frame-rate target cannot be sustained | Apply the configured frame-handling mode; frame dropping is the default. |
| Missing program config or invalid frame-handling setting | Start in frame-dropping mode. |
| Shell outline leaves the viewport | Continue rendering the projected surface within the viewport, subject to accumulated opacity. Continue expansion so zoom can reveal the outline at its current radius. |

## Instrumentation

There are no target OKR bands. Verify the fixed point, screen size, color, shell opacity, emission times and expansion against the requirements. Inspect a visible shell away from both the point and the shell's outline to verify that its surface is visible across the projected interior; with multiple shells, verify that inner spheres remain visible through outer shells, subject to accumulated opacity. Verify that a surface still contributes after its outline crosses the viewport boundary, including after zoom and resize. Inspect a single shell and nested shells for diffuse shading that conveys curvature without a glossy highlight or artificial rim; orbit the camera and verify that the shading changes while the scene light remains fixed. Verify both timing modes under insufficient rendering capacity and the missing or invalid configuration fallback.

## Seams

| Other side | Relationship | Owner / availability |
| --- | --- | --- |
| Space view | Supplies the orthographic view, camera orientation and zoom into which this epic displays the point and shells. | Space-view epic; current scene is empty. |
| Run control | Replaces the temporary automatic, uninterrupted run with user-controlled start and a 10-second stop. | Later run-control epic; not required for this epic's intermediate behavior. |

## Changes to the parent
With the author's confirmation, the initiative and epic now describe distance as the radius reached over time, without camera visibility delay. The brief retains the original analogy.

## Chunky story slice map
Candidate slices, subject to refinement:

1. **Visible fixed point:** Show the turquoise point at the origin and preserve its screen size during zoom.
2. **Expanding existence:** Emit and display expanding shells, including timing, continued expansion, and frame-handling configuration.
3. **Visible translucent sphere surfaces:** Correct the outline-only rendering and display translucent, diffusely lit spherical surfaces.

| Requirement or invariant | Owning candidate story |
| --- | --- |
| REQ-01–REQ-05; INV-2 | Visible fixed point |
| REQ-06–REQ-10, REQ-12–REQ-18; INV-3 | Expanding existence |
| REQ-11, REQ-19–REQ-22; INV-3 | Visible translucent sphere surfaces |

## Open questions

None identified. The point diameter can be revisited after viewing the result.
