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

## TESTING.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

- **feature/gui ticket 3.1** — Update the central GUI/conventions notes that still describe the G2 legacy synthetic branch and `run-controls.h` legacy phase wording. The G3 code removes the legacy frame/phase/preview/AV/resolution/alternating/complementary writers, reduces `EmissionClock` to `EmissionClock::open`/`SessionDriver`, removes the `space-view -> chaos-simulation` link, and migrates desktop tests to fresh-session fixtures with test-local oracles while keeping all pre-existing selectors, both DPR registrations, probe/config lookup and popup/accessibility/rendering assertions. Evidence: `src/emission.h`, `src/space-view.h`, `src/gui/CMakeLists.txt`, `src/space-view-test.cpp`, `tests/architecture/allowlist.json` and the G3 story result.

## REVIEW.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## `_bmad/custom/rules.toml` proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## Other proposals

<!-- New or unlisted file: append pending entries here as: `- **<branch/ticket>** — <new file or unlisted target, proposed change + evidence>.` -->
