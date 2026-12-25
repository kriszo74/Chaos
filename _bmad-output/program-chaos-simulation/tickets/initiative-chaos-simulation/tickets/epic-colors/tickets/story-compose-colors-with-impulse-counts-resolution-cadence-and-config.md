---
id: 4
type: story
title: "Compose colors with impulse counts, resolution cadence and config"
parent: "epic-colors"
covers: ["REQ-30", "REQ-32", "REQ-33", "REQ-34", "REQ-37"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [3, "epic-source-preview"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Compose colors with impulse counts, resolution cadence and config

## Description

Colors compose with CAP-9 resolution levels, the N+1-sphere impulse representation and the held t = 10 displayed counts without changing resolution, phase, impulse boundaries or colors. Color state is session-only, defaulting to Turquoise/Coral on restart, and adds no src/config.toml key.

## Requirements

- **REQ-30 — Rendered-set color rule:** The simulation shall color exactly the rendered impulse sphere set at the current CAP-9 resolution level: visible impulse spheres in the chosen color, complementary impulse interior spheres in the paired complementary color, and each shared impulse boundary sphere in the color of the impulse that starts at that boundary when complementary display is enabled or in the chosen color as a boundary of an adjacent visible impulse when complementary display is disabled.
- **REQ-32 — Resolution-independent colors:** The simulation shall keep the chosen color, paired complementary color, jelenpont current-phase color, and shared-boundary category roles independent of CAP-9 resolution level and unchanged across resolution changes.
- **REQ-33 — Resolution change rendered colors:** WHEN the global resolution level changes, the simulation shall color the recomputed routing-eligible rendered impulse sphere set at the new resolution level immediately without changing run phase, simulation time, alternating emission phase, integer impulse boundaries, or the chosen and paired complementary colors, including while held at `t = 10` without new emission.
- **REQ-34 — Config-independent colors:** The simulation shall keep colors independent of `src/config.toml`, adding no color configuration key and depending on none of the independently validated `frame_handling`, `preview_count`, resolution, alternating-existence enabled setting, phase duration settings (only value 1 simulation time unit each is valid), or complementary-display settings.
- **REQ-37 — Held endpoint displayed colors and counts:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall render and color all `10N` positive-radius spheres in the chosen color when alternating existence is disabled, all `10N` positive-radius spheres as `5N` visible-category chosen and `5N` complementary-category paired complementary (each shared boundary once by starting-impulse color) when alternating existence and complementary display are enabled, or the `5(N+1)` positive-radius spheres of the five visible impulses in the chosen color (15 at N = 2, 30 at N = 5, 55 at N = 10, 10 at baseline N = 1) when alternating existence is enabled and complementary display is disabled.

## Invariants & Boundaries

- Binding invariants: none beyond the epic's inherited invariants.
- Must not change: Resolution changes preserve run phase, simulation time, alternating emission phase, integer impulse boundaries and all colors including the jelenpont phase color.
- Must not change: Every src/config.toml key validates independently; CAP-10 adds no color key.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-30 | Rendered-set color rule scenario at the public app seam | The simulation shall color exactly the rendered impulse sphere set at the current CAP-9 resolution level: visible impulse spheres in the chosen color, complementary impulse interior spheres in the paired complementary color, and each sha... | Automated test; native or offscreen visual check |
| REQ-32 | Resolution-independent colors scenario at the public app seam | The simulation shall keep the chosen color, paired complementary color, jelenpont current-phase color, and shared-boundary category roles independent of CAP-9 resolution level and unchanged across resolution changes. | Automated test; native or offscreen visual check |
| REQ-33 | Resolution change rendered colors scenario at the public app seam | WHEN the global resolution level changes, the simulation shall color the recomputed routing-eligible rendered impulse sphere set at the new resolution level immediately without changing run phase, simulation time, alternating emission ph... | Automated test; native or offscreen visual check |
| REQ-34 | Config-independent colors scenario at the public app seam | The simulation shall keep colors independent of `src/config.toml`, adding no color configuration key and depending on none of the independently validated `frame_handling`, `preview_count`, resolution, alternating-existence enabled settin... | Automated test; native or offscreen visual check |
| REQ-37 | Held endpoint displayed colors and counts scenario at the public app seam | WHILE the simulation is held at the `t = 10` endpoint, the simulation shall render and color all `10N` positive-radius spheres in the chosen color when alternating existence is disabled, all `10N` positive-radius spheres as `5N` visible-... | Automated test; native or offscreen visual check |

Verify: At N = 2, 5 and 10 with alternating/complementary combinations and resolution changes, verify rendered counts (5(N+1), 10N and 5N + 5N), category colors, unchanged phase/boundaries/colors and config independence.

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
- Risk: medium — At N = 2, 5 and 10 with alternating/complementary combinations and resolution changes, verify rendered counts (5(N+1), 10N and 5N + 5N), category colors, unchanged phase/boundaries/colors and config independence.
