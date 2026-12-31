---
title: 'Refresh post-P3 module layout in architecture spine and migration plan'
type: chore
ticket: ''
created: '2026-12-31'
status: built
baseline_revision: '0b97810188c8a219f0e9c8a4544f9def15905e4a'
route: 'oneshot'
route_source: 'auto'
risk: 'low'
review: 'quick'
review_source: 'pinned'
lenses_ran: [quick]
review_loop_iteration: 0
followup_review_recommended: false
context:
  - '_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md'
  - '_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md'
warnings: []
deferred: []
model: 'DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)'
---

<intent-contract>

## Intent

**Problem:** The frozen architecture spine and migration plan still claim that Simulation and Interaction export all of `src/` and link to removed pre-P2/P3 header paths.

**Approach:** Update only the stale export/include-root and Interaction/Simulation header-path claims to the post-P3 module layout, refresh both documents' `updated` and `inspected_revision` metadata, and leave design decisions and historical records intact.

</intent-contract>

## Implementation Notes

Oneshot route because this is a small documentation-only correction to two prompt-selected files plus their link targets.

- Updated the architecture spine's post-P3 export/include-root table, value-root contract paragraph, and Simulation/Interaction contract-index links to the relocated public/value headers and `internal/` implementation files.
- Updated the migration plan's post-P3 current-wiring row, P2 value-root example, and refreshed both documents' `updated` and `inspected_revision` metadata while leaving design decisions and historical receipts unchanged.
- No production code, tests, architecture allowlist, or deferred-work ledger changed.

## Plan Change Log

## Review Triage Log

### 2026-12-31 — Review pass
- verdicts: 0 findings — high 0, medium 0, low 0, false 0, maybe-false 0
- findings:

### 2026-12-31 — Review pass
- verdicts: 0 findings — high 0, medium 0, low 0, false 0, maybe-false 0
- findings:

## Verification

**Commands:**
- `! grep -nE 'export the entire `src/`|export all of `src/`|src/interaction/(session|input|camera)\.(h|cpp)|src/simulation/(geometry|roles|schedule|simulation|snapshot|startup)\.h' _bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md _bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md` -- expected: no stale export or header-path claims
- `python3 -c "import pathlib,re; docs=[pathlib.Path('_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md'),pathlib.Path('_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md')]; bad=[(str(d),m.group(1)) for d in docs for m in re.finditer(r'\[[^\]]+\]\(([^)]+)\)',d.read_text()) if m.group(1).split('#')[0] and not m.group(1).startswith(('http','#','mailto:')) and not (d.parent/m.group(1).split('#')[0]).resolve().exists() and 'bmad-maintenance.md' not in m.group(1)]; print(bad); raise SystemExit(bool(bad))"` -- expected: `[]`, exit 0
- `git diff --check` -- expected: no output

## Auto Run Result

Status: built

- Summary of implemented change: Refreshed the post-P3 module-layout claims in the frozen architecture spine and migration plan, including export/include-root tables, value-root contract text, relocated Simulation/Interaction header links, and both documents' `updated` and `inspected_revision` metadata. No production code, tests, architecture allowlist, or deferred-work ledger changed.
- Files changed:
  - `_bmad-output/program-chaos-simulation/arch-spine-chaos-modules/arch-spine-chaos-modules.md` — post-P3 export/include-root table, value-root contract, and public/internal header links.
  - `_bmad-output/program-chaos-simulation/migration-plan-chaos-modules/migration-plan-chaos-modules.md` — post-P3 current-wiring row, P2 value-root example, and refreshed metadata.
  - `_bmad-output/program-chaos-simulation/tickets/initiative-interaction-engine/plan-dw-decision-dw-1-refresh-module-layout-docs.md` — this plan.
- Review findings breakdown: 0 findings total on the follow-up Quick review pass; 0 patches applied (high 0, medium 0, low 0); 0 deferred; 0 rejected.
- Follow-up review recommendation: false — follow-up pass patched no findings.
- Verification performed: stale-claim grep found no matches (exit 1 as expected); markdown link check printed `[]` and exited 0; `git diff --check` produced no output and exited 0.
- Residual risks: none; documentation-only change with no code impact.

