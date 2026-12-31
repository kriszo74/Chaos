---
id: 1
type: story
title: "Remove legacy writers after parity"
parent: "epic-g3-cleanup"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-05"]
invariants: ["INV-1", "INV-2", "INV-3"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg", "_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg"]
after: ["epic-g2-presentation"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Remove legacy writers after parity

## Description

Replace synthetic write access with isolated fixtures and remove obsolete desktop bridges after recovery proof. Run the applicable automated native GUI checks.

## Requirements

- **REQ-01 — Fixtures:** The tests shall construct synthetic views or fresh sessions without changing a live run behind the session.
- **REQ-02 — Removal:** The GUI shall remove legacy frame and phase writers and all direct production simulation API access.
- **REQ-03 — Caller search:** The owner shall verify zero remaining production callers before removing an adapter.
- **REQ-04 — Recovery:** The owner shall rehearse the prior green revision before each removal.
- **REQ-05 — Gates:** The owner shall pass the fresh dependency, desktop, behavior and native gates.

## Invariants & Boundaries

- Binding invariants: `INV-1` view, `INV-2` ownership, `INV-3` controls.
- Must preserve the existing probe and Qt integration tests.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-05 | S0 inventory after fixture migration | Every desktop check still runs; candidate duplicates remain until joint G3/T3 proof and the final optimization story | Record current case names, focused commands, fixture changes and overlap candidates. Verify probe location, config lookup and both DPR registrations. |
| REQ-01, REQ-02, REQ-03 | Synthetic tests and production include/link search | Fixtures isolated; no legacy writer or direct production simulation API access | Search all production callers and inspect target graph. |
| REQ-02, REQ-03, REQ-05 | GUI production target with Tools disabled; direct Simulation include, declaration, qualified use, call or link | Tools-free desktop builds; every new direct access is rejected and all temporary production exceptions have expired | Run clean builds, guard negative fixtures and the full production caller search. |
| REQ-04, REQ-05 | Fresh previous-green checkout, desktop and native gate | Recovery rehearsal and all automated behavior gates pass | Run applicable automated native checks sequentially; record unverified human observations. |
| INV-1, INV-2, INV-3 | All run phases after bridge removal | Orthographic view with no shadows; session is the only run writer; camera and zoom remain usable | Native and lifecycle contract tests. |

Verify: Run final desktop, native and Qt-free gates. The program owns the later joint comparison.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-gui/tickets/epic-g3-cleanup/epic-g3-cleanup.md`, Requirements
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase.md`
- design — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-alternating-existence.md`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-source-preview-states.svg`
- visual — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/ux-resolution-increase-states.svg`
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Design paradigm and boundaries

## Notes

- Risk: high — removing a live bridge too early can break desktop behavior. Extra check: a separate reviewer audits the no-caller search and recovery evidence before removal.
- Decision (2026-12-29): The owner waives separate human native observations, including during recovery rehearsal, for unattended execution. Run automated native and other gates; record this waiver and unverified human observations in the result before closure. A waiver is not a passed observation.
