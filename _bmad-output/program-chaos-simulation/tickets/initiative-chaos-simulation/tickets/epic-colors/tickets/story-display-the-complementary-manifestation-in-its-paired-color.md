---
id: 3
type: story
title: "Display the complementary manifestation in its paired color"
parent: "epic-colors"
covers: ["REQ-12", "REQ-14", "REQ-31", "REQ-35"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [2, "epic-source-preview"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Display the complementary manifestation in its paired color

## Description

With alternating existence and complementary display enabled, complementary impulse spheres render beside visible impulse spheres with the same shell appearance and diffuse lighting, distinguished only by the paired complementary color. Shared impulse boundaries render once in the starting-impulse category color and complementary interiors use the paired complementary color.

## Requirements

- **REQ-12 — Complementary impulse interior color:** WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render every interior sphere of each complementary impulse in the paired complementary color.
- **REQ-14 — Complementary display enabled:** WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render the spheres of both visible and complementary impulses at the current resolution level, with each shared impulse boundary sphere rendered once.
- **REQ-31 — Complementary appearance parity:** The simulation shall render complementary impulse spheres with the same thin, 20%-opaque translucent shell surface, geometry, expansion and diffuse lighting as visible impulse spheres, using only the paired complementary color as the distinction with no outline-only or other non-color appearance difference.
- **REQ-35 — Shared impulse boundary color precedence:** WHILE alternating existence and complementary display are enabled, the simulation shall color each shared impulse boundary sphere once in the category color of the impulse that starts at that boundary and each interior impulse sphere in its own impulse's category color, so a visible impulse's outer boundary is chosen while its inner boundary is already paired complementary.

## Invariants & Boundaries

- Binding invariants: none beyond the epic's inherited invariants.
- Must not change: The thin 20%-opaque translucent shell appearance, diffuse lighting and geometry; no outline-only or other non-color distinction.
- Must not change: Alternating schedule, impulse boundaries and CAP-10 palette/pair values.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-12 | Complementary impulse interior color scenario at the public app seam | WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render every interior sphere of each complementary impulse in the paired complementary color. | Automated test; native or offscreen visual check |
| REQ-14 | Complementary display enabled scenario at the public app seam | WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render the spheres of both visible and complementary impulses at the current resolution level, with each shared impulse boundary sphere ren... | Automated test; native or offscreen visual check |
| REQ-31 | Complementary appearance parity scenario at the public app seam | The simulation shall render complementary impulse spheres with the same thin, 20%-opaque translucent shell surface, geometry, expansion and diffuse lighting as visible impulse spheres, using only the paired complementary color as the dis... | Automated test; native or offscreen visual check |
| REQ-35 | Shared impulse boundary color precedence scenario at the public app seam | WHILE alternating existence and complementary display are enabled, the simulation shall color each shared impulse boundary sphere once in the category color of the impulse that starts at that boundary and each interior impulse sphere in ... | Automated test; native or offscreen visual check |

Verify: Enable alternating existence and complementary display; verify paired complementary waves, shared-boundary color precedence, color-only distinction and hidden complementary spheres when complementary display is disabled.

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
- Risk: medium — Enable alternating existence and complementary display; verify paired complementary waves, shared-boundary color precedence, color-only distinction and hidden complementary spheres when complementary display is disabled.
