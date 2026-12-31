---
id: 1
type: story
title: "Detect incomplete isolation results"
parent: "epic-architecture-hardening"
covers: ["REQ-01", "REQ-02", "REQ-03", "REQ-04", "REQ-12"]
invariants: ["INV-1", "INV-2", "INV-3", "INV-4", "INV-5"]
context: ["_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md", "_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md"]
after: ["epic-shared-migration-verification"]
refined: true
hitl: false
risk: medium
model: "GPT-6.1 Terra (openai/gpt-6.1-terra)"
---

# Detect incomplete isolation results

## Description

The integrator needs actual per-case isolation results rather than a passing CTest exit code or a count of registered names. Prevent the audited false pass while preserving the existing five isolated build rows.

## Requirements

- **REQ-01 — Missing:** IF an expected isolation case has no outcome, THEN the isolation matrix shall fail that row.
- **REQ-02 — Skipped:** IF an expected isolation case is skipped, THEN the isolation matrix shall fail that row.
- **REQ-02 — Disabled:** IF an expected isolation case is disabled, THEN the isolation matrix shall fail that row.
- **REQ-03 — Duplicate:** IF an expected isolation case has multiple outcomes, THEN the isolation matrix shall fail that row.
- **REQ-04 — Success:** WHEN all expected isolation cases pass exactly once, the isolation matrix shall report the verified passing count.
- **REQ-12 — Regression:** The isolation fixtures shall reproduce the audited skipped-case false pass and verify that it fails.

## Invariants & Boundaries

- Binding invariants: `INV-1`–`INV-5` — existing simulation and viewer behavior.
- Preserve the current per-row dependency closures, exact registered rosters, test-off builds, environment isolation and failure propagation.

## Verification

| Case / ID | Input / condition | Expected output | Check |
| --- | --- | --- | --- |
| REQ-01–03, REQ-12 | Skipped, disabled, missing and duplicated results, including the audit's CTest skip-return-code reproduction | Each case fails with a diagnostic identifying the row and case | Negative fixtures |
| REQ-04 | Every expected case passes once | Successful row reports the observed count | Positive fixture and five-row matrix |
| REQ-01–04 | Failed case or malformed/unreadable result | Row fails; it cannot report success from a zero exit or roster alone | Failure fixtures |

Verify: `python3 tests/architecture/test_guards.py --root .`, followed by `tests/architecture/run-isolation-matrix.sh`; retain per-case outcome evidence for the final candidate.

## References

- parent — `_bmad-output/program-chaos-simulation/tickets/initiative-chaos-simulation/tickets/epic-architecture-hardening/epic-architecture-hardening.md`, Requirements
- audit — `_bmad-output/program-chaos-simulation/architecture-audit-8b0b0ba.md`, finding 2
- architecture — `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md`, Automated boundary checks

## Notes

- Risk: medium; a false pass can admit an unverified architecture boundary.
- Trusted task scope must enumerate all code, test, scope record, result, deferred-work and operator bookkeeping paths before implementation. Follow `TESTING.md` and `AGENTS.md` for the one full desktop run and clean-candidate integration sequence.
