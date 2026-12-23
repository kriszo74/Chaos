---
id: 3
type: story
title: "Visible translucent sphere surfaces"
parent: epic-point-emission
covers: [REQ-11]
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

The viewer sees the expanding shells from Expanding existence as translucent spherical surfaces rather than outlines.

## Requirements

- **REQ-11 — Shell appearance:** The simulation shall display each sphere as a thin, 20%-opaque spherical surface across its projected interior, not just its outline.

## Invariants & Boundaries

- Binding invariant: `INV-3` — distance as delay.
- Preserve the fixed point, emission timing, expansion, zoom scaling, and frame-handling behavior.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-11 | A shell is visible away from the point | Its surface is visible inside the projected outline, not only at the rim, with 20% opacity | Render and compositing inspection |
| REQ-11 | Multiple shells are visible | Inner spheres remain visible through the translucent outer spheres | Render and compositing inspection |
| REQ-11, INV-3 | Observe expanding shells at initial zoom and after zooming | Surfaces remain visible while their apparent radii follow the existing expansion and zoom behavior | Simulated-time and render test |

Verify: Start the application and observe multiple expanding spheres; inspect their projected interiors and visibility through outer spheres, then change zoom.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md, Requirements and Invariants
- prd — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md, Journeys and flows; Rules, edge cases and failure modes

## Notes

- Risk: medium; an incorrect surface depiction undermines the simulation's core visual meaning.
- Decision (2026-12-23): user approved the requirements and verification.
