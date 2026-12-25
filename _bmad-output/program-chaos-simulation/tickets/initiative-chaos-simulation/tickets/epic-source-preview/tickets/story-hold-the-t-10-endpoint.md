---
id: 4
type: story
title: "Hold the t = 10 endpoint"
parent: "epic-source-preview"
covers: ["REQ-12", "REQ-13", "REQ-15", "REQ-16", "REQ-17", "REQ-22", "REQ-24", "REQ-32", "REQ-34", "REQ-35", "REQ-36", "REQ-37", "REQ-38", "REQ-41", "REQ-44", "REQ-46"]
invariants: ["INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [3, "epic-run-control"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Hold the t = 10 endpoint

## Description

Reaching `t = 10` stops the run and holds the frozen jelenpont and léthullámok at `t = 10` instead of resetting to `t = 0`, adapting the built run-movement and pause stories. The viewer inspects the held state, changes AV there, and leaves it by Stop or a new run.

## Requirements

- **REQ-12:** WHEN the viewer presses Stop while the simulation is stopped at `t = 0`, running, paused, or held at the `t = 10` endpoint, the simulation shall enter the initial simulation state at simulation time 0, with the jelenpont at the origin and no emitted léthullámok.
- **REQ-13:** WHEN the simulation reaches `t = 10` simulation time units, the simulation shall stop advancing and remain at `t = 10` with the jelenpont frozen at its `t = 10` position.
- **REQ-13:** WHEN the simulation reaches `t = 10` simulation time units, the simulation shall keep every emitted léthullám frozen at its emission center with its `t = 10` radius, including radius 10 for the léthullám emitted at `t = 0`.
- **REQ-13:** WHEN the run holds at `t = 10`, the simulation shall display the exact `t = 10` state in either frame-handling mode, including when frame dropping reaches or passes the endpoint.
- **REQ-13:** WHEN the run holds at `t = 10`, the simulation shall not reset to simulation time 0.
- **REQ-13:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall remain in the held endpoint state until Stop or a new run.
- **REQ-13:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall not advance simulation time until Stop or a new run.
- **REQ-15:** WHEN the simulation reaches and holds at `t = 10` simulation time units, the simulation shall retain the set AV.
- **REQ-16:** WHEN the viewer presses Stop or the simulation reaches and holds at `t = 10` simulation time units, the simulation shall preserve the camera and zoom settings.
- **REQ-17:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall accept a click on the jelenpont.
- **REQ-22:** WHEN the simulation reaches and holds at the automatic `t = 10` endpoint while the source-preview popup is open, the simulation shall keep the popup open at its current fixed screen position.
- **REQ-22:** WHEN the viewer activates the Stop, Pause or Resume control while the source-preview popup is open, the simulation shall close the popup as an outside click.
- **REQ-24:** WHEN the viewer starts a new run from stopped at `t = 0` or from the held `t = 10` endpoint, the simulation shall close the source-preview popup.
- **REQ-32:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall not display the miniature preview circles.
- **REQ-32:** WHEN Stop returns the simulation to the stopped state at `t = 0`, the simulation shall display the miniature preview circles using the retained AV.
- **REQ-34:** WHEN a run starts from stopped at `t = 0` or held at the `t = 10` endpoint, the simulation shall hide the preview circles immediately.
- **REQ-34:** WHILE the simulation is running, paused, or held at the `t = 10` endpoint, the simulation shall keep the preview circles hidden, including at simulation time 0 and after AV changes at held.
- **REQ-35:** WHEN the viewer changes AV while held at the `t = 10` endpoint, the simulation shall recompute the jelenpont position at `t = 10` using the new AV from simulation time 0.
- **REQ-35:** WHEN the viewer changes AV while held at the `t = 10` endpoint, the simulation shall recompute every emitted léthullám at `t = 10` using the new AV from simulation time 0.
- **REQ-36:** WHEN the simulation recomputes the held state for a new AV, the simulation shall display the recomputed `t = 10` state immediately.
- **REQ-37:** WHEN the viewer changes AV while held at the `t = 10` endpoint, the simulation shall keep simulation time at 10.
- **REQ-37:** WHEN the viewer changes AV while held at the `t = 10` endpoint, the simulation shall keep the simulation in the held endpoint state.
- **REQ-38:** WHILE the simulation is running, paused, or held at the `t = 10` endpoint, the simulation shall apply AV changes to the displayed state at the current simulation time while keeping simulation time and phase unchanged.
- **REQ-41:** WHILE the simulation is stopped, paused, or held at the `t = 10` endpoint, the Play/Pause toggle shall display the play icon.
- **REQ-44:** WHILE the simulation is held at the `t = 10` endpoint, the simulation shall allow the viewer to control the camera and zoom while simulation time stays 10.
- **REQ-46:** WHEN the viewer activates the Play/Pause toggle while the simulation is held at the `t = 10` endpoint, the simulation shall start a new run from the initial simulation state at simulation time 0 with the retained AV and view.

## Invariants & Boundaries

- Binding invariants: `INV-4` — fixed `t = 10` endpoint held until Stop or a new run; `INV-5` — viewer camera and zoom control, including at the held endpoint.
- The endpoint remains `t = 10` simulation time units; timing modes do not change geometry, and future acceleration or slowdown stays outside scope.
- Stop from every phase resets to the initial state at `t = 0`; the held endpoint does not reset by itself.
- At the held endpoint the toggle shows the play icon with accessible name "Play", is unoutlined, and Stop is outlined; activating it starts a new run from `t = 0`.
- Presets, AV persistence, multiple points, pulsation, rotation, light control, and changing the run length remain outside scope.
- Stories `4.2` and `4.3` are built historical records; this follow-up adapts their finished code and tests without rewriting their plans.

## Verification

| Case / ID | Input / condition | Expected output | Check method |
| --- | --- | --- | --- |
| REQ-13, REQ-15, REQ-16, INV-4 | Run to `t = 10` in Drop and Slowdown, including when frame dropping reaches or passes the endpoint | Run stops and holds at `t = 10`; exact `t = 10` state is displayed; source at `(AV × 10, 0, 0)`; ten emitted léthullámok frozen at their `t = 10` centers and radii with radii 10 down to 1 and the `t = 0` wave centered at the origin with radius 10; AV, camera and zoom retained; no reset to 0 | Automated clock, geometry and image tests |
| REQ-12, REQ-16, REQ-22, REQ-32 | Stop from stopped, running, paused and held; reach the automatic endpoint with the popup open and closed | Stop resets to `t = 0` with the origin, no waves, retained AV and view, closes the popup and restores the preview; the automatic hold keeps an open popup fixed and visible and the preview hidden | Automated UI and clock tests |
| REQ-13, REQ-17, REQ-22, REQ-41, REQ-44, INV-5 | At the held endpoint click the frozen source, wait, orbit and zoom | Time stays 10; the scene stays frozen at `t = 10` and reprojects with camera and zoom; the popup opens near the frozen source or stays fixed; the toggle shows the play icon with accessible name "Play", unoutlined, and Stop outlined | Automated UI, image and accessible-name tests |
| REQ-35, REQ-36, REQ-37, REQ-38 | Change AV with the slider and Enter while held, including rapid changes, with the popup open and closed | Source and every emitted wave recompute from `t = 0` at unchanged `t = 10`; display updates immediately; time stays 10, phase stays held and the timer stays stopped; preview stays hidden; popup stays fixed | Automated geometry and UI tests |
| REQ-24, REQ-34, REQ-46 | Activate the toggle at the held endpoint with the popup open | New run starts from `t = 0` with retained AV and view; popup closes; preview hides immediately; source begins moving along +x; toggle becomes pause and outlined with accessible name "Pause" | Automated UI and clock tests |
| REQ-13, INV-4 | Wait and repaint while held in both timing modes | No timer event, paint or repaint advances simulation time or changes the held scene until Stop or a new run | Automated clock and UI tests |

Verify: run to `t = 10` in both timing modes; verify the frozen held state, camera and zoom, AV recalculation at unchanged `t = 10`, Stop reset and a new run from the held endpoint.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-source-preview/epic-source-preview.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`, State model; Source-preview popup; Control bar; State transitions; Edge cases and failure modes
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`, AD-1, AD-3, AD-4, AD-5 and AD-6

## Notes

- Risk: medium — a wrong held state can skip the endpoint state, freeze the wrong state, advance time, or close/reset the popup and view.
- Scope source: final source-preview PRD v1.2 (REQ-13 held endpoint; OQ-3 and OQ-4 resolved 2026-12-25), UX v1.1.1 and accepted architecture v1.1.1.
- The follow-up changes finished code from stories `4.2` and `4.3`; their built result plans stay unchanged.
