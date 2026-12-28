---
id: 1
type: story
title: "Replay pointer input and camera motion"
parent: "epic-i1-input-camera"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05"]
invariants: ["INV-1", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Replay pointer input and camera motion

## Description

Use the S4 API and replay normalized gestures without switching desktop ownership.

## Requirements

- **REQ-01 — Inputs:** The engine shall accept changed button, held mask, coordinates, hit target and drag threshold as plain values.
- **REQ-02 — Background drag:** WHEN the left button is held during a background drag, the engine shall orbit immediately.
- **REQ-02 — Source click:** WHEN a left press and below-threshold release both hit the source, the engine shall request the source popup.
- **REQ-02 — Source drag:** WHEN a left-held source movement reaches the supplied Manhattan threshold, the engine shall start orbit instead of requesting the popup.
- **REQ-02 — Cancellation:** WHEN a pointer gesture is cancelled, the engine shall discard its pending click intent.
- **REQ-02 — Resolution:** WHEN a right press targets the scene, including the source, the engine shall request the resolution popup.
- **REQ-03 — Camera:** The engine shall preserve the architecture's quaternion orbit and clamped log2 zoom rules.
- **REQ-04 — Isolation:** The engine shall build and test with Qt discovery disabled.
- **REQ-05 — Live path:** The existing desktop shall continue using its Qt input path.

## Invariants & Boundaries

- Binding invariants: `INV-1` single writer, `INV-3` camera.
- Must not advance simulation when the camera changes.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-02, REQ-03, REQ-04 | S0 input traces | Independently runnable gesture and camera cases use plain values; GUI checks retain real hit testing, coordinate conversion and overlay routing | Record which replay covers each S0 intent and which faults remain observable only through Qt. |
| REQ-01, REQ-02 | Left/right presses, source threshold, cancellation and held-button moves | Same source, orbit and resolution intents | Scripted event replay. |
| REQ-02 | Left background drag, below/at threshold source drag, release on/off source, cancel and right press | Background orbits immediately; only matching below-threshold source click opens source; threshold drag orbits; cancelled click emits no popup; scene right press requests resolution | Scripted hit-target tests. |
| REQ-03 | Coalesced and split diagonal drags, reversal, wheel fallback and both zoom limits | Existing camera matrix within 1e-5; no simulation delta | Compare against S0 desktop fixtures. |
| REQ-03, INV-3 | Stopped, running, paused and held; vertical angle wheel, pixel fallback and zero delta | Camera/zoom respond in every phase; zero does nothing; simulation revision unchanged | Parameterized I1 input and camera API tests with the S4 simulation fixture. |
| REQ-04, REQ-05 | GUI disabled and normal desktop build | Qt-free tests and full desktop gates pass; live Qt handler remains | Build, CTest and ownership check. |

Verify: Run the camera and controls, Qt-free and desktop gates.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-i1-input-camera/epic-i1-input-camera.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API

## Notes

- Decision (2026-12-28): The [S4 verification](../../../../../program-chaos-simulation.md#notes) at `f4e6871` confirmed the simulation API and independent fixtures required for I1.
- Risk: high — broken camera policy makes the simulation misleading or unusable. Extra check: a separate reviewer audits the input trace and recovery plan.
