---
id: 1
type: story
title: "The viewer runs the simulation"
parent: epic-run-control
covers: [REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, REQ-10, REQ-11, REQ-12, REQ-13, REQ-14, REQ-15, REQ-16, REQ-17]
invariants: [INV-4, INV-5]
context: [_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/toolbar-example.jpg]
after: [epic-point-emission]
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# The viewer runs the simulation

## Description

The viewer runs, stops, and replays the point-emission simulation through the Play/Stop bar while retaining view settings.

## Requirements

- **REQ-01:** WHEN the application starts, the simulation shall display the point without emitted spheres.
- **REQ-02:** WHEN the application starts, the simulation shall wait for the viewer to press Play.
- **REQ-03:** WHEN the viewer presses Play while the simulation is stopped, the simulation shall start a new run from its initial state.
- **REQ-04:** IF the viewer presses Play during a run, THEN the simulation shall continue the current run unchanged.
- **REQ-05:** WHEN the viewer presses Stop, the simulation shall return to its initial simulation state.
- **REQ-06:** WHEN the simulation reaches 10 seconds of simulation time, the simulation shall stop advancing.
- **REQ-07:** WHEN the simulation reaches 10 seconds of simulation time, the simulation shall display the corresponding final frame.
- **REQ-08:** IF frame dropping would skip the final frame, THEN the simulation shall display the final frame.
- **REQ-09:** WHEN the viewer presses Stop, the simulation shall preserve the camera and zoom settings.
- **REQ-10:** WHEN the viewer starts a new run, the simulation shall preserve the camera and zoom settings.
- **REQ-11:** WHILE the simulation is stopped, the simulation shall allow the viewer to control the camera.
- **REQ-12:** WHILE the simulation is stopped, the simulation shall allow the viewer to control zoom.
- **REQ-13:** The simulation shall retain the existing fixed light during a run, after automatic completion, and after Stop or restart.
- **REQ-14:** The simulation shall display an always-visible control bar at the bottom center of the view.
- **REQ-15:** The control bar shall contain only Play and Stop buttons.
- **REQ-16:** WHILE the simulation runs, the control bar shall display an outline around Play.
- **REQ-17:** WHILE the simulation is stopped, the control bar shall display an outline around Stop.

## Invariants & Boundaries

- Binding invariant: `INV-4` — fixed run length in simulation time.
- Binding invariant: `INV-5` — camera and zoom control while running.
- Preserve point-emission appearance and propagation, both frame-handling modes, and existing view controls.
- Exclude light control, pause, run-length changes, settings, log viewer, and a separate view-reset button.

## Verification

| Case / ID | Input / condition | Expected observable output | Check method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-14, REQ-15, REQ-17 | Start the application without pressing Play | Point without spheres; stopped; bottom-centered bar with only Play and Stop; Stop has a white outline without a filled selection background | Visual check |
| REQ-03, REQ-04, REQ-16 | Press Play, then press Play again during the run | New run starts; second press leaves it unchanged; Play has a white outline without a filled selection background | Repeatable test and visual check |
| REQ-06–REQ-08, REQ-17, INV-4 | Reach or overshoot 10 simulation seconds in each frame-handling mode; wait without pressing Play or Stop | Simulation stops at 10 seconds and retains the exact final frame; Stop outlined | Repeatable endpoint, frame-drop, and retention tests; visual check |
| INV-4 | Run in slowdown mode | Endpoint remains 10 simulation seconds even if wall-clock duration exceeds 10 seconds | Repeatable timing test |
| REQ-05, REQ-09–REQ-12 | Change camera and zoom; Stop during or after a run; adjust view and replay | Initial simulation state after Stop; camera and zoom retained across Stop and replay; both controls work while stopped | Repeatable tests and visual check |
| INV-5 | Move the camera and adjust zoom while the simulation runs | Camera and zoom respond in real time | Repeatable test and visual check |
| REQ-13 | Observe the light during a run, after automatic completion, after Stop, and after restart | Existing light remains fixed throughout | Repeatable test and visual check |

Verify: Start the application, complete a run, replay, and stop early; check both frame-handling modes, endpoint, indicators, and view preservation.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/epic-run-control.md
- prd — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/prd-epic-run-control/prd-epic-run-control.md, sections Journeys and flows, Rules, edge cases and failure modes, and Seams
- visual reference — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-run-control/toolbar-example.jpg, Play/Stop toolbar example

## Notes

- Risk: medium — a timing or state error can make the displayed simulation misleading.
- Decision (2026-12-24): the initiative's `INV-5` now covers camera and zoom control; viewer light control is parked, and the current light remains fixed. The PRD reflects the resolution.
