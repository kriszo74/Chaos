---
type: epic
title: "Move GUI sources without changing behavior"
parent: "initiative-gui"
covers: ["CAP-5"]
invariants: ["INV-1", "INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-g3-cleanup"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---
# Move GUI sources without changing behavior

## Description

After G3, relocate desktop source files into the GUI module independently of behavior changes.

## Outcome

The existing desktop, probe and tests work with the same configuration and launch paths after relocation.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The GUI shall use orthographic projection with shadows disabled.
- **INV-2 — Ownership:** The GUI shall send run changes through the interaction session.
- **INV-3 — Controls:** The viewer shall control camera and zoom in every run phase.

## Requirements

- **REQ-01 — Relocation:** The GUI owner shall move desktop source files into the GUI module without changing behavior.
- **REQ-02 — Launch:** The desktop shall preserve launcher paths and executable locations.
- **REQ-03 — Configuration:** The desktop shall preserve startup configuration lookup.
- **REQ-04 — Tests:** The GUI owner shall preserve the probe, focused test selectors and both desktop DPR registrations.
- **REQ-05 — Verification:** The GUI owner shall pass clean build, launch, desktop, native and architecture checks after relocation.
- **REQ-06 — Recovery:** IF relocation breaks a required contract, THEN the GUI owner shall restore the previous file layout and its path changes.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Relocate GUI sources with native parity | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06 | INV-1, INV-2, INV-3 |

## Done when

- A clean build, launch, config lookup, probe, both DPRs, native check and architecture graph pass.
- The GUI source move is complete before the integrated joint proof; the test suite is not split in this work.

## Boundaries

- Non-goal: behavior changes, new controls or test-suite optimization.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md`, CAP-5
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Interaction and GUI

## Notes

- Decision (2026-12-28): M1 follows the G3 local pass and precedes joint proof and optimization. Native checks require human sign-off or an explicit owner waiver.
- Decision (2026-12-29): The owner waives separate human native observations for the story; automated native and other gates remain required. Record the waiver and unverified observations in the result before closure.
- Decision (2026-12-31): the owner accepted closure of the epic after the epic-gui-source-relocation retrospective; the closure check passed against REQ-01..REQ-06, INV-1..INV-3 and Done when, with the owner native-observation waiver and the retrospective/deferred items recorded.
