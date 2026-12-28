---
id: 1
type: story
title: "Guard architecture and task scope"
parent: epic-shared-migration-verification
covers: [REQ-01, REQ-02, REQ-06]
invariants: [INV-1, INV-2, INV-3, INV-4, INV-5]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md]
after: [epic-s4-simulation]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Guard architecture and task scope

## Description

Integration can detect forbidden architecture and out-of-scope changes using version-controlled checks and explicit exceptions.

## Requirements

- **REQ-01 — Policy:** The integration owner shall maintain one version-controlled allowlist for module paths, targets, direct edges, exports and temporary exceptions.
- **REQ-01 — Local invocation:** The integration owner shall provide version-controlled commands for each worktree's local verification.
- **REQ-01 — Integration invocation:** The integration owner shall provide a version-controlled required integration check for the integrated candidate.
- **REQ-01 — Isolation matrix:** The integration owner shall define the module-isolation matrix and its invocation.
- **REQ-01 — Inventory:** The integration owner shall record existing production bridges and named test-only exceptions with their owners and removal triggers.
- **REQ-02 — Links:** The graph check shall reject forbidden direct links.
- **REQ-02 — Cycles:** The graph check shall reject dependency cycles.
- **REQ-02 — Targets:** The graph check shall reject unknown production targets.
- **REQ-02 — Sources:** The graph check shall reject foreign implementation sources.
- **REQ-02 — Exports:** The graph check shall reject unapproved include roots and usage requirements.
- **REQ-02 — Qt:** The graph check shall reject Qt in a pure target.
- **REQ-02 — Direct includes:** The header check shall inspect direct includes against the approved boundary.
- **REQ-02 — Resolved includes:** The header check shall inspect compiler-resolved include paths, including symlinks and relative paths.
- **REQ-02 — Public closure:** The header check shall reject operational or private declarations in the shared value include closure.
- **REQ-02 — Internal closure:** The header check shall reject internal headers in every public header's include closure.
- **REQ-02 — References:** The header check shall reject forbidden qualified references and calls.
- **REQ-02 — Declarations:** The header check shall reject forbidden forward declarations.
- **REQ-02 — Committed scope:** The scope check shall compare committed changes with the approved base and trusted task scope.
- **REQ-02 — Local scope:** The scope check shall compare staged, unstaged and new paths with the trusted task scope.
- **REQ-02 — Destructive scope:** The scope check shall examine deletions and both sides of renames.
- **REQ-02 — Exceptions:** The checks shall reject unapproved, expired or unused exceptions.
- **REQ-02 — Fixtures:** The owner shall prove all positive and negative checker fixtures specified by the migration plan.
- **REQ-06 — Failure:** IF a required fixture unexpectedly passes or a required guard fails, THEN the integration owner shall keep T1 and G1 blocked.
- **REQ-06 — Exception failure:** IF an exception is unapproved, expired or unused, THEN the integration owner shall keep T1 and G1 blocked.

## Invariants & Boundaries

- Binding invariants: `INV-1`, `INV-2`, `INV-3`, `INV-4`, `INV-5`.
- P1 records existing violations and identifies their P2–P3 corrections; it does not broaden permissions or switch the live desktop writer.
- Integration owns shared verification policy and root registration; module owners approve their scoped exceptions.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02 | Current graph, exports and a self-contained legal `FrameView` reader fixture | Existing bridges and test-only consumers are inventoried; the positive fixture compiles without requiring the future P3 façade | Run the configured checks; record current violations and assigned corrections. P3 and P4 separately prove the real isolated façade reader. |
| REQ-02 | Forbidden link, cycle, GUI Simulation value import, transitive operation leak, relative internal include, reverse model edge, Qt in a pure target, hidden forward declaration and missing required suite | Every illegal fixture is rejected with target, source, resolved destination and rule | Run each negative checker fixture under `tests/architecture/`; a false pass blocks promotion. |
| REQ-02 | Forbidden edit, deletion and rename; assigned test and result | Unauthorized paths are rejected; assigned paths are accepted | Compare the trusted scope against committed, staged, unstaged and new paths including both rename sides. |
| REQ-01, REQ-02, REQ-06 | Unapproved, expired and unused exceptions | Each exception is rejected; both starts stay blocked | Run independent negative fixtures and inspect the T1 and G1 gates. |
| REQ-02 | A public header indirectly includes an internal header | The public-header closure check rejects the consumer | Compile the independent negative fixture and inspect the resolved include closure. |
| REQ-01 | Local worktree and integrated candidate | The tracked invocations execute the checks and isolation matrix for the candidate revision | Inspect the version-controlled entry points and record both runs; no existing CI workflow is assumed. |
| REQ-06 | Failed or unavailable required gate | T1 and G1 remain blocked | Record the failing fixture and verify both entries retain their P4 gate. |

Verify: Run the migration plan's boundary and file guards and the applicable desktop and Qt-free gates on the candidate revision.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-shared-migration-verification/epic-shared-migration-verification.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Automated boundary checks and Parallel development and write protection
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Boundary and file guards and Shared prerequisites

## Notes

- Decision (2026-12-28): P1 and P2 may be staged together if existing broad exports prevent a clean initial scan. Passing checker fixtures and an inventory assigning existing violations to P2–P3 allow P2 to proceed; neither T1 nor G1 is released before the full P4 pass.
- Risk: high — a checker that trusts a worker-controlled policy or misses resolved dependencies can silently permit unauthorized changes. A separate reviewer verifies negative fixtures and the exception inventory.
