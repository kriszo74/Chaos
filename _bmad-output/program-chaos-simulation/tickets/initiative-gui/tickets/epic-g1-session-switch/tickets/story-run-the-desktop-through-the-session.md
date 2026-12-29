---
id: 1
type: story
title: "Run the desktop through the session"
parent: "epic-g1-session-switch"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07"]
invariants: ["INV-1", "INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg"]
after: []
refined: true
hitl: true
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Run the desktop through the session

## Description

Switch the live desktop and probe together; a person inspects native GUI behavior.

## Requirements

- **REQ-01 — Startup:** The app and probe shall pass startup bytes or a read error through the I2 session.
- **REQ-02 — Writer:** The GUI shall dispatch run, AV and resolution changes through the session.
- **REQ-03 — Timer:** The Qt adapter shall apply session timer and paint effects with at most one armed timer.
- **REQ-04 — View:** The existing render getters shall consume a single published view.
- **REQ-05 — Gates:** The owner shall complete the desktop, native, startup, timing and Qt-free gates.
- **REQ-06 — Isolated fixtures:** The tests shall use constructed views or fresh sessions without changing a live run behind the session.
- **REQ-07 — Recovery rehearsal:** Before the switch, the owner shall rehearse the previous green revision in an isolated checkout with a fresh build and affected gates.

## Invariants & Boundaries

- Binding invariants: `INV-1` view, `INV-2` ownership, `INV-3` controls.
- Must not add a third control or alter popup behavior.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-03, REQ-05 | S0 lifecycle cases and I2 replay | Desktop integration covers startup, real timer delivery, signals, paint acknowledgement and load in both modes | Record each Qt-specific failure alongside the corresponding virtual-time check. Put new lifecycle checks in a dedicated test source. |
| REQ-01, REQ-02, REQ-04 | App and probe; lifecycle and same-frame AV/N edits | One writer, coherent phase/frame and unchanged startup behavior | Lifecycle and probe tests. |
| REQ-03 | Drop and Slowdown with delayed paint and repaint | At most one timer; final Held frame presented | Timing tests. |
| REQ-02, REQ-03, REQ-04 | Stale keyed wake or paint token; reentrant acknowledgement; same-frame AV/N edits | Invalid callbacks do not mutate the run or duplicate timers; each notification observes the committed coherent view | Instrument the Qt adapter in both timing modes and inspect ordering. |
| REQ-05 | Native X11 and both DPRs | Existing controls, popups and desktop gate pass | Person performs native gate; run all suites. |
| REQ-01 | Startup read error with partial bytes | All settings fall back; partial bytes are discarded | Probe and decoder integration test. |
| REQ-06, REQ-07 | Synthetic frames and isolated prior-green checkout | No live state is modified behind session; fresh build and affected gates pass before switch | Fixture inspection and recorded rehearsal. |
| INV-1, INV-3 | Stopped, running, paused and held | Orthographic projection and disabled shadows persist; camera and zoom remain usable in each phase | Existing view and native lifecycle checks. |

Verify: Run the G1, desktop, native GUI, session and timing gates.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g1-session-switch/epic-g1-session-switch.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors-states.svg`
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API

## Notes

- Unknown: P4 integrated shared-prerequisite proof and the 13.4 test-documentation split must be recorded before G1 starts; the program owner records the dates, revisions, provider results and passing checks before clearing this gate and its entry.
- Decision (2026-12-28): The [I2 verification](../../../../initiative-interaction-engine/tickets/epic-i2-session/tickets/story-drive-a-coherent-session-with-virtual-time-result.md#verification) and owner acceptance at `60a32ae` satisfy the session and camera prerequisite. The later P4 gate remains.
- Decision (2026-12-29): The P4 gate also includes the 13.4 test-documentation split; both receipts are required before clearing this gate and its entry.
- Risk: high — a broken writer switch can corrupt timing and state. Extra check: a separate reviewer audits the recorded single-writer proof and rollback rehearsal.
