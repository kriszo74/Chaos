---
id: 2
type: story
title: "Set global resolution from the right-click popup"
parent: "epic-resolution-increase"
covers: ["REQ-35", "REQ-36", "REQ-37", "REQ-38", "REQ-39", "REQ-40", "REQ-41", "REQ-42", "REQ-43", "REQ-47"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [1, "epic-colors"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Set global resolution from the right-click popup

## Description

Right-clicking in the space view opens a new resolution popup that controls one global resolution for all sources across offered levels 2, 5 and 10, showing the current effective level including baseline 1 without allowing baseline selection. Selecting a level applies immediately and recomputes the current state at unchanged simulation time, run phase, alternating emission phase and colors.

## Requirements

- **REQ-35 — Resolution popup opens on right click:** WHEN the viewer right-clicks in the space view in any phase, the simulation shall open a new resolution popup without changing camera orientation or simulation state.
- **REQ-36 — Global for all sources:** The resolution popup shall control one global resolution applicable to all sources, not per-source resolution.
- **REQ-37 — Popup levels and current level:** The resolution popup shall present the offered levels 2, 5 and 10 and display the current effective resolution level, including baseline level 1 when it is the fallback; baseline level 1 is not selectable.
- **REQ-38 — Immediate resolution application:** WHEN the viewer selects an offered resolution level in the resolution popup, the simulation shall apply the new global resolution immediately and recompute the jelenpont and the full emitted shell set from t = 0 at the current simulation time with the new resolution's N+1-sphere impulse representation, counting shared boundaries once, displaying the routing-eligible subset immediately.
- **REQ-39 — Resolution change preserves phases and boundaries:** WHEN the global resolution changes, the simulation shall keep simulation time, run phase, alternating emission phase and integer impulse boundaries unchanged with no reset; apply the same CAP-8 alternating schedule, impulse assignment and routing at the new resolution's N+1-sphere representation; keep CAP-10 colors and the jelenpont's current phase color unchanged; and preserve state as follows: at stopped t = 0 no emitted spheres appear and the preview stays unchanged; while running time continues from the same value and the preview stays hidden; while paused the simulation stays paused and the preview stays hidden; and while held at t = 10 it stays held at t = 10 with the full emitted set of 10N positive-radius spheres retained and frozen counting shared boundaries once, no new emission, the routing-eligible displayed set updated to the new N counts, and the preview hidden.
- **REQ-40 — Session retention:** The selected resolution level shall persist as session state across Stop, pause, the held endpoint and new runs until the viewer selects another offered level or the application restarts.
- **REQ-41 — Next start reads config:** The next application start shall read the resolution setting from `src/config.toml` again, and runtime resolution changes shall not alter that file.
- **REQ-42 — Popup independence:** The resolution popup shall remain separate from the forrás-előnézet popup without changing AV, simulation time, run phase, alternating emission phase, CAP-10 colors, preview circles, camera, zoom or the source-preview popup state when opened, closed or used.
- **REQ-43 — Resolution popup dismissal:** The viewer shall be able to dismiss the resolution popup without changing the global resolution.
- **REQ-47 — Color independence from resolution:** The simulation shall keep all jelenpont and visible, complementary and shared-boundary impulse sphere colors governed only by the CAP-10 color rules, independent of resolution level and resolution changes, preserving the chosen and paired complementary colors and the jelenpont's current phase color across a resolution change.

## Invariants & Boundaries

- Binding invariants: none beyond the epic's inherited invariants.
- Must not change: Existing source-preview popup open/close/placement/AV behavior and its independent coexistence with the new resolution popup.
- Must not change: Run phase, alternating emission phase, impulse boundaries and CAP-10 colors including jelenpont phase color.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-35 | Resolution popup opens on right click scenario at the public app seam | WHEN the viewer right-clicks in the space view in any phase, the simulation shall open a new resolution popup without changing camera orientation or simulation state. | Automated test; native or offscreen visual check |
| REQ-36 | Global for all sources scenario at the public app seam | The resolution popup shall control one global resolution applicable to all sources, not per-source resolution. | Automated test; native or offscreen visual check |
| REQ-37 | Popup levels and current level scenario at the public app seam | The resolution popup shall present the offered levels 2, 5 and 10 and display the current effective resolution level, including baseline level 1 when it is the fallback; baseline level 1 is not selectable. | Automated test; native or offscreen visual check |
| REQ-38 | Immediate resolution application scenario at the public app seam | WHEN the viewer selects an offered resolution level in the resolution popup, the simulation shall apply the new global resolution immediately and recompute the jelenpont and the full emitted shell set from t = 0 at the current simulation... | Automated test; native or offscreen visual check |
| REQ-39 | Resolution change preserves phases and boundaries scenario at the public app seam | WHEN the global resolution changes, the simulation shall keep simulation time, run phase, alternating emission phase and integer impulse boundaries unchanged with no reset; apply the same CAP-8 alternating schedule, impulse assignment an... | Automated test; native or offscreen visual check |
| REQ-40 | Session retention scenario at the public app seam | The selected resolution level shall persist as session state across Stop, pause, the held endpoint and new runs until the viewer selects another offered level or the application restarts. | Automated test; native or offscreen visual check |
| REQ-41 | Next start reads config scenario at the public app seam | The next application start shall read the resolution setting from `src/config.toml` again, and runtime resolution changes shall not alter that file. | Automated test; native or offscreen visual check |
| REQ-42 | Popup independence scenario at the public app seam | The resolution popup shall remain separate from the forrás-előnézet popup without changing AV, simulation time, run phase, alternating emission phase, CAP-10 colors, preview circles, camera, zoom or the source-preview popup state when op... | Automated test; native or offscreen visual check |
| REQ-43 | Resolution popup dismissal scenario at the public app seam | The viewer shall be able to dismiss the resolution popup without changing the global resolution. | Automated test; native or offscreen visual check |
| REQ-47 | Color independence from resolution scenario at the public app seam | The simulation shall keep all jelenpont and visible, complementary and shared-boundary impulse sphere colors governed only by the CAP-10 color rules, independent of resolution level and resolution changes, preserving the chosen and paire... | Automated test; native or offscreen visual check |

Verify: Right-click in every phase, verify popup layout/accessibility, selection of 2/5/10, baseline 1 readout, immediate recomputation with preserved state/colors, and dismissal independence from the source-preview popup.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-resolution-increase/epic-resolution-increase.md`, Requirements
- prd — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/prd-epic-resolution-increase/prd-epic-resolution-increase.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`

## Notes

- Scope source: final Resolution increase epic PRD v1.3.0, aligned UX companions and accepted architecture v1.3.0, adopted by the 2026-12-25 fresh replan.
- Risk: medium — Right-click in every phase, verify popup layout/accessibility, selection of 2/5/10, baseline 1 readout, immediate recomputation with preserved state/colors, and dismissal independence from the source-preview popup.
