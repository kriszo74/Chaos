---
id: 1
type: story
title: "Relocate GUI sources with native parity"
parent: epic-gui-source-relocation
covers: [REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06]
invariants: [INV-1, INV-2, INV-3]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg, _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg]
after: [epic-g3-cleanup]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Relocate GUI sources with native parity

## Description

The existing desktop, launcher, configuration, probe and selectors continue working after the GUI source files move. Automated native checks run on an uncontended X11 display.

## Requirements

- **REQ-01 — Source move:** The GUI owner shall relocate desktop sources into the GUI module separately from behavior changes.
- **REQ-02 — Launcher:** The desktop shall preserve the existing launcher paths.
- **REQ-02 — Executables:** The build shall preserve desktop and probe executable locations.
- **REQ-03 — Startup:** The desktop shall preserve `src/config.toml` lookup and the configuration override contract.
- **REQ-04 — Focus:** The desktop test runner shall preserve focused function selection.
- **REQ-04 — Probe:** The desktop test runner shall preserve the adjacent session probe contract.
- **REQ-04 — DPR:** The desktop test runner shall preserve default and DPR 2 registrations.
- **REQ-05 — Architecture:** The owner shall pass architecture checks without a direct GUI-to-Simulation production dependency.
- **REQ-05 — Gates:** The owner shall pass clean build, launch, desktop and native gates.
- **REQ-06 — Recovery:** IF relocation breaks a required contract, THEN the GUI owner shall restore the last green layout and matching paths.

## Invariants & Boundaries

- Binding invariants: `INV-1` view, `INV-2` ownership, `INV-3` controls.
- Do not add controls, change behavior or split the desktop test suite in this story.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-03 | Fresh desktop build and existing launcher | App and probe build at their existing locations; startup config and override resolve as before | Build cleanly, launch and run the two-process probe with explicit configuration. |
| REQ-03 | Default startup path and a separate explicit configuration override | Each launch reads its intended configuration; neither path is written | Run two isolated process checks and compare configuration bytes. |
| REQ-04 | Existing focused selector, config fixture and both scale factors | Selectors run their intended cases; config lookup succeeds; both DPR registrations remain | Inspect registrations and run focused tests at both DPRs. |
| REQ-04, REQ-05 | Full desktop suite at default DPR and DPR 2 | All registered cases pass at both scale factors without unexplained skips | Run the serial full desktop CTest gate and inspect both suite results. |
| REQ-05, INV-1, INV-2, INV-3 | Native app on uncontended `DISPLAY=:0` | Controls, popups, rendering, camera and session behavior match the existing native contract | Run applicable automated native checks sequentially; record unverified human observations. |
| INV-2 | Start, pause and AV/N edits after the move | Each run mutation goes through the Interaction session; no direct GUI Simulation writer exists | Run the retained instrumented command-path test and the production boundary guards. |
| REQ-05 | Fresh production graph, Tools disabled | Desktop runs without a direct Simulation dependency or Tools | Run the architecture guards and Tools-free build. |
| REQ-06 | Injected relocation or path regression | Only the move and related paths are restored; unrelated work remains intact | Rehearse recovery from the recorded green predecessor and rerun affected checks. |

Verify: Run the M1, desktop, native GUI and boundary gates in the migration plan.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-gui-source-relocation/epic-gui-source-relocation.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Structural seed and operations
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Interaction and GUI and Native GUI gate
- design — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md
- design — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md
- design — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md
- design — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md
- visual — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg
- visual — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg
- visual — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg
- visual — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence-states.svg

## Notes

- Risk: high — a mechanical move can silently break configuration lookup or native integration. A separate reviewer verifies the relocation-only diff, focused selectors and recovery evidence.
- Decision (2026-12-29): The owner waives separate human native observations for unattended execution. Run automated native and other gates; record this waiver and unverified human observations in the result before closure. A waiver is not a passed observation.
