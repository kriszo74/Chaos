---
id: 2
type: story
title: "Color the run by impulse phase and recolor in every phase"
parent: "epic-colors"
covers: ["REQ-10", "REQ-11", "REQ-13", "REQ-15", "REQ-22", "REQ-23", "REQ-24", "REQ-25", "REQ-28", "REQ-29", "REQ-36"]
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [1, "epic-source-preview"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Color the run by impulse phase and recolor in every phase

## Description

During a run the jelenpont and rendered impulse spheres follow the chosen and paired complementary colors by emission phase, and a palette selection recolors every phase immediately without changing simulation state. The chosen phase color updates at impulse boundaries and all emitted spheres use the chosen color when alternating existence is disabled.

## Requirements

- **REQ-10 — Jelenpont phase color:** The simulation shall display the jelenpont in the color of the current emission impulse phase: the chosen color during visible impulses or when alternating existence is disabled, and the paired complementary color during complementary (imperceptible) impulses when alternating existence is enabled.
- **REQ-11 — Visible impulse color with complementary display disabled:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render all N+1 spheres of each visible impulse — outer boundary, interior spheres and inner boundary — in the chosen color.
- **REQ-13 — Complementary display disabled:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render no complementary impulse interior sphere and no shared impulse boundary sphere in the paired complementary color.
- **REQ-15 — Jelenpont always visible:** The simulation shall keep the jelenpont visible and clickable in every impulse phase, including complementary phases with complementary display disabled.
- **REQ-22 — Immediate application:** WHEN the viewer selects a palette color in the source-preview popup, the simulation shall apply the chosen color and its paired complementary color immediately to the jelenpont, every rendered impulse sphere by category and shared-boundary rule, and the visible preview circles.
- **REQ-23 — Simulation state unchanged:** WHEN the viewer selects a palette color, the simulation shall keep simulation time, resolution level, run phase, alternating emission phase, impulse boundaries, AV, positions, centers, radii, camera, and zoom unchanged.
- **REQ-24 — All-phase application:** The simulation shall apply color selections while stopped at `t = 0`, running, paused, and held at the `t = 10` endpoint.
- **REQ-25 — Preview visibility unchanged:** Color selections shall not make the preview circles visible while the simulation is running, paused, or held at the `t = 10` endpoint.
- **REQ-28 — Impulse boundary jelenpont color update:** WHEN an alternating impulse boundary starts a new emission phase, the simulation shall update the displayed jelenpont color to the color of the impulse that starts at that boundary without altering the emission schedule, impulse boundaries, geometry, resolution cadence, or color pairing.
- **REQ-29 — Resolution-cadence and impulse color application:** The simulation shall apply the phase-linked jelenpont color and chosen/complementary impulse-sphere colors to every emitted sphere at the CAP-9 resolution cadence (N spheres per simulation time unit at emission times `k/N`; each thickness-1 kiáradási impulzus represented by N+1 spheres at `a + j/N`, N = 2 using three spheres at `a`, `a + 0.5`, `a + 1`; offered levels 2, 5 and 10; shipped default 2; baseline 1 fallback) without changing the cadence or impulse representation.
- **REQ-36 — Alternating-disabled color:** WHILE alternating existence is disabled, the simulation shall render every emitted léthullám sphere — all `10N` continuous positive-radius emitted spheres at the held `t = 10` endpoint — in the chosen color.

## Invariants & Boundaries

- Binding invariants: `INV-1` (View), `INV-2` (Moving first point), `INV-3` (Distance as delay), `INV-4` (Fixed run length), `INV-5` (Viewer control).
- Must not change: Simulation time, resolution level, run phase, alternating emission phase, impulse boundaries, AV, positions, centers, radii, camera and zoom on a color change.
- Must not change: Preview visibility rules and the source-preview popup behavior.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-10 | Jelenpont phase color scenario at the public app seam | The simulation shall display the jelenpont in the color of the current emission impulse phase: the chosen color during visible impulses or when alternating existence is disabled, and the paired complementary color during complementary (i... | Automated test; native or offscreen visual check |
| REQ-11 | Visible impulse color with complementary display disabled scenario at the public app seam | WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render all N+1 spheres of each visible impulse — outer boundary, interior spheres and inner boundary — in the chosen color. | Automated test; native or offscreen visual check |
| REQ-13 | Complementary display disabled scenario at the public app seam | WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render no complementary impulse interior sphere and no shared impulse boundary sphere in the paired complementary color. | Automated test; native or offscreen visual check |
| REQ-15 | Jelenpont always visible scenario at the public app seam | The simulation shall keep the jelenpont visible and clickable in every impulse phase, including complementary phases with complementary display disabled. | Automated test; native or offscreen visual check |
| REQ-22 | Immediate application scenario at the public app seam | WHEN the viewer selects a palette color in the source-preview popup, the simulation shall apply the chosen color and its paired complementary color immediately to the jelenpont, every rendered impulse sphere by category and shared-bounda... | Automated test; native or offscreen visual check |
| REQ-23 | Simulation state unchanged scenario at the public app seam | WHEN the viewer selects a palette color, the simulation shall keep simulation time, resolution level, run phase, alternating emission phase, impulse boundaries, AV, positions, centers, radii, camera, and zoom unchanged. | Automated test; native or offscreen visual check |
| REQ-24 | All-phase application scenario at the public app seam | The simulation shall apply color selections while stopped at `t = 0`, running, paused, and held at the `t = 10` endpoint. | Automated test; native or offscreen visual check |
| REQ-25 | Preview visibility unchanged scenario at the public app seam | Color selections shall not make the preview circles visible while the simulation is running, paused, or held at the `t = 10` endpoint. | Automated test; native or offscreen visual check |
| REQ-28 | Impulse boundary jelenpont color update scenario at the public app seam | WHEN an alternating impulse boundary starts a new emission phase, the simulation shall update the displayed jelenpont color to the color of the impulse that starts at that boundary without altering the emission schedule, impulse boundari... | Automated test; native or offscreen visual check |
| REQ-29 | Resolution-cadence and impulse color application scenario at the public app seam | The simulation shall apply the phase-linked jelenpont color and chosen/complementary impulse-sphere colors to every emitted sphere at the CAP-9 resolution cadence (N spheres per simulation time unit at emission times `k/N`; each thicknes... | Automated test; native or offscreen visual check |
| REQ-36 | Alternating-disabled color scenario at the public app seam | WHILE alternating existence is disabled, the simulation shall render every emitted léthullám sphere — all `10N` continuous positive-radius emitted spheres at the held `t = 10` endpoint — in the chosen color. | Automated test; native or offscreen visual check |

Verify: Run, pause and hold at t = 10, change palette colors and verify the jelenpont phase color, rendered sphere colors, impulse-boundary updates and unchanged simulation state/time/resolution/preview visibility.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-colors/epic-colors.md`, Requirements
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-colors/prd-epic-colors.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Scope source: final Colors epic PRD v1.2.0, aligned UX companions and accepted architecture v1.3.0, adopted by the 2026-12-25 fresh replan.
- Risk: medium — Run, pause and hold at t = 10, change palette colors and verify the jelenpont phase color, rendered sphere colors, impulse-boundary updates and unchanged simulation state/time/resolution/preview visibility.
