---
id: 1
type: story
title: "Publish authoritative parameter definitions"
parent: epic-parameter-definitions
covers: [REQ-01, REQ-02, REQ-03, REQ-04, REQ-05, REQ-06]
invariants: [INV-2, INV-3, INV-4]
context: [_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md]
after: [epic-shared-migration-verification]
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Publish authoritative parameter definitions

## Description

Tools can discover Simulation-owned parameter definitions consistent with startup and validation rules.

## Requirements

- **REQ-01 — Query:** Simulation shall expose parameter definitions through its operational API.
- **REQ-02 — Key:** Each definition shall provide a stable key.
- **REQ-02 — Catalogue:** Each definition shall provide its catalogue version.
- **REQ-02 — Type:** Each definition shall provide its type.
- **REQ-02 — Unit:** Each definition shall provide its unit.
- **REQ-02 — Domain:** Each definition shall provide its domain.
- **REQ-02 — Scope:** Each definition shall identify its scope.
- **REQ-03 — Shipped:** Each applicable definition shall identify its shipped value.
- **REQ-03 — Fallback:** Each applicable definition shall identify its fallback.
- **REQ-04 — Validation:** The definitions shall match the existing domain validation rules.
- **REQ-04 — Startup:** The definitions shall match the existing independent startup fallback behavior.
- **REQ-05 — I/O:** The definition query shall perform no I/O.
- **REQ-05 — Policy:** The definitions shall not introduce a second validation policy.
- **REQ-06 — Handoff:** The Simulation owner shall record the accepted revision and verification evidence for the T3 catalogue.

## Invariants & Boundaries

- Binding invariants: `INV-2` moving source, `INV-3` distance as delay, `INV-4` held endpoint.
- Tools owns labels and search. Do not expose definitions to GUI or change startup settings.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-03 | Independent typed consumer enumerates definitions | Stable keys, types, units, domains, scopes, catalogue version, shipped values and applicable fallbacks match the contract | Compile a public API reader and compare with independent examples. |
| REQ-03, REQ-04 | Shipped resolution 2, fallback 1, legal edits and fixed durations | Definitions agree with startup and validation outcomes without duplicating their implementation as the sole oracle | Run startup and validation suites with independent expected values. |
| REQ-02, REQ-03, REQ-04 | AV, resolution, alternation and fixed durations, pacing and complementary observation | Domains and scope match independent valid and invalid examples; fallback N=1 is valid at creation but rejected as a runtime resolution edit | Compare each required definition to independent decoder, validation and command examples, including finite nonnegative and invalid AV. |
| REQ-02, REQ-04 | `alternating_existence=true` with both durations `1` versus duration `0`; pacing `drop`/`slowdown` versus an unknown value; complementary display `true`/`false` versus an invalid boolean | Definitions agree with valid and invalid settings and independent fallbacks in the startup contract | Compare independent examples with the architecture's Startup configuration table and the decoder's observed outcomes. |
| REQ-05 | Definition query in a Qt-free isolated process | Definitions are returned with no I/O attempt | Instrument I/O attempts during the query and inspect dependencies; fail on any attempt. |
| REQ-06 | Accepted definition candidate | T3 receives the revision, commands and results | Record the handoff receipt; T1, T2 and GUI remain independent. |
| INV-2, INV-3, INV-4 | Existing S4 reference matrix | Source, shell geometry and held endpoint remain unchanged | Run independent S4 checks. |

Verify: Run D1 and the applicable Simulation, Qt-free and desktop gates in the migration plan.

## References

- parent — _bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-parameter-definitions/epic-parameter-definitions.md
- architecture — _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md, Simulation API and time
- migration — _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md, Independent follow-ups

## Notes

- Risk: medium — stale definitions can mislead experiment validation. A separate reviewer compares metadata with independent startup and validation examples.
