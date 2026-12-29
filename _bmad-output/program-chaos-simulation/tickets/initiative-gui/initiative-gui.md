---
type: initiative
title: "GUI"
parent: "program-chaos-simulation"
covers: ["INIT-04"]
okrs: []
sources: ["_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md"]
after: []
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---

# GUI

## Description

Move the existing Qt desktop to the tested I2 session without changing its established interactions, rendering or startup behavior.

## Outcome

The viewer sees the same desktop through one session and one coherent frame, without legacy simulation write paths.

## OKRs

No target OKRs are specified.

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| CAP-1 | G1 switch run ownership and startup to session | epic-g1-session-switch | - |
| CAP-2 | G2 route input and rendering through one view | epic-g2-presentation | - |
| CAP-3 | G3 remove transitional writes and direct core access | epic-g3-cleanup | - |
| CAP-4 | Optimize test coverage across the five modules after joint desktop and CLI verification | epic-test-optimization | - |
| CAP-5 | Move GUI sources without changing behavior after G3 | epic-gui-source-relocation | - |

## Invariants

- **INV-1 — View:** The GUI shall use orthographic projection with shadows disabled.
- **INV-2 — Ownership:** The GUI shall send run changes through the interaction session.
- **INV-3 — Controls:** The viewer shall control camera and zoom in every run phase.

## Done when

- G1–G3 pass desktop, behavior, native GUI and Qt-free dependency gates.
- The program-level joint G3/T3 comparison passes on the same revision after both local gates pass; neither local epic's closure waits on the other.
- The legacy test suite is split by responsibility. The five owners can run their checks independently and account for every baseline behavior and the measured change in runtime.
- The GUI source move preserves the launcher, configuration lookup, executables, probe and selectors.

## Boundaries

- Non-goal: new settings or log screens, control panel, Step affordance or GUI preset import.
- Touch point: I2 session and camera API — owner: `initiative-interaction-engine`; headless comparison — owner: `initiative-tools`.
- Touch point: S0 coverage and timing baseline — owner: `initiative-chaos-simulation`; each module owns its test evidence.

## References

- parent — `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, Capabilities
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Interaction and GUI API
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Interaction and GUI
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-colors.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`

## Notes

- Decision (2026-12-27): the existing initiative remains the simulation owner with seven historical epics; interaction, GUI and tools extraction belongs to the three new siblings. GUI starts after the tested I2 façade, without waiting on tools.
- Decision (2026-12-27): the author explicitly requests G1–G3 as phase epics.
- Decision (2026-12-27): GUI coordinates the single [test optimization story](tickets/epic-test-optimization/tickets/story-optimize-cross-module-test-coverage-and-execution.md) because it owns the existing Qt suite. A separate epic lets G3 close independently of T3 while the optimization waits for both and their joint result.
- Decision (2026-12-28): The [verified I2 session and camera values](../initiative-interaction-engine/tickets/epic-i2-session/tickets/story-drive-a-coherent-session-with-virtual-time-result.md#verification) are available on `main` at `60a32ae`. G1 can start. Keep the existing desktop run owner until the G1 switch.
- Model assignment: Astra 6.3 for architecture and decisive review; Terra 6.1 for medium-risk implementation and review; DeepSeek V4.1 Flash for bounded bulk implementation and tests. Sol is excluded, including fallback.
- Decision (2026-12-28): P4 is a separate prerequisite to G1, superseding the earlier G1 start clearance. M1 moves GUI files after G3 and before the joint proof. Test optimization includes all five module owners.
- Decision (2026-12-29): The 13.4 test-documentation split joins P4 as a G1 start prerequisite; P4 alone does not release G1.
- Decision (2026-12-29): For the four remaining GUI stories, the owner waives the separate human native observations in advance for unattended execution. Run all applicable automated native and other gates; record this waiver and unverified human observations in each result before closure. A waiver is not a passed observation. Existing dependencies and independent reviews remain required.
