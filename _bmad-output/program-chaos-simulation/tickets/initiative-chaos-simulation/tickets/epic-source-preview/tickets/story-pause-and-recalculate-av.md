---
id: 3
type: story
title: "Pause and recalculate AV"
parent: "epic-source-preview"
covers: ["REQ-18", "REQ-35", "REQ-36", "REQ-37", "REQ-38", "REQ-39", "REQ-40", "REQ-41", "REQ-42", "REQ-43", "REQ-44", "REQ-45", "REQ-46"]
invariants: ["INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [2, "epic-run-control"]
refined: false
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Pause and recalculate AV

## Description

The viewer pauses a run, explores the frozen state, and resumes it. Changing AV while running or paused recalculates the entire displayed history at unchanged simulation time.

## Requirements

- **REQ-18:** WHILE running or paused, the simulation shall accept a click on the jelenpont.
- **REQ-35:** WHEN AV changes, the simulation shall recompute the jelenpont position at the current simulation time using the new AV from t = 0.
- **REQ-35:** WHEN AV changes, the simulation shall recompute each emitted léthullám at the current simulation time using the new AV from t = 0.
- **REQ-36:** WHEN AV recalculation completes, the simulation shall display the recalculated state immediately.
- **REQ-37:** WHEN AV changes, the simulation shall retain the current simulation time.
- **REQ-38:** WHILE running or paused, the simulation shall apply AV changes to the current displayed state.
- **REQ-39:** The control bar shall provide a Play/Pause toggle and a separate Stop control.
- **REQ-40:** WHILE running, the toggle shall show the pause icon.
- **REQ-41:** WHILE stopped or paused, the toggle shall show the play icon.
- **REQ-42:** WHEN the viewer activates the toggle while running, the simulation shall pause at the current simulation time.
- **REQ-22, REQ-53:** WHEN the viewer activates Pause or Resume while the popup is open, the simulation shall close the popup.
- **REQ-43:** WHILE paused, the simulation shall keep simulation time frozen.
- **REQ-43:** WHILE paused, the simulation shall keep the jelenpont and léthullámok frozen unless AV is changed.
- **REQ-44:** WHILE paused, the simulation shall allow camera and zoom control.
- **REQ-45:** WHEN the viewer activates the toggle while paused, the simulation shall resume from the frozen simulation time.
- **REQ-46:** WHEN the viewer activates the toggle while stopped, the simulation shall start a new run at t = 0.

## Invariants & Boundaries

- Binding invariants: `INV-4` — fixed t = 10 endpoint; `INV-5` — viewer control.
- Do not show the miniature preview while running or paused, including at t = 0.
- Future time acceleration and slowdown controls remain outside scope.

## Verification

| Case / ID | Input / condition | Expected output | Check method |
| --- | --- | --- | --- |
| REQ-22, REQ-39–46, REQ-53, INV-4–5 | Start, pause with popup open, orbit, zoom, wait, reopen popup, resume in both timing modes | Popup closes on Pause and Resume; correct icons; time frozen during pause; resume without jump; endpoint and view controls preserved | Automated clock and UI tests |
| REQ-18, REQ-35–38 | Open popup during running and pause; change AV via slider and Enter | Every center and source position recomputed from t = 0 at unchanged t; phase unchanged | Automated geometry and UI tests |
| REQ-18, REQ-35–38 | Rapid changes, including while paused at t = 0 | Last applied AV displayed; preview hidden; popup stays fixed | Automated interaction test |

Verify: start, pause, orbit, change AV, and resume; the scene updates without resetting simulation time.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-source-preview/epic-source-preview.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`, Source-preview popup; Control bar; State transitions
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`, AD-1, AD-3 and AD-5

## Notes

- Risk: medium — incorrect time or recalculation changes the model while the viewer expects the same simulation instant.
