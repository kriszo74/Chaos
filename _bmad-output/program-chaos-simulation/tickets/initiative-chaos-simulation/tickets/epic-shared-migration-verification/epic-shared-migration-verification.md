---
type: epic
title: "Verify shared migration boundaries"
parent: "initiative-chaos-simulation"
covers: ["CAP-16"]
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s4-simulation"]
refined: true
status: done
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Verify shared migration boundaries

## Description

Integration and Simulation establish the guards and value boundary needed before parallel Tools and GUI migration, verify the integrated prerequisites after Interaction isolates its façade, and split test documentation by owner so the streams stop sharing one test guide.

## Outcome

The integrator can release T1, G1 and L1 only after one recorded integrated revision passes the architecture and behavior gates and the test documentation has one owner per module guide.

## OKRs

No target OKRs are specified.

## Invariants

- **INV-1 — View:** The simulation shall render the view with orthographic projection and shadows disabled.
- **INV-2 — Moving first point:** The first point shall start at the origin and move along +x at AV times the expansion rate.
- **INV-3 — Distance as delay:** The simulation shall represent distance reached through sphere radius as time advances.
- **INV-4 — Fixed run length:** The run shall hold at t = 10 until Stop or a new run.
- **INV-5 — Viewer control:** The viewer shall control camera and zoom in every run phase.

## Requirements

- **REQ-01 — Guard policy:** The integration owner shall establish version-controlled architecture and task-scope checks and an explicit exception inventory.
- **REQ-02 — Guard proof:** The checks shall reject the forbidden graph, header, forward-declaration, missing-suite and out-of-scope change fixtures in the migration plan.
- **REQ-03 — Values:** The Simulation owner shall separate the approved observation values from operations and private headers.
- **REQ-04 — Compatibility:** The existing S4 snapshots and consumers shall pass after value isolation.
- **REQ-05 — Integrated gate:** The integration owner shall isolate the named test consumers and verify P1–P3 together before releasing T1, G1 and L1.
- **REQ-06 — Failure:** IF a required check fails, a required documentation item is missing, or an exception is unapproved, THEN the integration owner shall keep all three starts blocked.
- **REQ-07 — Test documentation split:** The integration owner shall replace the monolithic `TESTING.md` with an Integration-owned central index and five module-owned guides under `tests/<module>/TESTING.md` while preserving every pre-split test instruction and inbound anchor.
- **REQ-08 — Documentation ownership and scope:** The integration owner shall name one owner for each test guide, keep the split documentation-only, and leave source, CMake, guard-policy, inventory, `AGENTS.md` and shared-script ownership unchanged.
- **REQ-09 — Module scope and triggers:** Each module test guide shall state its owned coverage and change-scoped run triggers without weakening the current mandatory merge gate; the central index shall state the shared-contract and shared-file gate rule.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants |
| --- | --- | --- |
| Guard architecture and task scope | REQ-01, REQ-02, REQ-06 | INV-1, INV-2, INV-3, INV-4, INV-5 |
| Isolate approved simulation values | REQ-03, REQ-04, REQ-06 | INV-2, INV-3, INV-4 |
| Prove integrated migration prerequisites | REQ-05, REQ-06 | INV-1, INV-2, INV-3, INV-4, INV-5 |
| Split test documentation by owner | REQ-06, REQ-07, REQ-08, REQ-09 | INV-1, INV-2, INV-3, INV-4, INV-5 |

## Done when

- P1 and P2 checks pass; the P3 receipt is accepted; P4 passes the isolation matrix, guards and desktop gate on a recorded integrated revision.
- The 13.4 split delivers the central index and five module guides with explicit owners, preserved pre-split content and inbound anchors, and documentation-only scope.
- The program owner records the date, revision and evidence for P4 and 13.4 before clearing both blockers in the entry and story for each of T1, G1 and L1.

## Boundaries

- Non-goal: switching the live desktop writer or implementing Tools.
- Non-goal: changing code, CMake, test registration, guard policy or the mandatory gate; 13.4 is documentation-only.
- Touch point: P3 façade isolation is owned by `initiative-interaction-engine`.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md`, CAP-16
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, AD-19, AD-22 and AD-23
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Shared prerequisites

## Notes

- Decision (2026-12-28): P1 → P2 → P3 → P4 uses the P2 and P3 story receipts across initiative boundaries; the Interaction initiative need not close.
- Decision (2026-12-28): P1 may hand its documented existing violations to P2 for correction, or be staged with P2 where broad exports prevent a clean initial scan. Passing checker fixtures and a recorded correction inventory permit P2 to proceed; only the full P4 pass releases T1 and G1.
- Decision (2026-12-29): The P4 proof also gates L1, as already specified in the migration plan. Verify and clear each affected entry and story together; a ready board row alone does not establish that both copies agree.
- Decision (2026-12-29): Add 13.4 after P4 as a documentation-only shared prerequisite. T1, G1 and L1 open only after both P4 and 13.4; D1 waits for the full epic including 13.4 because it records its tests in the final Simulation guide; L2 remains gated by epic 13 and the L1 boundary evidence. Only Integration approves 13.4 and module owners inherit their guides after merge.
- Decision (2026-12-29): The program owner accepted the P4 integrated proof and the 13.4 documentation split, cleared the combined Unknown gates in T1, G1 and L1, and closed epic 13; D1 is unblocked and L2 remains gated by L1 boundary evidence.
