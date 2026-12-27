---
id: 1
type: story
title: "Run deterministic state and retain snapshots"
parent: "epic-s4-simulation"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06"]
invariants: ["INV-2", "INV-3", "INV-4"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s3-startup"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Run deterministic state and retain snapshots

## Description

Publish a pure simulation API and independent fixtures without switching the running desktop to it.

## Requirements

- **REQ-01 — Commands:** The simulation shall apply or reject lifecycle, AV and N commands according to the architecture.
- **REQ-02 — Snapshots:** The simulation shall return owned observations independent of subsequent mutations and producer lifetime.
- **REQ-03 — Schedule:** The schedule shall return due frames and deadlines using the architecture's rational timing rules.
- **REQ-04 — Invalid inputs:** IF AV is negative or non-finite, N is invalid, or a lifecycle command is issued in the wrong phase, THEN the simulation shall reject it without changing state, schedule, run ID or revision.
- **REQ-05 — Desktop owner:** The existing Qt clock shall remain the live desktop owner until G1.
- **REQ-06 — Fixtures:** The owner shall publish independent core fixtures for interaction and tools.

## Invariants & Boundaries

- Binding invariants: `INV-2` motion, `INV-3` delay, `INV-4` held endpoint.
- Must not enable Step or add a second live desktop writer.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-03, REQ-06 | S0 run transitions and deadlines | State, snapshot and schedule tests run by topic without sleep; downstream owners can identify the fixture for each shared observation | Publish the mapping and independent expected traces. Distinguish deadline arithmetic from Qt timer delivery. |
| REQ-01, REQ-04 | Start, pause, edit AV/N, resume, overshoot, Held, Stop, new run, invalid AV/N and wrong-phase lifecycle commands | Exact phase/frame; invalid commands preserve state, schedule, run ID and revision; held at 600 | Compare state trace to independent fixtures. |
| REQ-02, REQ-06 | Retain snapshot, mutate and destroy producer | Retained values remain unchanged; geometry and roles pass S1/S2 matrices | Contract tests. |
| REQ-03 | 1 ns before and exactly at each deadline, slots 1–600 | No early advance; Drop and Slowdown follow the specified schedule | Virtual-time tests. |
| REQ-05 | Existing desktop run | Qt clock remains the only live owner and desktop gate passes | Inspect ownership and run full gates. |

Verify: Run the state, schedule, geometry, roles, Qt-free and desktop migration gates.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s4-simulation/epic-s4-simulation.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Simulation API and time

## Notes

- Risk: high — separately review rejected-command immutability and the single live owner.
