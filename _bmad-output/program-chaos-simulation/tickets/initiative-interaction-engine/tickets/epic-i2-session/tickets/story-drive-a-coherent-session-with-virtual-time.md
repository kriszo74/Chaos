---
id: 1
type: story
title: "Drive a coherent session with virtual time"
parent: "epic-i2-session"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06"]
invariants: ["INV-1", "INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-i1-input-camera"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Drive a coherent session with virtual time

## Description

Provide the future desktop with one façade over simulation, camera and timer policy.

## Requirements

- **REQ-01 — Startup:** The session shall open from startup bytes or a read error.
- **REQ-01 — Commands:** The session shall dispatch semantic commands in receipt order.
- **REQ-02 — View:** The session shall publish one view with matching snapshot, roles, camera and display settings.
- **REQ-03 — Timer effects:** The session shall emit timer-arm and cancellation effects from injected monotonic time.
- **REQ-03 — Paint effects:** The session shall emit repaint effects for committed frames.
- **REQ-03 — Acknowledgement:** WHEN a valid Slowdown frame paint is acknowledged, the session shall request the next wake.
- **REQ-04 — Stale callbacks:** IF a wake or paint acknowledgement is stale or repeated, THEN the session shall leave state and all effects unchanged.
- **REQ-05 — Live owner:** The existing Qt clock shall remain the live desktop owner until G1.
- **REQ-06 — Handoff:** The owner shall publish the tested façade and pass the Qt-free and desktop gates.

## Invariants & Boundaries

- Binding invariants: `INV-1` single writer, `INV-2` time, `INV-3` camera.
- Must not introduce a second live desktop timer or simulation writer.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-02, REQ-03, REQ-04, REQ-06 | S0 timing observations and S4 traces | Session tests isolate command order, view coherence and wake/paint effects without real waits; live Qt delivery remains covered separately | Run the session suite with injected time and record the mapping to S0 and S4 evidence. |
| REQ-01, REQ-02, REQ-06 | S4 fixtures; start, pause, edit AV/N, resume, Held and Stop | Matching view and outcomes after every event | Scripted façade contract tests. |
| REQ-03, REQ-04 | Drop and Slowdown, delayed and reentrant paint, same-frame edits, stale tokens | Correct due frames and at most one live timer; stale callbacks do nothing | Virtual-time replay. |
| REQ-03 | Wake 1 ns before deadline | No frames advance; the next deadline remains armed | Virtual-time test. |
| REQ-03 | Delayed Drop versus Slowdown paint acknowledgements | Drop targets the due frame capped at 600; Slowdown commits one frame and arms only after its paint | Scripted wake and paint tests. |
| REQ-03, REQ-04 | Same-frame AV/N or camera edit; repeated and stale wake/paint tokens after Pause, Stop, Held or restart | No live timer restarts or acknowledgements are lost; stale/repeated callbacks produce no effects, including repaint | Reentrant token tests. |
| INV-1, INV-3 | Camera and zoom in stopped, running, paused and held | Camera changes in all phases without changing simulation revision | Parameterized view tests. |
| REQ-05 | Existing desktop | Qt clock still owns live run; both DPR suites pass | Ownership inspection and desktop gate. |

Verify: Run the session, scheduling, Qt-free and desktop gates.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-i2-session/epic-i2-session.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API

## Notes

- Risk: high — scheduling faults can silently lose frames or duplicate time. Extra check: a separate reviewer audits the callback token lifecycle and recovery plan.
