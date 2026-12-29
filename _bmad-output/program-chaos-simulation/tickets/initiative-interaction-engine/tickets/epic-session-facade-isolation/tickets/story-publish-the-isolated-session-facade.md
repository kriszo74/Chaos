---
id: 1
type: story
title: "Publish the isolated session facade"
parent: epic-session-facade-isolation
covers: [REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06]
invariants: [INV-1, INV-2, INV-3]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md]
after: [epic-i2-session]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Publish the isolated session facade

## Description

Interaction exposes a coherent session view through an isolated facade without exposing Simulation operations to GUI consumers.

## Requirements

- **REQ-01 — Public boundary:** The Interaction target shall export the approved session façade include root.
- **REQ-01 — Export scope:** The Interaction target shall not export the entire source tree.
- **REQ-02 — Observation values:** The façade shall re-export only the approved P2 value subset required by the Interaction contract.
- **REQ-02 — GUI type names:** The façade shall expose GUI-visible types under Interaction names without requiring the GUI to name Simulation types.
- **REQ-03 — Instance:** The façade shall keep the live Simulation instance inaccessible to GUI consumers.
- **REQ-03 — Policy:** The façade shall keep gesture implementation and camera policy inaccessible to GUI production consumers.
- **REQ-04 — Existing behavior:** The owner shall retain I1–I2 replay outcomes, stale-token handling and startup diagnostics.
- **REQ-05 — Reader:** A consumer shall read the frame view and startup result by including the Interaction façade alone.
- **REQ-05 — Copies:** A consumer shall not be able to mutate live state through a retained observation copy.
- **REQ-06 — Handoff:** The owner shall record the P3 revision and passing reader, interaction and desktop evidence for P4.

## Invariants & Boundaries

- Binding invariants: `INV-1` single writer, `INV-2` time, `INV-3` camera.
- Do not switch the live desktop writer or add direct GUI access to Simulation; preserve the listed temporary desktop exceptions until their owners retire them.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-05 | Independent consumer with declared Interaction usage requirements | Frame view and startup values compile without operational headers; retained copies cannot change live state | Compile and run an isolated reader and inspect its resolved include closure. |
| REQ-02, REQ-05 | GUI-like consumer names every required façade type | All required types are available under Interaction names; no direct Simulation name is used | Compile an independent reader against Interaction usage requirements only. |
| REQ-01, REQ-02, REQ-03 | GUI imports or names Simulation outside the approved exceptions | The boundary checks reject the access | Run include, declaration, qualified-reference and transitive-operation negative fixtures. |
| REQ-03 | Production GUI consumer attempts to access gesture or camera policy | Internal policy is inaccessible | Compile negative consumer fixtures using only public façade usage requirements. |
| REQ-04 | I1 and I2 replay traces, keyed callbacks and diagnostics | Existing expected results remain unchanged | Run interaction topic suites, desktop gate and Qt parity checks. |
| INV-1, INV-2 | Explicit commands, due and early wake callbacks | Only the simulation commits run state; time advances only when explicitly driven or due | Replay virtual time traces and instrument run-state commits. |
| INV-3 | Camera input in stopped, running, paused and held phases | Camera and zoom respond without changing simulation state | Replay I1–I2 camera cases and compare frame and revision before and after input. |
| REQ-06 | P3 candidate passes all applicable checks | P4 receives the revision, commands and results; P2 evidence is linked | Record the handoff receipt without closing either initiative. |

Verify: Run the P3 and desktop gates from the migration plan on the candidate revision.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/tickets/epic-session-facade-isolation/epic-session-facade-isolation.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Public and internal headers
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Shared prerequisites

## Notes

- Decision (2026-12-29): The program owner accepted the P2 story receipt and value-isolation verification: story 13.2 (Isolate approved simulation values) is done and operator-confirmed (commit `9f6fbff`); its result records the P2 receipt at candidate revision `c871582d8b825ec383caff80c427fdf74eea8c0a` with the data-only value root, 109/109 guard fixtures, local verification, 10/10 Qt-free core suites and 12/12 desktop suites passing. P3 starts from that accepted P2 receipt.
- Risk: high — an exposed operational header can permit a second writer. A separate reviewer inspects the isolated reader and negative-fixture evidence.
