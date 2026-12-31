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
- **feature/tools — epic-t2-scenarios / story 2.1** — Prune duplicated implementation and gate detail from the `Running and verifying` section: compress the `CHAOS_BUILD_GUI`/`CHAOS_BUILD_TOOLS` explanation and the module-boundary/T2 API paragraph to one-line pointers to `TESTING.md` and `tests/tools/TESTING.md` (moving T2 API/format detail to the Tools guide and build/gate detail to `TESTING.md`), while preserving the merge's operational rules (orchestrator `[verify]` ownership, trusted-scope bookkeeping paths, human testing handoff). Evidence: T1 retrospective already proposed pruning the duplicated gate/option detail (`epic-t1-headless-retrospective.md` lines 56–64); T2 had to edit `AGENTS.md`, `TESTING.md`, `tests/tools/TESTING.md` and `tests/architecture/inventory.md` together (commit `443f1c2`: 6/21/38/89 lines) and review fixed full-desktop duration drift (`story-replay-and-compare-bounded-scenarios-result.md` line 135); merge `62eb139` again synchronized the full-desktop/orchestrator rule in both `AGENTS.md` and `TESTING.md`.

## TESTING.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## REVIEW.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->
- **feature/tools — epic-t2-scenarios / story 2.1** — Add this `Always check` bullet for CLI/JSON adapter changes: `- For CLI/JSON adapters, verify every typed report field is serialized and covered by the report contract fixture, stdout write/flush failures produce the documented stderr diagnostic and exit code, and untrusted JSON is bounded before allocation (depth/bytes/array limits, linear duplicate-key checks).` Evidence: T1 retrospective already proposed a CLI/report boundary checklist (`epic-t1-headless-retrospective.md` lines 29–40); T2 review hit the same boundary classes — missing `output: write-error` diagnostic, omitted command `framesAdvanced` serialization, missing JSON nesting/file-size limits, late array-limit checks and quadratic duplicate-key scanning (`story-replay-and-compare-bounded-scenarios-result.md` lines 124–126, 141, 163, 171, 174); `REVIEW.md` still has only GUI/popup and suite-roster checks (lines 7–12), while `tests/tools/report-schema.json` now provides the machine-readable report contract for the automated half.

## `_bmad/custom/rules.toml` proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## Other proposals

<!-- New or unlisted file: append pending entries here as: `- **<branch/ticket>** — <new file or unlisted target, proposed change + evidence>.` -->
