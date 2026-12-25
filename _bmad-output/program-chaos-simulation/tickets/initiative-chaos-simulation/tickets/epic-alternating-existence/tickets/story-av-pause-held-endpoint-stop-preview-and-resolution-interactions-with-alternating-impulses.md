---
id: 2
type: story
title: "AV, pause, held endpoint, Stop, preview and resolution interactions with alternating impulses"
parent: "epic-alternating-existence"
covers: ["REQ-23", "REQ-24", "REQ-25", "REQ-26", "REQ-27", "REQ-28", "REQ-29", "REQ-30", "REQ-31", "REQ-32", "REQ-33", "REQ-34", "REQ-35", "REQ-36", "REQ-40", "REQ-41", "REQ-42", "REQ-43", "REQ-44"]
invariants: ["INV-2", "INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [1, "epic-resolution-increase"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# AV, pause, held endpoint, Stop, preview and resolution interactions with alternating impulses

## Description

AV changes, pause/resume, the held t = 10 endpoint, Stop and new runs recompute or freeze the full emitted impulse sphere set at the current resolution while keeping the alternating schedule, phase and displayed routing-eligible subset intact. Resolution changes preserve run phase, simulation time, alternating emission phase and integer boundaries, and the source preview remains unchanged.

## Requirements

- **REQ-23 — AV recalculation in alternating mode:** WHEN the viewer changes AV while alternating existence is enabled, the simulation shall recompute the jelenpont position and the full emitted shell set at the current resolution level, including every visible and complementary impulse sphere with each shared boundary once, at the unchanged simulation time using the new AV from simulation time 0 and the same alternating schedule.
- **REQ-24 — Immediate recalculation display:** WHEN the simulation recomputes the alternating state for a new AV, the simulation shall display the recomputed routing-eligible state immediately.
- **REQ-25 — Unchanged time and phase on AV change:** WHEN the viewer changes AV while alternating existence is enabled, the simulation shall keep the current simulation time, run phase and alternating emission phase unchanged.
- **REQ-26 — Pause freezes alternating schedule:** WHILE the simulation is paused, the simulation shall keep the simulation time and the current alternating phase frozen.
- **REQ-27 — Resume continues alternating schedule:** WHEN the viewer resumes from pause, the simulation shall continue the alternating schedule from the frozen simulation time and phase.
- **REQ-28 — Held endpoint:** WHEN the simulation reaches `t = 10` simulation time units, the simulation shall stop at `t = 10` and hold the jelenpont and every rendered léthullám sphere frozen at their `t = 10` positions, centers, and radii.
- **REQ-29 — No emission while held:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall emit no new léthullám spheres, including after AV or resolution changes.
- **REQ-30 — Held AV recalculation:** WHEN the viewer changes AV while held at the `t = 10` endpoint with alternating existence enabled, the simulation shall recompute the jelenpont position and the full emitted shell set at the current resolution level at unchanged `t = 10` using the new AV and the same alternating schedule without resuming simulation time.
- **REQ-31 — Held new run:** WHEN the viewer activates the Play/Pause toggle while held at the `t = 10` endpoint with alternating existence enabled, the simulation shall start a new run at simulation time 0 with the retained AV and view and restart the alternating schedule with a visible impulse at simulation time 0.
- **REQ-32 — Stop resets alternating schedule:** WHEN the viewer presses Stop in any phase, the simulation shall reset the alternating schedule to simulation time 0 starting with a visible impulse.
- **REQ-33 — Stop clears emitted shells:** WHEN the viewer presses Stop, the simulation shall clear the full emitted shell set across the visible and imperceptible impulse spaces.
- **REQ-34 — Preview unchanged by alternation:** WHILE the simulation is stopped in the initial state at simulation time 0 and alternating existence is enabled, the simulation shall draw the existing source preview of the configured number of circles as the continuous wave-family form for the current AV, independent of visible and complementary impulses and the resolution level.
- **REQ-35 — Preview AV update unchanged:** WHEN the viewer applies an AV while stopped in the initial state at simulation time 0 and alternating existence is enabled, the simulation shall update the source preview immediately for the new AV as the continuous wave-family form of the configured number of circles, independent of visible and complementary impulses and the resolution level.
- **REQ-36 — Preview excludes complementary spheres:** WHILE alternating existence is enabled, the simulation shall exclude complementary impulse spheres from the source preview regardless of the complementary-display setting.
- **REQ-40 — Full display count:** WHILE alternating existence is disabled or complementary display is enabled, the simulation shall render all 10N positive-radius emitted shells at the held `t = 10` endpoint at resolution level N, counting each shared impulse boundary once.
- **REQ-41 — Visible-impulse display count:** WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render all N+1 spheres of each visible impulse at the held `t = 10` endpoint, totaling 5(N+1) positive-radius shells for the five visible impulses of the fixed 1/1 schedule: 15 at N = 2, 30 at N = 5 and 55 at N = 10 (10 at baseline fallback N = 1).
- **REQ-42 — Full emitted set retained:** The simulation shall retain the full emitted shell set at the current resolution level across the visible and imperceptible impulse spaces, counting each shared impulse boundary once, through AV recalculation, resolution changes, pause, and the held `t = 10` endpoint.
- **REQ-43 — Resolution change preserves alternating state:** WHEN the viewer selects a resolution level in the CAP-9 resolution popup while alternating existence is enabled, the simulation shall keep the current run phase, simulation time, impulse boundaries and alternating emission phase unchanged and apply the same alternating schedule and routing at the new resolution level.
- **REQ-44 — Resolution change recomputes displayed state:** WHEN the global resolution level changes while alternating existence is enabled, the simulation shall recompute the full emitted shell set with the new N+1-sphere impulse representation from simulation time 0 at the unchanged simulation time and display the routing-eligible subset immediately, including while held at the `t = 10` endpoint without emitting new shells.

## Invariants & Boundaries

- Binding invariants: `INV-2` (Moving first point), `INV-4` (Fixed run length), `INV-5` (Viewer control).
- Must not change: The full emitted positive-radius set remains 10N at t = 10 counting shared boundaries once, including while held after AV or resolution changes.
- Must not change: Existing source-preview popup, control-bar, pause, held-endpoint and Stop/new-run behavior remains unchanged.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-23 | AV recalculation in alternating mode scenario at the public app seam | WHEN the viewer changes AV while alternating existence is enabled, the simulation shall recompute the jelenpont position and the full emitted shell set at the current resolution level, including every visible and complementary impulse sp... | Automated test; native or offscreen visual check |
| REQ-24 | Immediate recalculation display scenario at the public app seam | WHEN the simulation recomputes the alternating state for a new AV, the simulation shall display the recomputed routing-eligible state immediately. | Automated test; native or offscreen visual check |
| REQ-25 | Unchanged time and phase on AV change scenario at the public app seam | WHEN the viewer changes AV while alternating existence is enabled, the simulation shall keep the current simulation time, run phase and alternating emission phase unchanged. | Automated test; native or offscreen visual check |
| REQ-26 | Pause freezes alternating schedule scenario at the public app seam | WHILE the simulation is paused, the simulation shall keep the simulation time and the current alternating phase frozen. | Automated test; native or offscreen visual check |
| REQ-27 | Resume continues alternating schedule scenario at the public app seam | WHEN the viewer resumes from pause, the simulation shall continue the alternating schedule from the frozen simulation time and phase. | Automated test; native or offscreen visual check |
| REQ-28 | Held endpoint scenario at the public app seam | WHEN the simulation reaches `t = 10` simulation time units, the simulation shall stop at `t = 10` and hold the jelenpont and every rendered léthullám sphere frozen at their `t = 10` positions, centers, and radii. | Automated test; native or offscreen visual check |
| REQ-29 | No emission while held scenario at the public app seam | WHILE the simulation is held at the `t = 10` endpoint, the simulation shall emit no new léthullám spheres, including after AV or resolution changes. | Automated test; native or offscreen visual check |
| REQ-30 | Held AV recalculation scenario at the public app seam | WHEN the viewer changes AV while held at the `t = 10` endpoint with alternating existence enabled, the simulation shall recompute the jelenpont position and the full emitted shell set at the current resolution level at unchanged `t = 10`... | Automated test; native or offscreen visual check |
| REQ-31 | Held new run scenario at the public app seam | WHEN the viewer activates the Play/Pause toggle while held at the `t = 10` endpoint with alternating existence enabled, the simulation shall start a new run at simulation time 0 with the retained AV and view and restart the alternating s... | Automated test; native or offscreen visual check |
| REQ-32 | Stop resets alternating schedule scenario at the public app seam | WHEN the viewer presses Stop in any phase, the simulation shall reset the alternating schedule to simulation time 0 starting with a visible impulse. | Automated test; native or offscreen visual check |
| REQ-33 | Stop clears emitted shells scenario at the public app seam | WHEN the viewer presses Stop, the simulation shall clear the full emitted shell set across the visible and imperceptible impulse spaces. | Automated test; native or offscreen visual check |
| REQ-34 | Preview unchanged by alternation scenario at the public app seam | WHILE the simulation is stopped in the initial state at simulation time 0 and alternating existence is enabled, the simulation shall draw the existing source preview of the configured number of circles as the continuous wave-family form ... | Automated test; native or offscreen visual check |
| REQ-35 | Preview AV update unchanged scenario at the public app seam | WHEN the viewer applies an AV while stopped in the initial state at simulation time 0 and alternating existence is enabled, the simulation shall update the source preview immediately for the new AV as the continuous wave-family form of t... | Automated test; native or offscreen visual check |
| REQ-36 | Preview excludes complementary spheres scenario at the public app seam | WHILE alternating existence is enabled, the simulation shall exclude complementary impulse spheres from the source preview regardless of the complementary-display setting. | Automated test; native or offscreen visual check |
| REQ-40 | Full display count scenario at the public app seam | WHILE alternating existence is disabled or complementary display is enabled, the simulation shall render all 10N positive-radius emitted shells at the held `t = 10` endpoint at resolution level N, counting each shared impulse boundary once. | Automated test; native or offscreen visual check |
| REQ-41 | Visible-impulse display count scenario at the public app seam | WHILE alternating existence is enabled and complementary display is disabled, the simulation shall render all N+1 spheres of each visible impulse at the held `t = 10` endpoint, totaling 5(N+1) positive-radius shells for the five visible ... | Automated test; native or offscreen visual check |
| REQ-42 | Full emitted set retained scenario at the public app seam | The simulation shall retain the full emitted shell set at the current resolution level across the visible and imperceptible impulse spaces, counting each shared impulse boundary once, through AV recalculation, resolution changes, pause, ... | Automated test; native or offscreen visual check |
| REQ-43 | Resolution change preserves alternating state scenario at the public app seam | WHEN the viewer selects a resolution level in the CAP-9 resolution popup while alternating existence is enabled, the simulation shall keep the current run phase, simulation time, impulse boundaries and alternating emission phase unchange... | Automated test; native or offscreen visual check |
| REQ-44 | Resolution change recomputes displayed state scenario at the public app seam | WHEN the global resolution level changes while alternating existence is enabled, the simulation shall recompute the full emitted shell set with the new N+1-sphere impulse representation from simulation time 0 at the unchanged simulation ... | Automated test; native or offscreen visual check |

Verify: Exercise AV recalculation while stopped/running/paused/held, pause/resume, Stop/new runs, held endpoint counts (5(N+1) vs 10N), and resolution changes; verify preserved phase/time/boundaries and preview exclusion of complementary waves.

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
- Risk: medium — Exercise AV recalculation while stopped/running/paused/held, pause/resume, Stop/new runs, held endpoint counts (5(N+1) vs 10N), and resolution changes; verify preserved phase/time/boundaries and preview exclusion of complementary waves.
