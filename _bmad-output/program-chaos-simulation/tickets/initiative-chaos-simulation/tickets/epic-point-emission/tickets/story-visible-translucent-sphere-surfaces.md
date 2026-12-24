---
id: 3
type: story
title: "Visible translucent sphere surfaces"
parent: epic-point-emission
covers: [REQ-11, REQ-19, REQ-20, REQ-21, REQ-22]
invariants: [INV-3]
context: [_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md]
after: [epic-space-view]
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Visible translucent sphere surfaces

## Description

The viewer sees the expanding shells from Expanding existence as translucent, diffusely lit spherical surfaces rather than outlines.

## Requirements

- **REQ-11 — Shell appearance:** The simulation shall display each sphere as a thin, 20%-opaque spherical surface across its projected interior, not just its outline.
- **REQ-19 — Shell lighting:** The simulation shall illuminate each shell with diffuse shading from the scene light to reveal its spherical curvature.
- **REQ-20 — Orbit lighting:** WHEN the viewer orbits the camera, the simulation shall update shell shading to reflect the changed view of the fixed light.
- **REQ-21 — Shell highlights:** The simulation shall render shells without specular highlights or artificial rim lighting.
- **REQ-22 — Surface beyond the viewport:** WHEN a shell's outline leaves the viewport, the simulation shall continue rendering its projected surface within the viewport.

## Invariants & Boundaries

- Binding invariant: `INV-3` — distance as delay.
- Preserve the fixed point, emission timing, expansion, zoom scaling, and frame-handling behavior.
- Preserve the orthographic view and disabled cast shadows.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-11 | A shell is visible away from the point | Its surface is visible inside the projected outline, not only at the rim, with 20% opacity | Render and compositing inspection |
| REQ-11 | Multiple shells are visible | Inner spheres remain visible through translucent outer spheres, subject to accumulated opacity | Render and compositing inspection |
| REQ-11, INV-3 | Observe expanding shells at initial zoom and after zooming | Surfaces remain visible while their apparent radii follow the existing expansion and zoom behavior | Simulated-time and render test |
| REQ-19 | Inspect a single shell and nested shells | Diffuse shading from the scene light reveals spherical curvature | Render inspection |
| REQ-20 | Orbit the camera around the shells | Shading changes with the camera view while the scene light stays fixed in world space | Input and render comparison |
| REQ-21 | Inspect the visible shell surfaces | No specular highlight or artificial rim lighting appears | Render inspection |
| REQ-22 | A shell's outline passes beyond the viewport; change zoom and resize the view | The projected surface continues to contribute inside the viewport, subject to accumulated opacity | Render and compositing comparison |

Verify: Start the application and observe expanding spheres; inspect translucency and diffuse shading, then change zoom and orbit the camera. Check that the fixed light's shading changes with the view without glossy highlights, artificial rim light, or cast shadows.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md, Requirements and Invariants
- prd — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md, Journeys and flows; Rules, edge cases and failure modes

## Notes

- Risk: medium; an incorrect surface depiction undermines the simulation's core visual meaning.
- Decision (2026-12-23): user approved the requirements and verification.
- Decision (2026-12-23): adopt the approved PRD's diffuse shell-lighting, orbit response, and no-highlight requirements; retain the built plan and verify the current implementation against the updated contract.
- Decision (2026-12-23): adopt the PRD's viewport-surface requirement; the [follow-up plan](../../../plan-remove-shell-visibility-cutoff.md) records the cutoff removal and verification.
