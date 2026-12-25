---
id: 1
type: story
title: "Choose a palette color and see it at rest"
parent: "epic-colors"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07", "REQ-08", "REQ-09", "REQ-16", "REQ-17", "REQ-18", "REQ-19", "REQ-20", "REQ-21", "REQ-26", "REQ-27"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: ["epic-source-preview"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Choose a palette color and see it at rest

## Description

The source-preview popup offers the fixed 10-color palette in five reciprocal pairs so the viewer can choose a color for the point and its waves. At rest the chosen color appears on the jelenpont and preview circles, the palette names and pair mappings stay fixed, and the choice is retained for the session only.

## Requirements

- **REQ-01 — Fixed palette:** The simulation shall offer only the fixed built-in palette of 10 colors arranged as five reciprocal complementary pairs — Turquoise `#40E0D0` ↔ Coral `#FF5263`, Sky blue `#17C4FE` ↔ Orange `#FF6C05`, Azure `#1D8DFF` ↔ Amber `#E8C122`, Violet `#BD62FE` ↔ Lime `#C5F716`, Rose `#F852B4` ↔ Mint `#39EF90` — and no custom color values.
- **REQ-02 — Complementary pairing and contrast:** The simulation shall pair each palette color reciprocally with its partner and keep every palette color and pair distinct, approximately opposite in hue family, and visible against the `#03050C` view background for solid point size and 20%-opaque diffuse-lit shells.
- **REQ-03 — One chosen color per point:** The simulation shall let the viewer choose one palette color for the jelenpont together with its léthullámok; the reciprocal paired complementary color follows from the chosen color.
- **REQ-04 — Color control location:** The source-preview popup shall contain the color control for the jelenpont's chosen palette color.
- **REQ-05 — Color control display:** WHEN the source-preview popup opens, the simulation shall display the currently selected palette color in the color control.
- **REQ-06 — Existing popup behavior preserved:** The color control shall not change the source-preview popup's open, close, placement, or AV control behavior.
- **REQ-07 — Default color pair:** The simulation shall start each application session with Turquoise `#40E0D0` as the chosen color and Coral `#FF5263` as its paired complementary color.
- **REQ-08 — Session-only persistence:** The simulation shall not persist the chosen color across application restarts.
- **REQ-09 — Session retention:** The simulation shall retain the chosen color across Stop, pause, resume, the held `t = 10` endpoint, new runs and resolution changes during the application session.
- **REQ-16 — Preview circle color:** WHILE the preview circles are visible at `t = 0`, the simulation shall draw them in the chosen color at 65% opacity, excluding the paired complementary color and complementary impulse spheres and independent of alternating impulses and resolution level.
- **REQ-17 — Colored elements:** The simulation shall apply colors only to the jelenpont, its emitted léthullám impulse spheres, and its preview circles.
- **REQ-18 — Unchanged elements:** The simulation shall keep the view background, the fixed scene light, and the existing interface colors unchanged when colors change.
- **REQ-19 — Jelenpont appearance:** The simulation shall render the jelenpont as the inherited solid 6-physical-pixel sphere in its current phase color regardless of zoom.
- **REQ-20 — Shell appearance:** The simulation shall render every rendered visible or complementary impulse sphere as the inherited thin, 20%-opaque translucent spherical surface in its rendered color.
- **REQ-21 — Lighting preserved:** The simulation shall apply the inherited diffuse lighting from the fixed scene light to the jelenpont and each rendered impulse sphere using its rendered color, without specular highlights, cast shadows, or artificial rim lighting.
- **REQ-26 — Default fallback:** IF no valid palette color is selected, THEN the simulation shall use Turquoise `#40E0D0` and its paired complementary Coral `#FF5263`.
- **REQ-27 — Background visibility:** The simulation shall keep the jelenpont and its léthullám impulse spheres distinguishable from the `#03050C` view background for every palette color and paired complementary color.

## Invariants & Boundaries

- Binding invariants: none beyond the epic's inherited invariants.
- Must not change: The source-preview popup's existing open, close, placement, Escape, outside-click, new-run and AV behavior.
- Must not change: The 6-pixel point size, 20%-opaque shell surface, diffuse lighting, view background, light and interface chrome.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01 | Fixed palette scenario at the public app seam | The simulation shall offer only the fixed built-in palette of 10 colors arranged as five reciprocal complementary pairs — Turquoise `#40E0D0` ↔ Coral `#FF5263`, Sky blue `#17C4FE` ↔ Orange `#FF6C05`, Azure `#1D8DFF` ↔ Amber `#E8C122`, Vi... | Automated test; native or offscreen visual check |
| REQ-02 | Complementary pairing and contrast scenario at the public app seam | The simulation shall pair each palette color reciprocally with its partner and keep every palette color and pair distinct, approximately opposite in hue family, and visible against the `#03050C` view background for solid point size and 2... | Automated test; native or offscreen visual check |
| REQ-03 | One chosen color per point scenario at the public app seam | The simulation shall let the viewer choose one palette color for the jelenpont together with its léthullámok; the reciprocal paired complementary color follows from the chosen color. | Automated test; native or offscreen visual check |
| REQ-04 | Color control location scenario at the public app seam | The source-preview popup shall contain the color control for the jelenpont's chosen palette color. | Automated test; native or offscreen visual check |
| REQ-05 | Color control display scenario at the public app seam | WHEN the source-preview popup opens, the simulation shall display the currently selected palette color in the color control. | Automated test; native or offscreen visual check |
| REQ-06 | Existing popup behavior preserved scenario at the public app seam | The color control shall not change the source-preview popup's open, close, placement, or AV control behavior. | Automated test; native or offscreen visual check |
| REQ-07 | Default color pair scenario at the public app seam | The simulation shall start each application session with Turquoise `#40E0D0` as the chosen color and Coral `#FF5263` as its paired complementary color. | Automated test; native or offscreen visual check |
| REQ-08 | Session-only persistence scenario at the public app seam | The simulation shall not persist the chosen color across application restarts. | Automated test; native or offscreen visual check |
| REQ-09 | Session retention scenario at the public app seam | The simulation shall retain the chosen color across Stop, pause, resume, the held `t = 10` endpoint, new runs and resolution changes during the application session. | Automated test; native or offscreen visual check |
| REQ-16 | Preview circle color scenario at the public app seam | WHILE the preview circles are visible at `t = 0`, the simulation shall draw them in the chosen color at 65% opacity, excluding the paired complementary color and complementary impulse spheres and independent of alternating impulses and r... | Automated test; native or offscreen visual check |
| REQ-17 | Colored elements scenario at the public app seam | The simulation shall apply colors only to the jelenpont, its emitted léthullám impulse spheres, and its preview circles. | Automated test; native or offscreen visual check |
| REQ-18 | Unchanged elements scenario at the public app seam | The simulation shall keep the view background, the fixed scene light, and the existing interface colors unchanged when colors change. | Automated test; native or offscreen visual check |
| REQ-19 | Jelenpont appearance scenario at the public app seam | The simulation shall render the jelenpont as the inherited solid 6-physical-pixel sphere in its current phase color regardless of zoom. | Automated test; native or offscreen visual check |
| REQ-20 | Shell appearance scenario at the public app seam | The simulation shall render every rendered visible or complementary impulse sphere as the inherited thin, 20%-opaque translucent spherical surface in its rendered color. | Automated test; native or offscreen visual check |
| REQ-21 | Lighting preserved scenario at the public app seam | The simulation shall apply the inherited diffuse lighting from the fixed scene light to the jelenpont and each rendered impulse sphere using its rendered color, without specular highlights, cast shadows, or artificial rim lighting. | Automated test; native or offscreen visual check |
| REQ-26 | Default fallback scenario at the public app seam | IF no valid palette color is selected, THEN the simulation shall use Turquoise `#40E0D0` and its paired complementary Coral `#FF5263`. | Automated test; native or offscreen visual check |
| REQ-27 | Background visibility scenario at the public app seam | The simulation shall keep the jelenpont and its léthullám impulse spheres distinguishable from the `#03050C` view background for every palette color and paired complementary color. | Automated test; native or offscreen visual check |

Verify: Open the source-preview popup, select palette colors and verify the default Turquoise/Coral pair, palette-only selection, immediate recolor at rest, preview circles at 65% opacity and reset on restart.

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
- Risk: medium — Open the source-preview popup, select palette colors and verify the default Turquoise/Coral pair, palette-only selection, immediate recolor at rest, preview circles at 65% opacity and reset on restart.
