---
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Proposals

Feature branches never edit `AGENTS.md`, `TESTING.md`, `REVIEW.md` or `_bmad/custom/rules.toml`. Record proposed changes here; `main` adjudicates them with the owning agent and applies accepted edits only on `main`. Use the `Other` section for a new or unlisted file.

## Rules

- On a feature branch, append one entry under the matching target section; use `Other` for a new or unlisted file. Do not edit the target document.
- One entry per proposed change: state the exact change or wording, the evidence or trigger (ticket, path, observed mistake, command), and the source branch/ticket.
- Do not delete or rewrite existing entries; only `main` adjudication edits this file. Resolve merge conflicts by keeping every pending entry.
- On `main`, the owning agent below reviews each pending entry, applies accepted changes to the target document, and removes the entry in the same commit; record accepted and rejected decisions with reasons in that commit message. Unknown or conflicting proposals stay pending for the owner to settle.
- A proposal entry is not documentation: never cite `PROPOSALS.md` as the source of a suite roster, command or review rule until it is applied to the target document.

## Adjudication owners

| Target | Owner on `main` |
| --- | --- |
| `AGENTS.md` | `bmad-project-context` |
| `TESTING.md` | Integration |
| `REVIEW.md` | `bmad-retrospective` |
| `_bmad/custom/rules.toml` | `bmad-customize` |
| Other / new file | Main adjudicator chooses the owning agent for that file (for example `bmad-project-context`, `bmad-retrospective`, `bmad-customize`) |

## AGENTS.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->
- **feature/tools — epic-t2-scenarios / story 2.1** — Extend the trusted-scope bullet in `Running and verifying` to name `PROPOSALS.md` among the bookkeeping/policy paths listed up front. Replace the phrase "every orchestrator-owned bookkeeping path up front (`_bmad-output/**/deferred-work.md`, the story result file and `.bmad-loop/operator/<ticket>.json`)" with "every bookkeeping or policy path the story may touch up front (`_bmad-output/**/deferred-work.md`, the story result file, `.bmad-loop/operator/<ticket>.json` and `PROPOSALS.md` when root-doc or rules changes are proposed)". Evidence: `tests/architecture/scopes/2-1-replay-and-compare-bounded-scenarios.json` lists `AGENTS.md`/`TESTING.md` but not `PROPOSALS.md`, while `078fb1d` routes feature-branch root-doc changes to `PROPOSALS.md` and story 2.1's retro had to record its proposals there (`c758651`).

## TESTING.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## REVIEW.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## `_bmad/custom/rules.toml` proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->
- **feature/tools — epic-t2-scenarios / story 2.1** — Remove the hard-coded count from `bmad-build-auto-orchestrator-owned-desktop-gate`: change "(`ctest --test-dir build/space-view --output-on-failure`, 16 tests)" to "(`ctest --test-dir build/space-view --output-on-failure`, current roster in `TESTING.md`)". Evidence: story 2.1 added `chaos-tools-replay` (`443f1c2`), raising the roster to 15 Qt-free / 17 total (`TESTING.md:22,27`; T2 inventory receipt), while `_bmad/custom/rules.toml:78` still tells every `bmad-build-auto` session "16 tests".

## Other proposals

<!-- New or unlisted file: append pending entries here as: `- **<branch/ticket>** — <new file or unlisted target, proposed change + evidence>.` -->
- **feature/tools — epic-t2-scenarios / story 2.1** — `tests/simulation/TESTING.md:66` still says "all fourteen Qt-free suites during iteration" after `chaos-tools-replay` raised the roster to fifteen (`TESTING.md:22,28`). Replace the hard-coded count with a pointer to the central roster: `ctest --test-dir build/space-view -R '^chaos-' --output-on-failure` (the Qt-free suites registered in `TESTING.md` during iteration). Simulation owns the guide; same drift class as `tests/gui/TESTING.md` (G2 retro item 1).
