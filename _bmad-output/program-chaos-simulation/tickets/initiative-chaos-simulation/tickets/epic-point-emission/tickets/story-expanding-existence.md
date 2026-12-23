---
id: 2
type: story
title: "Expanding existence"
parent: epic-point-emission
covers: [REQ-05, REQ-06, REQ-07, REQ-08, REQ-09, REQ-10, REQ-11, REQ-12, REQ-13, REQ-14, REQ-15, REQ-16, REQ-17, REQ-18]
invariants: [INV-3]
context: [_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md]
after: [1, epic-space-view]
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Expanding existence

## Description

The viewer watches expanding shells emitted from the fixed point delivered by the first story, with configurable timing behavior under load.

## Requirements

- **REQ-05 — Shell color:** The simulation shall color emitted shells turquoise `#40E0D0`.
- **REQ-06 — Automatic start:** WHEN the application starts, the simulation shall begin emitting spheres.
- **REQ-07 — Emission interval:** WHILE the simulation advances, the simulation shall emit a sphere every simulated second.
- **REQ-08 — Initial sphere:** WHEN the simulation emits a sphere, the simulation shall give the sphere zero initial radius.
- **REQ-09 — Expansion rate:** At initial zoom, the simulation shall increase each sphere's projected horizontal radius by 60 pixels per simulated second.
- **REQ-10 — Zoom scaling:** WHEN the viewer changes zoom, the simulation shall scale the apparent radius of each emitted sphere with the view.
- **REQ-11 — Shell appearance:** The simulation shall display each emitted sphere as a thin shell with 20% opacity.
- **REQ-12 — Continuing expansion:** WHILE the application runs, the simulation shall continue expanding emitted spheres.
- **REQ-13 — Off-screen spheres:** WHEN an emitted sphere leaves the view, the simulation shall preserve its expansion so it can reappear.
- **REQ-14 — Frame-rate target:** The simulation shall target 60 displayed frames per second.
- **REQ-15 — Configurable frame handling:** The simulation shall read frame-handling mode from the program's `src/config.toml` at startup.
- **REQ-16 — Frame-drop default:** IF `src/config.toml` is missing or its frame-handling setting is invalid, THEN the simulation shall use frame dropping.
- **REQ-17 — Frame-drop timing:** WHILE frame dropping is selected, the simulation shall advance in real time.
- **REQ-18 — Slowdown timing:** WHILE simulation slowdown is selected, the simulation shall display every simulation frame, slowing simulation time when necessary.

## Invariants & Boundaries

- Binding invariant: `INV-3` — distance as delay.
- Preserve the fixed point and space view delivered by the prerequisites.
- Run controls and the 10-second cutoff belong to the later run-control epic.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-06–REQ-09, INV-3 | Start at initial zoom; inspect simulation times 0, 1/60, 1, 9 and 10 seconds | Initial shell radius is zero; at 1/60 its horizontal radius is 1 pixel; emissions occur at 0–10 seconds inclusive; each expands at 60 pixels per simulated second | Deterministic simulated-time and projection test |
| REQ-05, REQ-11 | Visible shell | Thin turquoise shell with 20% opacity | Render and compositing inspection |
| REQ-10, REQ-12, REQ-13 | Let a shell leave view; change zoom to bring it back | Shell continued expanding off-screen; its apparent radius scales with zoom | Simulated-time, zoom and render test |
| REQ-12 | Run beyond 10 simulated seconds | Previously emitted shells keep expanding and further emissions occur | Simulated-time test |
| REQ-14, REQ-17 | Default frame-drop mode, including insufficient render capacity | Target is 60 displayed frames per second; simulation time follows wall time despite dropped frames | Controlled timing test |
| REQ-15, REQ-18 | Select slowdown before startup; render below target capacity | Every simulation frame is displayed; simulation time takes longer than wall time | Controlled load and frame sequence test |
| REQ-15, REQ-16 | Config missing or setting invalid; restart | Application starts in frame-drop mode | Configuration fallback test |
| REQ-15 | Change mode while application is running; restart | Current run retains startup mode; next start reads the new setting | Configuration lifecycle test |

Verify: Start the application, observe recurring expanding shells, zoom out and back, and run controlled load checks in both timing modes and with missing or invalid configuration.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/epic-point-emission.md, Requirements and Invariants
- prd — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-point-emission/prd-epic-point-emission/prd-epic-point-emission.md, Journeys and flows; Rules, edge cases and failure modes

## Notes

- Risk: medium; incorrect timing or retained expansion changes the simulation's core meaning.
- When shells start automatically, run the fixed-point render checks in src/space-view-test.cpp at simulation time zero: checkFixedPoint measures the entire foreground and liveInputAndBackground compares frames across zoom.
