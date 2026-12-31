---
id: 1
type: story
title: "Preserve the disabled-interaction reference run"
parent: epic-disabled-interaction-parity
covers: [REQ-01, REQ-02, REQ-03, REQ-04, REQ-05]
invariants: [INV-2, INV-3, INV-4]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md]
after: [epic-shared-migration-verification]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Preserve the disabled-interaction reference run

## Description

Simulation retains the S4 reference run and I2 replay without evaluating a source-interaction model.

## Requirements

- **REQ-01 — Disabled path:** Simulation shall skip source-interaction model evaluation when interactions are disabled.
- **REQ-02 — Phase:** Simulation shall preserve the S4 reference phase.
- **REQ-02 — Frame:** Simulation shall preserve the S4 reference frame.
- **REQ-02 — Revision:** Simulation shall preserve the S4 reference revision.
- **REQ-02 — Source:** Simulation shall preserve the S4 reference source.
- **REQ-02 — Waves:** Simulation shall preserve the S4 reference ordered waves.
- **REQ-02 — Source role:** Simulation shall preserve the S4 reference source role.
- **REQ-02 — Shell roles:** Simulation shall preserve the S4 reference ordered shell roles.
- **REQ-03 — Session replay:** The Interaction session shall preserve the full I2 reference replay.
- **REQ-03 — Revision offset:** The I2 replay shall preserve the initial `SetAv(0.5)` revision offset.
- **REQ-04 — Evidence:** The Simulation owner shall record S4 matrix and I2 replay results for joint acceptance.
- **REQ-05 — Failure:** IF parity fails, THEN the owner shall retain or restore the green single-source path.

## Invariants & Boundaries

- Binding invariants: `INV-2` moving source, `INV-3` distance as delay, `INV-4` held endpoint.
- Do not add a scientific law or evaluate a model while producing views, painting or formatting reports.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02 | S4 full frame, AV, resolution and flag matrix with interactions disabled | No model evaluation; phases, frames, revisions, source, ordered waves and roles match independent fixtures | Run the S4 geometry, roles, state and snapshot matrices; record zero unexplained differences. |
| REQ-03 | I2 replay starts from startup AV 0 and applies `SetAv(0.5)` | Reference observations match while preserving the additional applied-mutation revision offset | Run the I2 virtual-time replay against independent traces. |
| INV-2, INV-3 | S4 frames 0–600, AV and resolution matrix | Source advances along +x by AV times simulation time; wave radii represent elapsed propagation distance | Compare ordered geometry against the independent S4 reference fixtures with the migration plan's tolerance. |
| INV-4 | Run to frame 600, edit AV, then Stop or restart | The run holds t=10 and retains the endpoint until the selected exit | Replay held-endpoint lifecycle against independent S4 and I2 fixtures. |
| REQ-04, REQ-05 | L1 accepted; parity mismatch injected | A mismatch blocks joint acceptance and the green single-source path remains recoverable | Record the candidate revision and evidence; rehearse affected rollback on an isolated checkout. |

Verify: Run L2, S4, I2, desktop and Qt-free gates in the migration plan.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-disabled-interaction-parity/epic-disabled-interaction-parity.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Source Interaction contract
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Independent follow-ups

## Notes

- Decision (2026-12-31): The L1 operator confirmation recorded on 2026-12-30 confirms program owner acceptance of candidate `fb562c115d07955d0cc27f81b406117d43ad18e9` and its independent boundary evidence, the Integration decision and separate reviewer inspection. The L1 evidence start gate for this story is cleared. Evidence: `_bmad-output/program-chaos-simulation/tickets/initiative-source-interaction/tickets/epic-source-interaction-boundary/tickets/story-establish-an-independent-model-boundary-result.md`, L1 handoff receipt and Operator Confirmation.
- Risk: high — an unintended model call or revision drift can invalidate research comparisons. A separate reviewer audits the independent parity matrix and I2 revision evidence.
