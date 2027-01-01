---
type: epic
title: "Optimize cross-module test coverage and execution"
parent: "initiative-gui"
covers: ["CAP-4"]
okrs: []
invariants: ["INV-1", "INV-2", "INV-3"]
sources: ["_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md", "_bmad-output/program-chaos-simulation/program-chaos-simulation.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
companions: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-gui-source-relocation"]
refined: true
status: done
risk: high
model: "GPT-6.3 Astra (openai/gpt-6.3-astra); GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Optimize cross-module test coverage and execution

## Description

Use the S0 inventory and the verified desktop and CLI comparison to split the legacy Qt suite and identify redundant checks.

## Outcome

Maintainers can run tests by module, topic or case and trace each retired check to a passing replacement.

## OKRs

Report measured changes. No test-count ratio or speed target is specified.

## Invariants

- **INV-1 — View:** The GUI shall use orthographic projection with shadows disabled.
- **INV-2 — Ownership:** The GUI shall send run changes through the interaction session.
- **INV-3 — Controls:** The viewer shall control camera and zoom in every run phase.

## Requirements

- **REQ-01 — Ownership:** The maintainer shall map every baseline behavior to a primary module and an executable check.
- **REQ-02 — Split:** The build shall compile tests in separate source files by module and topic.
- **REQ-03 — Selection:** The test runner shall support individual case selection after the split.
- **REQ-04 — Retention:** IF equivalent coverage is unproven, THEN the maintainer shall retain the original check.
- **REQ-05 — Scale:** The test runner shall execute scale-independent rule suites once per build configuration.
- **REQ-06 — Isolation:** The test runner shall permit concurrent execution only for suites with independent resources.
- **REQ-07 — Measurement:** The maintainer shall compare execution times and coverage against S0 and the integrated suite before optimization.

## Story Coverage Matrix

| Story | Requirements Covered | Binding Invariants | OKRs Moved |
| --- | --- | --- | --- |
| Optimize cross-module test coverage and execution | REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06, REQ-07 | INV-1, INV-2, INV-3 | - |

## Done when

- No source file collects the entire suite. Each module and each GUI topic runs independently.
- No baseline behavior is unmapped. Every retained overlap identifies a distinct failure or environment.
- Clean builds, focused selection, both Qt scale factors, native checks, G3, T3 and the joint desktop/CLI comparison pass on the same optimized revision. Serial and parallel results agree.
- The result records comparable timings and any regressions.

## Boundaries

- Non-goal: changing application behavior, tolerances, contracts or scenario limits.
- Touch points: S0 inventory and simulation rules — `initiative-chaos-simulation`; session replay — `initiative-interaction-engine`; CLI and storage — `initiative-tools`; independent model boundary — `initiative-source-interaction`.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/initiative-gui.md`, CAP-4
- program — `_bmad-output/program-chaos-simulation/program-chaos-simulation.md`, Done when
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, AD-18 and Test suites by responsibility
- migration — `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md`, Parity and verification proof

## Notes

- Decision (2026-12-27): The author approved one final story. G3 supplies the final desktop fixtures. The program owner records the joint result on the same revision as both G3 and T3 checks, then clears the entry and story gates. Neither local epic waits on this work.
- Decision (2026-12-29): The owner waives separate human native observations for the story; automated native and other gates remain required. Record the waiver and unverified observations in the result before closure. The joint-proof prerequisites remain unchanged.
- Decision (2027-01-01): Closed with the owner's migration approval. The [post-merge verification](tickets/story-optimize-cross-module-test-coverage-and-execution-result.md#final-verification) resolves the evidence gaps in the [2026-12-31 rejection](epic-test-optimization-retrospective.md#verdict). The original verdict remains the record of that earlier run. All 125 baseline behaviors are mapped. On `7b060a7` both DPRs, focused selection, 15 native checks, G3, T3 and [joint replay](../../../../program-chaos-simulation.md#five-module-migration-acceptance) passed. Serial and parallel runs agreed on 25/25 cases with zero skips. The result explains the 3.2% increase in serial time versus the integrated revision. REQ-01 through REQ-07, INV-1 through INV-3 and the completion criteria are satisfied under the existing human observation waiver.
