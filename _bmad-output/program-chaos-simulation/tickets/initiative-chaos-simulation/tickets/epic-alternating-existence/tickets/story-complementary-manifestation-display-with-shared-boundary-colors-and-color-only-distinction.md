---
id: 3
type: story
title: "Complementary manifestation display with shared-boundary colors and color-only distinction"
parent: "epic-alternating-existence"
covers: ["REQ-19", "REQ-20", "REQ-21", "REQ-45", "REQ-50"]
invariants: ["INV-3"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [2, "epic-resolution-increase"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Complementary manifestation display with shared-boundary colors and color-only distinction

## Description

When alternating existence and complementary display are enabled, complementary impulse spheres render beside visible impulse spheres with the same thin 20%-opaque translucent shell appearance, geometry and diffuse lighting, distinguished only by CAP-10 paired complementary color. Shared impulse boundaries render once in the color of the impulse starting there and interior spheres in their impulse color, with complementary display off hiding all complementary interiors and boundary colors.

## Requirements

- **REQ-19 — Complementary display:** WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render in the visible szimulációs tér the spheres of both visible and complementary impulses at the current resolution level, including all N+1 spheres per impulse with each shared impulse boundary rendered once.
- **REQ-20 — Complementary color-only distinction:** The simulation shall render each complementary impulse sphere with the same thin, 20%-opaque translucent spherical shell appearance, geometry and diffuse lighting as a visible impulse sphere, using only the paired complementary color supplied by színek (CAP-10) as the distinction.
- **REQ-21 — Complementary hidden when disabled:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall not render any complementary impulse interior sphere and shall not render any shared impulse boundary sphere in the complementary color.
- **REQ-45 — Resolution independent of colors:** The simulation shall keep all impulse-sphere and jelenpont colors governed only by the CAP-10 color rules, independent of resolution level and resolution changes.
- **REQ-50 — Shared boundary color when complementary display is enabled:** WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render each shared impulse-boundary sphere once in the category color of the impulse that starts at that boundary and each interior impulse sphere in the category color of its impulse.

## Invariants & Boundaries

- Binding invariants: `INV-3` (Distance as delay).
- Must not change: Complementary spheres keep the same shell appearance, expansion and diffuse lighting; only the paired complementary color distinguishes them.
- Must not change: Alternating schedule, resolution cadence, impulse boundaries, AV, pause, held endpoint and preview behavior remain unchanged by color changes.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-19 | Complementary display scenario at the public app seam | WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render in the visible szimulációs tér the spheres of both visible and complementary impulses at the current resolution level, including all... | Automated test; native or offscreen visual check |
| REQ-20 | Complementary color-only distinction scenario at the public app seam | The simulation shall render each complementary impulse sphere with the same thin, 20%-opaque translucent spherical shell appearance, geometry and diffuse lighting as a visible impulse sphere, using only the paired complementary color sup... | Automated test; native or offscreen visual check |
| REQ-21 | Complementary hidden when disabled scenario at the public app seam | WHILE alternating existence is enabled and complementary display is disabled, the simulation shall not render any complementary impulse interior sphere and shall not render any shared impulse boundary sphere in the complementary color. | Automated test; native or offscreen visual check |
| REQ-45 | Resolution independent of colors scenario at the public app seam | The simulation shall keep all impulse-sphere and jelenpont colors governed only by the CAP-10 color rules, independent of resolution level and resolution changes. | Automated test; native or offscreen visual check |
| REQ-50 | Shared boundary color when complementary display is enabled scenario at the public app seam | WHILE alternating existence is enabled and complementary display is enabled, the simulation shall render each shared impulse-boundary sphere once in the category color of the impulse that starts at that boundary and each interior impulse... | Automated test; native or offscreen visual check |

Verify: Enable complementary display at N = 2/5/10, verify visible + complementary colors, shared-boundary precedence, color-only appearance parity, total 10N rendered count, and hiding when complementary or alternating display is disabled.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-alternating-existence/epic-alternating-existence.md`, Requirements
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-alternating-existence/prd-epic-alternating-existence.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Scope source: final Alternating existence epic PRD v1.3.0, aligned UX companions and accepted architecture v1.3.0, adopted by the 2026-12-25 fresh replan.
- Risk: medium — Enable complementary display at N = 2/5/10, verify visible + complementary colors, shared-boundary precedence, color-only appearance parity, total 10N rendered count, and hiding when complementary or alternating display is disabled.
