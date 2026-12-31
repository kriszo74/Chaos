---
id: 1
type: story
title: "Optimize cross-module test coverage and execution"
parent: "epic-test-optimization"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05", "REQ-06", "REQ-07"]
invariants: ["INV-1", "INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline.md", "TESTING.md", "REVIEW.md"]
after: ["epic-gui-source-relocation"]
refined: true
hitl: false
risk: high
model: "GPT-6.3 Astra (openai/gpt-6.3-astra); GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Optimize cross-module test coverage and execution

## Description

Split the legacy desktop suite into independently runnable tests. Use the S0 inventory and each module's evidence to remove redundant work. Run applicable automated native checks on an uncontended X11 display.

## Requirements

- **REQ-01 — Traceability:** The owner shall record each original case, behavior, primary module, successor test and reason for any overlap.
- **REQ-02 — Topics:** The build shall compile separate GUI test sources for rendering, input, popups and run lifecycle.
- **REQ-02 — Module boundaries:** Simulation, interaction, tools and source interaction shall each run their rule tests without Qt.
- **REQ-03 — Focus:** The maintainer shall document working commands for module, topic and single-case runs.
- **REQ-03 — Compatibility:** The desktop test runner shall preserve the existing focused Qt function commands.
- **REQ-04 — Removal:** The owner shall remove only checks with a passing replacement for the same failure, inputs, tolerance and relevant environment.
- **REQ-04 — Missing proof:** IF a replacement misses a previously detected fault, THEN the owner shall restore the original check before merging.
- **REQ-05 — DPR:** The runner shall retain both desktop scale factors for scale-sensitive checks.
- **REQ-05 — Pure rules:** The runner shall register each extracted non-visual rule suite once per configuration.
- **REQ-06 — Parallelism:** The runner shall support parallel execution of isolated suites.
- **REQ-06 — Shared resources:** The runner shall serialize tests that compete for a display, clock-sensitive workload or writable fixture.
- **REQ-07 — Evidence:** The owner shall report elapsed times, executed cases, skips and coverage changes for each comparison.

## Invariants & Boundaries

- `INV-1` — view; `INV-2` — ownership; `INV-3` — controls.
- Preserve the probe, configuration lookup, independent expected results, real timer/load checks, native checks and joint desktop/CLI scenario. Keep shared helpers test-only and scoped to their consumers.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-04 | S0 cases plus checks added during extraction | Zero unmapped behaviors; distinct risks named for retained overlaps; no unexplained skips | Compare case lists, assertion inputs and expected results before removing duplicates. |
| REQ-02, REQ-03 | Fresh desktop and Qt-disabled builds | Separate translation units and selectable suites; no aggregate source including test bodies; each documented example runs its intended cases | Inspect build sources and CTest registrations; run one case per topic, existing focused Qt commands and all module suites. Check config lookup and the two-process probe. |
| REQ-04 | A shell with zero radius incorrectly appears at frame 60 | Original and successor checks both fail on the same faulty output; a passing successor blocks removal of the original | Inject the fault in an isolated checkout, compare failures, restore the correct behavior and rerun both checks. |
| REQ-05, INV-1, INV-2, INV-3 | Both DPRs, native X11 and paired desktop/CLI replay | Pure rules run once per configuration; projection, lighting, controls, session dispatch and both timing modes still pass | Repeat the full G3 desktop, T3 tools and joint desktop/CLI checks on the same optimized revision, including clean Qt-disabled builds. Run applicable automated native checks sequentially; record unverified human observations. |
| REQ-06 | Serial run followed by parallel execution of independent suites | Identical case outcomes; no concurrent use of shared resources | Compare logs, per-test working directories and execution intervals. |
| REQ-07 | S0, integrated pre-split revision and optimized revision | Comparable serial wall times, separate parallel result, case counts and explanation of added coverage or regressions | Use the same host, build settings and run procedure; separate build time from test time. |

Verify: Follow the revised testing guide from a clean build. Reconcile results against the S0 inventory and the last passing integrated revision.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-test-optimization/epic-test-optimization.md`, Requirements
- program — `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, Done when
- baseline — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s0-baseline/tickets/story-capture-the-green-desktop-baseline.md`, Verification
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, AD-18 and Test suites by responsibility
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Parity and verification proof
- acceptance — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Final test optimization
- testing — `TESTING.md`, Suites and commands; `REVIEW.md`, Always check

## Notes

- Decision (2026-12-31): The program owner accepted M1 (story 5.1), L2 (story 15.1), the G3 and T3 local gates and the joint desktop/CLI proof on revision `e77f252af61819f650cd461b1fbce2163a780b78` in the [program record](../../../../../program-chaos-simulation.md#notes). The optimization start gate is cleared; 4.1 may start and must repeat the joint proof on the optimized revision.
- Decision (2026-12-27): Retire the 9,374-line `src/space-view-test.cpp` as a test container. Moving all bodies to another file or including fragments into one translation unit fails REQ-02. Update `TESTING.md` and any affected command references with the split.
- Risk: high — a passing suite can conceal a lost assertion. A second reviewer checks the removal list against the original assertions and the retained independent expectations.
- Decision (2026-12-29): The owner waives separate human native observations for unattended execution. Run automated native and other gates; record this waiver and unverified human observations in the result before closure. A waiver is not a passed observation.
