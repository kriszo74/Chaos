---
id: 3
type: story
title: "Denser impulse spheres through pause, AV changes, the held endpoint, alternating existence and load"
parent: "epic-resolution-increase"
covers: ["REQ-23", "REQ-24", "REQ-25", "REQ-26", "REQ-27", "REQ-28", "REQ-29", "REQ-30", "REQ-31", "REQ-32", "REQ-33", "REQ-34", "REQ-44", "REQ-45", "REQ-46", "REQ-51"]
invariants: ["INV-3", "INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [2, "epic-colors"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Denser impulse spheres through pause, AV changes, the held endpoint, alternating existence and load

## Description

At the configured resolution the simulation preserves pause, AV recalculation, the held t = 10 endpoint, Stop/new runs, both frame-handling modes and the 60 fps target while retaining and recomputing the full emitted impulse sphere set. Displayed counts and colors follow CAP-8/CAP-10 rules across alternating existence and resolution changes with no automatic density reduction.

## Requirements

- **REQ-23 — AV recalculation:** WHEN the viewer applies an AV change in any phase, the simulation shall recompute the jelenpont and the full emitted shell set with the N+1-sphere impulse representation at the current global resolution, counting shared boundaries once, from t = 0 at the unchanged simulation time, run phase and alternating emission phase, and display the routing-eligible subset immediately.
- **REQ-24 — Pause freezes dense field:** WHILE paused at resolution level N, the simulation shall freeze simulation time, the current alternating emission phase, the jelenpont and the full emitted shell set, allow camera and zoom control, and resume from the frozen time and alternating emission phase.
- **REQ-25 — Held endpoint:** WHEN the simulation reaches t = 10 at the current global resolution level N, the simulation shall stop and hold at t = 10 with the jelenpont and the full emitted set of 10N positive-radius spheres retained and frozen at their t = 10 centers and radii, counting shared boundaries once, without resetting to t = 0.
- **REQ-26 — Held AV change:** WHILE held at t = 10, WHEN the viewer applies a valid AV change, the simulation shall recompute the jelenpont and the full emitted set of 10N spheres with the N+1-sphere impulse representation at unchanged t = 10 with unchanged radii, counting shared boundaries once, keep the held state, frozen time, alternating emission phase and CAP-10 colors unchanged, display the routing-eligible subset, and keep the preview hidden.
- **REQ-27 — Preview visibility unchanged:** The simulation shall preserve existing preview visibility at every resolution level: visible only while stopped at t = 0, and hidden while running, paused or held.
- **REQ-28 — Stop reset:** WHEN the viewer presses Stop in any phase at the current resolution level N, the simulation shall return to t = 0 with the jelenpont at the origin and clear the full emitted impulse sphere set across the visible and imperceptible spaces, retaining AV, the current session resolution, CAP-10 colors and camera and zoom settings, and restoring the preview with the retained AV.
- **REQ-29 — New run:** WHEN the viewer starts a new run from stopped or held at the current resolution level N, the simulation shall start from t = 0 at the same resolution level with the same N+1-sphere impulse representation, retaining AV, view settings and CAP-10 colors.
- **REQ-30 — Frame-rate target:** The simulation shall continue targeting 60 displayed frames per second at every resolution level, including baseline level 1 and offered levels 2, 5 and 10.
- **REQ-31 — Timing modes:** The simulation shall apply the existing frame-handling drop and slowdown modes unchanged at every resolution level without changing the alternating schedule or resolution cadence: drop maintains real-time advance by skipping late frames, and slowdown displays every simulation frame even when elapsed real time exceeds 10 seconds.
- **REQ-32 — Exact endpoint under timing modes:** Reaching t = 10 at any resolution level shall display and hold the exact t = 10 state in both timing modes with the full emitted set of 10N positive-radius spheres retained counting shared boundaries once and the displayed impulse sphere set following the CAP-8 boundary rules and the displayed counts in REQ-46/REQ-51, including when frame dropping would skip the final frame or slowdown extends elapsed real time.
- **REQ-33 — No automatic density change:** The simulation shall not automatically lower the effective resolution level, drop shells or alter shell density based on rendering load; resolution changes only through startup configuration or an explicit viewer selection.
- **REQ-34 — Run lifecycle and source popup unchanged:** The simulation shall preserve the existing stopped, running, paused and held transitions, control-bar icon and outline behavior, and source-preview popup lifetime at every resolution level.
- **REQ-44 — Cadence and representation preserved under alternating existence:** WHILE alternating existence (CAP-8) is enabled, the simulation shall keep the resolution cadence of N spheres per simulation time unit and the N-part subdivision with N+1 spheres per thickness-1 impulse at `a + j/N` unchanged, leaving the alternating schedule, visible-complementary impulse assignment, routing and display boundary rules to CAP-8.
- **REQ-45 — Full emitted set retained and recomputed:** The simulation shall retain the full emitted impulse sphere set at the current resolution level across the visible and imperceptible spaces, counting each shared impulse boundary once, and recompute it with the current N+1-sphere representation on AV and resolution changes, including while held at t = 10 without emitting new output.
- **REQ-46 — Displayed shell set under alternating existence:** At every simulation time at resolution level N, the simulation shall display the CAP-8 routing-eligible impulse spheres: all 10N emitted spheres, counting shared boundaries once, when alternating existence is disabled or complementary display is enabled, and all N+1 spheres of each visible thickness-1 impulse — outer boundary, interior spheres and inner boundary — when alternating existence is enabled and complementary display is disabled, omitting complementary impulse interior spheres and rendering each shared boundary sphere as a boundary of its adjacent visible impulse.
- **REQ-51 — Displayed impulse counts at the held endpoint:** At the held t = 10 endpoint at resolution level N, the simulation shall display 5(N+1) positive-radius spheres when alternating existence is enabled and complementary display is disabled (15 at N = 2, 30 at N = 5, 55 at N = 10; 10 at baseline fallback N = 1), and all 10N positive-radius spheres when alternating existence is disabled or complementary display is enabled (20, 50 and 100 at offered levels; 10 at baseline fallback), composed of 5N visible-category and 5N complementary-category spheres when complementary display is enabled (N = 2: 10 and 10).

## Invariants & Boundaries

- Binding invariants: `INV-3` (Distance as delay), `INV-4` (Fixed run length), `INV-5` (Viewer control).
- Must not change: Every src/config.toml key validates independently; recorded runtime selection stays session-only and never writes the config file.
- Must not change: Alternating schedule/routing and impulse boundaries (CAP-8) and color rules (CAP-10) are preserved across resolution changes.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-23 | AV recalculation scenario at the public app seam | WHEN the viewer applies an AV change in any phase, the simulation shall recompute the jelenpont and the full emitted shell set with the N+1-sphere impulse representation at the current global resolution, counting shared boundaries once, ... | Automated test; native or offscreen visual check |
| REQ-24 | Pause freezes dense field scenario at the public app seam | WHILE paused at resolution level N, the simulation shall freeze simulation time, the current alternating emission phase, the jelenpont and the full emitted shell set, allow camera and zoom control, and resume from the frozen time and alt... | Automated test; native or offscreen visual check |
| REQ-25 | Held endpoint scenario at the public app seam | WHEN the simulation reaches t = 10 at the current global resolution level N, the simulation shall stop and hold at t = 10 with the jelenpont and the full emitted set of 10N positive-radius spheres retained and frozen at their t = 10 cent... | Automated test; native or offscreen visual check |
| REQ-26 | Held AV change scenario at the public app seam | WHILE held at t = 10, WHEN the viewer applies a valid AV change, the simulation shall recompute the jelenpont and the full emitted set of 10N spheres with the N+1-sphere impulse representation at unchanged t = 10 with unchanged radii, co... | Automated test; native or offscreen visual check |
| REQ-27 | Preview visibility unchanged scenario at the public app seam | The simulation shall preserve existing preview visibility at every resolution level: visible only while stopped at t = 0, and hidden while running, paused or held. | Automated test; native or offscreen visual check |
| REQ-28 | Stop reset scenario at the public app seam | WHEN the viewer presses Stop in any phase at the current resolution level N, the simulation shall return to t = 0 with the jelenpont at the origin and clear the full emitted impulse sphere set across the visible and imperceptible spaces,... | Automated test; native or offscreen visual check |
| REQ-29 | New run scenario at the public app seam | WHEN the viewer starts a new run from stopped or held at the current resolution level N, the simulation shall start from t = 0 at the same resolution level with the same N+1-sphere impulse representation, retaining AV, view settings and ... | Automated test; native or offscreen visual check |
| REQ-30 | Frame-rate target scenario at the public app seam | The simulation shall continue targeting 60 displayed frames per second at every resolution level, including baseline level 1 and offered levels 2, 5 and 10. | Automated test; native or offscreen visual check |
| REQ-31 | Timing modes scenario at the public app seam | The simulation shall apply the existing frame-handling drop and slowdown modes unchanged at every resolution level without changing the alternating schedule or resolution cadence: drop maintains real-time advance by skipping late frames,... | Automated test; native or offscreen visual check |
| REQ-32 | Exact endpoint under timing modes scenario at the public app seam | Reaching t = 10 at any resolution level shall display and hold the exact t = 10 state in both timing modes with the full emitted set of 10N positive-radius spheres retained counting shared boundaries once and the displayed impulse sphere... | Automated test; native or offscreen visual check |
| REQ-33 | No automatic density change scenario at the public app seam | The simulation shall not automatically lower the effective resolution level, drop shells or alter shell density based on rendering load; resolution changes only through startup configuration or an explicit viewer selection. | Automated test; native or offscreen visual check |
| REQ-34 | Run lifecycle and source popup unchanged scenario at the public app seam | The simulation shall preserve the existing stopped, running, paused and held transitions, control-bar icon and outline behavior, and source-preview popup lifetime at every resolution level. | Automated test; native or offscreen visual check |
| REQ-44 | Cadence and representation preserved under alternating existence scenario at the public app seam | WHILE alternating existence (CAP-8) is enabled, the simulation shall keep the resolution cadence of N spheres per simulation time unit and the N-part subdivision with N+1 spheres per thickness-1 impulse at `a + j/N` unchanged, leaving th... | Automated test; native or offscreen visual check |
| REQ-45 | Full emitted set retained and recomputed scenario at the public app seam | The simulation shall retain the full emitted impulse sphere set at the current resolution level across the visible and imperceptible spaces, counting each shared impulse boundary once, and recompute it with the current N+1-sphere represe... | Automated test; native or offscreen visual check |
| REQ-46 | Displayed shell set under alternating existence scenario at the public app seam | At every simulation time at resolution level N, the simulation shall display the CAP-8 routing-eligible impulse spheres: all 10N emitted spheres, counting shared boundaries once, when alternating existence is disabled or complementary di... | Automated test; native or offscreen visual check |
| REQ-51 | Displayed impulse counts at the held endpoint scenario at the public app seam | At the held t = 10 endpoint at resolution level N, the simulation shall display 5(N+1) positive-radius spheres when alternating existence is enabled and complementary display is disabled (15 at N = 2, 30 at N = 5, 55 at N = 10; 10 at bas... | Automated test; native or offscreen visual check |

Verify: Exercise pause, AV changes, held t = 10, Stop/new runs, alternating/complementary display combinations and both timing modes at each offered level; verify counts (5(N+1) vs 10N), preserved phases/colors and no automatic density change.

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
- Risk: medium — Exercise pause, AV changes, held t = 10, Stop/new runs, alternating/complementary display combinations and both timing modes at each offered level; verify counts (5(N+1) vs 10N), preserved phases/colors and no automatic density change.
