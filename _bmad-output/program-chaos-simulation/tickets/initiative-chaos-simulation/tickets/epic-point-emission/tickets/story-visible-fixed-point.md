---
id: 1
type: story
title: "Visible fixed point"
parent: epic-point-emission
covers: [REQ-01, REQ-02, REQ-03, REQ-04, REQ-05]
invariants: [INV-2]
context: [_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md]
after: [epic-space-view]
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Visible fixed point

## Description

The viewer sees the fixed turquoise point at the origin, maintaining its screen size during zoom.

## Requirements

- **REQ-01 — Fixed point:** The simulation shall position the point at the origin (0,0,0).
- **REQ-02 — Point movement:** The simulation shall prevent the viewer from moving the point.
- **REQ-03 — Point appearance:** The simulation shall display the point as a solid sphere.
- **REQ-04 — Point size:** The simulation shall display the point at 6 pixels in diameter regardless of zoom.
- **REQ-05 — Point color:** The simulation shall color the point turquoise `#40E0D0`.

## Invariants & Boundaries

- Binding invariant: `INV-2` — fixed first point.
- Preserve the space view's orthographic projection and existing camera and zoom controls.
- Emitted shells and their color are delivered in the next story.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, INV-2 | Start; use available pointer and camera controls | Point remains at world origin and cannot be moved | Automated state and input test |
| REQ-03, REQ-05 | Initial view | Solid turquoise point, `#40E0D0` | Render inspection and automated color check |
| REQ-04 | Initial view and multiple zoom levels | Point diameter remains 6 screen pixels | Render measurement |

Verify: Start the application, observe the fixed point, zoom in and out, and exercise camera controls; the point remains fixed and 6 pixels across.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md, Requirements and Invariants
- prd — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md, Journeys and flows

## Notes

- Risk: medium; incorrect position or scale undermines the foundation for the emission view.
