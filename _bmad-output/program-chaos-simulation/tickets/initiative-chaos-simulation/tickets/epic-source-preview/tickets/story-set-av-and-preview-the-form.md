---
id: 1
type: story
title: "Set AV and preview the form"
parent: "epic-source-preview"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-17", "REQ-19", "REQ-20", "REQ-21", "REQ-22", "REQ-23", "REQ-25", "REQ-26", "REQ-27", "REQ-28", "REQ-29", "REQ-30", "REQ-31", "REQ-32", "REQ-33", "REQ-47", "REQ-48", "REQ-49", "REQ-50", "REQ-51", "REQ-52", "REQ-53"]
invariants: []
context: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md"]
after: ["epic-run-control"]
refined: true
hitl: false
risk: medium
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Set AV and preview the form

## Description

At rest, the viewer opens the forrás popup, sets AV, and sees a miniature léthullám family before starting a run.

## Requirements

- **REQ-01:** WHEN the application starts, the simulation shall set AV to 0.
- **REQ-02:** The simulation shall not restore AV from a previous application session.
- **REQ-03:** The simulation shall reject negative AV values.
- **REQ-17, REQ-19:** WHEN the viewer clicks the stopped jelenpont, the simulation shall open the popup near it.
- **REQ-20:** The popup shall provide a close control.
- **REQ-21:** WHILE the popup is open, the simulation shall retain its screen position except for the required resize clamp or the minimum movement needed to keep the source and run controls accessible after resizing.
- **REQ-22, REQ-23:** WHEN the viewer activates the close control, the simulation shall close the popup.
- **REQ-25:** The popup shall provide a slider from 0 to 5 in steps of 0.05.
- **REQ-26:** WHEN the viewer moves the slider, the simulation shall apply its AV immediately.
- **REQ-27:** The popup shall provide a number field beside the slider.
- **REQ-28:** The number field shall accept non-negative AV values above 5.
- **REQ-29:** WHEN the viewer confirms a valid number with Enter, the simulation shall apply it.
- **REQ-30:** IF the viewer confirms negative or non-numeric text, THEN the simulation shall retain the applied AV.
- **REQ-30:** IF the viewer confirms negative or non-numeric text, THEN the simulation shall restore the field to the applied AV.
- **REQ-31:** WHEN the popup opens or AV is applied, the simulation shall display the applied AV in the field.
- **REQ-31:** WHEN the popup opens or AV is applied, the simulation shall set the slider to the applied AV capped at 5, represented at its nearest step.
- **REQ-32:** WHILE stopped at t = 0, the simulation shall display the configured miniature preview on the jelenpont.
- **REQ-33:** WHEN AV is applied while stopped at t = 0, the simulation shall update the miniature preview immediately.
- **REQ-47:** WHEN the viewer clicks the jelenpont with the popup open, the simulation shall retain the popup at its current position.
- **REQ-48:** WHEN the application starts, the simulation shall read the preview count from its configuration.
- **REQ-49:** IF the configuration is missing or the preview count is not an integer from 3 to 5, THEN the simulation shall use 4 circles.
- **REQ-50:** The preview shall arrange circles according to the current AV as specified in the UX companion without distorting their proportions.
- **REQ-51:** WHEN the popup opens near an edge or the view is resized, the simulation shall keep the popup inside the view.
- **REQ-52:** WHEN the viewer presses Escape while the popup is open, the simulation shall close it.
- **REQ-53:** WHEN the viewer clicks outside the popup and the jelenpont, the simulation shall close the popup.

## Invariants & Boundaries

- Must not persist AV across application sessions; presets are outside scope.
- Run-time clicking and recalculation belong to the later story.

## Verification

| Case / ID | Input / condition | Expected output | Check method |
| --- | --- | --- | --- |
| REQ-01–03 | Start, set AV, restart; try negative and non-numeric input | Default 0, no persistence, invalid entry leaves AV unchanged | Automated UI and restart test |
| REQ-17, REQ-19–23, REQ-47, REQ-51–53 | Open, move view, repeat source click, resize including from a larger view to minimum size, close via control, Escape and outside | Popup lifecycle and position match the UX contract; source and controls remain accessible after resizing | Automated interaction and visual check |
| REQ-25–31 | Slider steps, Enter 7.25, invalid input and a non-step value | Immediate slider application, Enter-only field application, restored invalid input and synchronized controls | Automated UI test |
| REQ-32–33, REQ-48–50 | Valid counts 3–5; missing or invalid count; AV 0, 0.5, 1, above 1 | Correct count, fallback 4 and undistorted preview form | Automated configuration and image checks |

Verify: launch the application, click the forrás, adjust AV, and inspect the miniature preview.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-source-preview/epic-source-preview.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`, Source hit target and cursor; Preview circles at t = 0; Source-preview popup
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg`
- architecture — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/arch-epic-source-preview/arch-epic-source-preview.md`, AD-4 and AD-5

## Notes

- Risk: medium — incorrect AV input or preview can misrepresent the simulation before a run.
