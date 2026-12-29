---
type: initiative
title: "Tools"
parent: "program-chaos-simulation"
covers: ["INIT-03"]
okrs: []
sources: ["_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/initiative-chaos-simulation.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: []
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---

# Tools

## Description

Build a Qt-free shared Tools library, thin CLI, scenario test engine, parameter catalogue and immutable preset revisions against the Simulation API.

## Outcome

A researcher validates and replays explicit experiments in fresh processes without a GUI or ambient desktop configuration.

## OKRs

No target OKRs are specified.

## Capabilities

| ID | Capability / Workstream | Owning Children | OKRs Moved |
| --- | --- | --- | --- |
| CAP-1 | T1 headless single-case runner | epic-t1-headless | - |
| CAP-2 | T2 assertions, replay and bounded batches | epic-t2-scenarios | - |
| CAP-3 | T3 parameter catalogue and durable preset revisions | epic-t3-presets | - |

## Invariants

- **INV-1 — Isolation:** The tools shall execute without Qt, a display or interaction-engine dependencies.
- **INV-2 — Explicit inputs:** The tools shall not read or write desktop settings implicitly.
- **INV-3 — Durable history:** The tools shall preserve previously published preset revisions.

## Done when

- Headless replay and reports pass the migration tools gate in fresh processes.
- SQLite revisions survive versioned TOML export, import into a fresh database, replay, interrupted writes and recovery.
- The program-level G3/T3 comparison passes once both local gates pass on the same revision; neither local epic's closure waits on the other.
- A typed C++ consumer and the CLI obtain matching deterministic results from the same Tools API.

## Boundaries

- Non-goal: GUI preset import, scientific laws, desktop setting writes or a duplicate physics engine.
- Touch point: S4 simulation API — owner: `initiative-chaos-simulation`; joint comparison consumes G3 — owner: `initiative-gui`.

## References

- parent — `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, Capabilities
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Presets, parameter database and test engine
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Tools gate and Tools

## Notes

- Decision (2026-12-27): the existing initiative remains the simulation owner with seven historical epics; interaction, GUI and tools extraction belongs to the three new siblings. Tools start after S4 independently of I1–I2 and G1–G3.
- Decision (2026-12-27): the author explicitly requests T1–T3 as phase epics. Coordinate shared build-file edits with the core owner and retest after merging concurrent interaction changes; do not serialize the two workstreams.
- Decision (2026-12-27): The author selected SQLite for durable local preset revisions and versioned TOML for preset export and import. T3 follows T2. Desktop startup settings remain separate.
- Priority (2026-12-27): Finish the planned capabilities first. Use the [T2 input limits](tickets/epic-t2-scenarios/epic-t2-scenarios.md#requirements) for sequential CPU replay and stream results in case order.
- Parked: The author wants to screen a million parameter combinations overnight and retrieve the ones that form time loops. Revisit automated searches once the scientific rules and loop detection criteria exist. Consider GPU acceleration only if measured CPU throughput warrants it. This goal adds no migration milestone or overnight performance guarantee.
- Model assignment: Astra 6.3 for architecture and decisive review; Terra 6.1 for medium-risk implementation and review; DeepSeek V4.1 Flash for bounded bulk implementation and tests. Sol is excluded, including fallback.
- Decision (2026-12-29): The approved five-module replan adds P4 as the T1 start gate and accepted D1 definitions as the T3 gate. T1 and T2 remain independent of GUI; the shared Tools API is available directly to C++ callers.
- Decision (2026-12-29): The 13.4 test-documentation split joins P4 as a T1 start prerequisite; P4 alone does not release T1.
