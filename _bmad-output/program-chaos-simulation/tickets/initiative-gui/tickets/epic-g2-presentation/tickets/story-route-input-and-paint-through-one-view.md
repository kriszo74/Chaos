---
id: 1
type: story
title: "Route input and paint through one view"
parent: "epic-g2-presentation"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05"]
invariants: ["INV-1", "INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg"]
after: ["epic-g1-session-switch"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Route input and paint through one view

## Description

Route Qt input and rendering through the session; run the applicable automated native popup and desktop checks.

## Requirements

- **REQ-01 — Input:** The GUI shall send hit-tested events to the interaction engine.
- **REQ-02 — Camera:** The GUI shall use the session's orientation and zoom for projection.
- **REQ-03 — Frame:** The GUI shall use one session snapshot and roles for hit testing, preview and paint.
- **REQ-04 — Palette:** The GUI shall present the ten fixed palette colors in their approved reciprocal pairs.
- **REQ-04 — Focus:** WHEN a popup regains keyboard focus, the GUI shall display its focus indicator.
- **REQ-04 — Accessibility:** The GUI shall expose each popup control's approved accessible name and state.
- **REQ-04 — Popup coexistence:** The GUI shall leave the source popup open when the resolution popup is opened or used.
- **REQ-04 — Surface:** The GUI shall render shells with the existing 20% opacity and diffuse light.
- **REQ-04 — Preview:** WHILE stopped at frame 0, the GUI shall render the configured preview circles in the chosen color.
- **REQ-04 — Hidden preview:** WHILE running, paused or held, the GUI shall hide the preview circles.
- **REQ-05 — Gates:** The owner shall run the applicable behavior and native checks after each adapter switch.

## Invariants & Boundaries

- Binding invariants: `INV-1` view, `INV-2` ownership, `INV-3` controls.
- Must not change popup geometry or create new UX.
- GUI production consumers use the approved Interaction façade; this story does not relocate GUI files or add controls.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-03, REQ-04, REQ-05 | S0 mixed input, rendering and popup cases | New GUI checks live in separate topic sources; real event routing, hit targets, accessibility and pixel checks stay identifiable at both DPRs | Run focused cases per topic and map each retained visual or native observation to the S0 inventory. |
| REQ-01, REQ-02 | Source click, threshold drag, wheel and overlays | Existing gestures and camera match; overlay consumes presses | Camera and native GUI gates. |
| REQ-01 | Scene right press, source below-threshold click, background left drag | Resolution opens; source popup opens; drag orbits, respectively; overlay presses do not orbit | Native and scripted input tests. |
| INV-2 | Start, pause, edit AV and N through GUI | Each change is dispatched through the session; no direct GUI simulation writer exists | Instrumented command-path test. |
| REQ-03, REQ-04 | AV, N, palette and phase changes; covering surfaces | Matching hit, preview and pixels with independent geometry and role expectations | DPR 1/2 rendering checks. |
| REQ-04, INV-1 | N 1/2/5/10, flags and frame 600 | Orthographic, no shadows; shell categories follow endpoint matrix; 20% opacity and fixed light preserved | Independent role and pixel oracle at DPR 1/2. |
| REQ-02, INV-3 | Orbit and zoom while stopped, running, paused and held | Camera and zoom respond in every phase without advancing the simulation | Camera gate. |
| REQ-04, REQ-05 | Both popups, minimum resize, keyboard and accessibility | 244×184 and 244×136 popups remain inside 8 px inset; controls reachable; focused control's ring returns; accessible names and selection states match UX | Run applicable automated native checks sequentially; record unverified human observations. |

Verify: Run rendering, camera, popup, session, native, Qt-free and desktop gates.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g2-presentation/epic-g2-presentation.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg`
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API

## Notes

- Risk: high — inconsistent input or painting makes the displayed state misleading. Extra check: a separate reviewer audits the projected-geometry oracle and adapter rollback evidence.
- Decision (2026-12-29): The owner waives separate human native observations for unattended execution. Run automated native and other gates; record this waiver and unverified human observations in the result before closure. A waiver is not a passed observation.
