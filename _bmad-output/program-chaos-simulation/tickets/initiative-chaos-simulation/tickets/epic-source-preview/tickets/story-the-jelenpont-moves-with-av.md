---
id: 2
type: story
title: "The jelenpont moves with AV"
parent: "epic-source-preview"
covers: ["REQ-04", "REQ-05", "REQ-06", "REQ-07", "REQ-08", "REQ-09", "REQ-10", "REQ-11", "REQ-12", "REQ-13", "REQ-14", "REQ-15", "REQ-16", "REQ-24", "REQ-34"]
invariants: ["INV-2", "INV-3", "INV-4"]
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: [1, "epic-run-control"]
refined: false
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# The jelenpont moves with AV

## Description

The viewer runs the jelenpont along +x at the chosen AV and observes léthullámok centered on their emission positions. Stop and the t = 10 endpoint restore the initial state without losing AV or the view.

## Requirements

- **REQ-04:** WHEN simulation time is 0, the simulation shall place the jelenpont at the origin.
- **REQ-05:** WHILE the simulation advances, the simulation shall move the jelenpont along +x at AV times the léthullám expansion rate.
- **REQ-06:** WHILE AV is 0, the simulation shall keep the jelenpont at the origin.
- **REQ-06:** WHILE AV is 0, the simulation shall show a symmetric emitted form about the origin.
- **REQ-07:** WHEN a léthullám is emitted, the simulation shall center it at the jelenpont's current position.
- **REQ-08:** The simulation shall retain each emitted léthullám's emission center.
- **REQ-08:** The simulation shall give the t = 0 léthullám radius t in simulation distance units from its own center independently of AV and real elapsed time.
- **REQ-09:** WHILE 0 < AV < 1, the simulation shall show increased léthullám density in the +x direction.
- **REQ-09:** WHILE 0 < AV < 1, the simulation shall show the resulting increase in múlttérsűrűség in the +x direction.
- **REQ-10:** WHILE AV is 1, the simulation shall keep the jelenpont coincident with the eseményhorizont without visual distortion.
- **REQ-11:** WHILE AV is greater than 1, the simulation shall show the conical léthullám form.
- **REQ-12:** WHEN Stop is pressed, the simulation shall reset to t = 0 with the jelenpont at the origin and no emitted léthullámok.
- **REQ-22, REQ-53:** WHEN the viewer presses Stop while the popup is open, the simulation shall close the popup.
- **REQ-13:** WHEN t reaches 10, the simulation shall reset to t = 0 with the jelenpont at the origin and no emitted léthullámok.
- **REQ-22:** WHEN t reaches 10 without an outside click, the simulation shall leave an open popup open.
- **REQ-14:** WHEN Stop is pressed, the simulation shall retain AV.
- **REQ-15:** WHEN t reaches 10, the simulation shall retain AV.
- **REQ-16:** WHEN Stop is pressed or t reaches 10, the simulation shall preserve camera and zoom.
- **REQ-24:** WHEN a new run starts, the simulation shall close the popup.
- **REQ-34:** WHEN a run starts, the simulation shall hide the miniature preview immediately.
- **REQ-34:** WHILE the run is active, the simulation shall keep the miniature preview hidden, including at t = 0.

## Invariants & Boundaries

- Binding invariants: `INV-2` — moving first point; `INV-3` — propagation radius; `INV-4` — fixed t = 10 endpoint.
- Preserve existing projection, fixed light, diffuse appearance, and both timing modes.

## Verification

| Case / ID | Input / condition | Expected output | Check method |
| --- | --- | --- | --- |
| REQ-04–08, INV-2–3 | AV 0, 0.5, 1 and 2 at chosen t | Correct source and fixed wave centers; initial wave radius t including 10 at the boundary before reset | Automated geometry tests |
| REQ-09–11 | Same AV values, orbit, zoom and pixel ratios 1 and 2 | Increased visible +x léthullám density and múlttérsűrűség; conical form; AV 1 coincidence without distortion | Image and projection tests |
| REQ-12–16, REQ-22, REQ-53, INV-4 | Press Stop with popup open; reach t = 10 with popup open in both timing modes | Initial state; AV and view retained; Stop closes popup but automatic endpoint leaves it open | Automated clock and UI tests |
| REQ-24, REQ-34 | Popup open at start; run starts at t = 0 | Popup closes and preview hides immediately | Automated UI test |

Verify: set AV to 0.5 and 1 in separate runs; observe motion and press Stop.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-source-preview/epic-source-preview.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`, State model; State transitions
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`, AD-1, AD-2 and AD-6

## Notes

- Risk: medium — incorrect geometry or projection can misrepresent the scientific model.
