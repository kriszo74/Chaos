---
tracker_id: ""
type: epic
status: done
title: "The viewer runs the simulation"
parent: "initiative-chaos-simulation"
covers: ["CAP-3"]
okrs: []
invariants: ["INV-4", "INV-5"]
sources: ["_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md"]
companions: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md"]
after: ["epic-point-emission"]
refined: true
risk: low
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# The viewer runs the simulation

## Description

The viewer controls a bounded simulation run using Play and Stop. Automatic completion retains the final image; Stop resets the simulation without resetting the view.

## Outcome

The viewer gets a bounded, repeatable run instead of an endless animation.

## OKRs

No target OKRs are specified.

## Requirements

- **REQ-01 — Initial simulation state:** WHEN the application starts, the simulation shall display the point without emitted spheres.
- **REQ-02 — Wait for Play:** WHEN the application starts, the simulation shall wait for the viewer to press Play.
- **REQ-03 — Play:** WHEN the viewer presses Play while the simulation is stopped, the simulation shall start a new run from its initial state.
- **REQ-04 — Play during a run:** IF the viewer presses Play during a run, THEN the simulation shall continue the current run unchanged.
- **REQ-05 — Stop:** WHEN the viewer presses Stop, the simulation shall return to its initial simulation state.
- **REQ-06 — Fixed endpoint:** WHEN the simulation reaches 10 seconds of simulation time, the simulation shall stop advancing.
- **REQ-07 — Final image:** WHEN the simulation reaches 10 seconds of simulation time, the simulation shall display the corresponding final frame.
- **REQ-08 — Skipped final frame:** IF frame dropping would skip the final frame, THEN the simulation shall display the final frame.
- **REQ-09 — Preserve view on Stop:** WHEN the viewer presses Stop, the simulation shall preserve the camera and zoom settings.
- **REQ-10 — Preserve view on restart:** WHEN the viewer starts a new run, the simulation shall preserve the camera and zoom settings.
- **REQ-11 — Camera when stopped:** WHILE the simulation is stopped, the simulation shall allow the viewer to control the camera.
- **REQ-12 — Zoom when stopped:** WHILE the simulation is stopped, the simulation shall allow the viewer to control zoom.
- **REQ-13 — Fixed light:** The simulation shall retain the existing fixed light during a run, after automatic completion, and after Stop or restart.
- **REQ-14 — Control bar:** The simulation shall display an always-visible control bar at the bottom center of the view.
- **REQ-15 — Control buttons:** The control bar shall contain only Play and Stop buttons.
- **REQ-16 — Running indicator:** WHILE the simulation runs, the control bar shall display an outline around Play.
- **REQ-17 — Stopped indicator:** WHILE the simulation is stopped, the control bar shall display an outline around Stop.

## Invariants

- **INV-4 - Fixed run length:** A started run shall stop at exactly 10 seconds of simulation time.
- **INV-5 - Viewer control:** WHILE the simulation runs in real time, the viewer shall control the camera and zoom.

## Done when

- On startup, the point is visible without emitted spheres; Play starts a run and Play during a run leaves it unchanged (`REQ-01`–`REQ-04`).
- Stop resets the simulation; camera and zoom settings survive Stop and replay and remain controllable while stopped; the existing light remains fixed (`REQ-05`, `REQ-09`–`REQ-13`).
- The run stops at 10 seconds of simulation time and displays the exact final frame, including when frame dropping would skip it; slowdown may extend wall-clock duration (`REQ-06`–`REQ-08`, `INV-4`).
- An always-visible bottom-centered bar contains only Play and Stop, with the running or stopped state outlined as specified (`REQ-14`–`REQ-17`).
- Both existing frame-handling modes remain supported; verify endpoint, controls, and view preservation with repeatable tests and a visual check.

## Boundaries

- Non-goal: the full UI shell, log viewer, settings, and a separate view-reset button. CAP-5 is parked.
- Non-goal: pausing or changing the run length.
- Non-goal: viewer control of the light; it is deferred to later work.

## References

- parent - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, section Capabilities
- brief - `_bmad-output/brief-chaos-simulation/brief-chaos-simulation.md`
- epic PRD - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md` (journeys, visual references, edge cases, and capability seams)
- visual reference - `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/toolbar-example.jpg` (Play/Stop toolbar example)

## Notes

- Decision (2026-12-24): the minimal run-control surface is an always-visible Play/Stop bar; it replaces the earlier assumption that a key trigger would suffice.
- Decision (2026-12-24): adopt the PRD's single end-to-end story after point emission, covering both run/replay and stop/explore journeys.
- Decision (2026-12-24): the updated epic PRD defers viewer light control and retains the existing fixed light, resolving the earlier conflict with the space-view deliverable.
- Decision (2026-12-24): the initiative's `INV-5` now covers camera and zoom control; viewer light control is parked, and the current light remains fixed. The PRD reflects the resolution.
- Decision (2026-12-24): the user accepted closure with the open items in `epic-run-control-retrospective.md`. The integrated drop-mode overshoot and direct Stop-after-completion tests, accessibility scope, and remaining verification and process follow-ups are deferred, not resolved. The retrospective records the supporting implementation evidence and its limits.
- Subsequent change: [Forrás-előnézet](../epic-source-preview/epic-source-preview.md) supersedes REQ-04, REQ-07, REQ-08, REQ-15–REQ-17, the final-image retention wording and the pausing non-goal; this completed epic remains a historical record.
