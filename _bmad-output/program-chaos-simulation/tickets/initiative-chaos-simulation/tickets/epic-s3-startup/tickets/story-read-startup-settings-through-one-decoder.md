---
id: 1
type: story
title: "Read startup settings through one decoder"
parent: "epic-s3-startup"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04"]
invariants: ["INV-2", "INV-4"]
context: ["_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md", "_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md"]
after: ["epic-s2-roles"]
refined: true
hitl: false
risk: high
model: "GPT-6.1 Terra (openai/gpt-6.1-terra); GPT-6.3 Astra (openai/gpt-6.3-astra)"
---
# Read startup settings through one decoder

## Description

Preserve all seven startup keys while removing file I/O and Qt from the decoding rules.

## Requirements

- **REQ-01 — Decode:** The decoder shall apply the per-setting validity and fallback rules in the architecture.
- **REQ-02 — Read error:** IF the input read fails, THEN the decoder shall discard partial bytes and return all fallback values.
- **REQ-03 — Consumers:** The app and probe shall use the same decoder on one startup read.
- **REQ-04 — Compatibility:** The owner shall retain the test wrappers until their consumers migrate.

## Invariants & Boundaries

- Binding invariants: `INV-2` motion, `INV-4` held endpoint.
- Must not write startup config or persist AV or palette.

## Verification

| Case / ID | Input / Condition | Expected Observable Output | Check Method |
| --- | --- | --- | --- |
| REQ-01, REQ-02, REQ-03 | S0 configuration inventory | The standalone decoder suite owns byte parsing and fallback combinations; probe tests cover file lookup, startup wiring and process reset | Map S0 cases to both paths. Run decoder tests without Qt or ambient files. |
| REQ-01, REQ-04 | Shipped, missing, malformed, duplicate and quoted keys; 1.0, 01 and resolution 02; one invalid and one independent valid setting together | Five legacy reader results agree exactly; the valid unrelated setting retains its value and only the invalid setting or documented alternation group falls back | Run startup gate. |
| REQ-02 | Read error with partial bytes | All fallbacks, no partial values | Decoder contract test. |
| REQ-03 | Two fresh probe processes | AV and palette reset; supplied config applies | Run session gate and desktop gate. |

Verify: Run startup, session, Qt-free and desktop gates from the migration plan.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-s3-startup/epic-s3-startup.md`, Requirements
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Startup configuration

## Notes

- Risk: high — decoding errors silently change experiments. Extra check: a separate reviewer audits decoder diagnostics and rehearses switching both consumers back to the legacy readers.
