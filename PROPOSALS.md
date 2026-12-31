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

- **feature/gui 5.1 (relocate GUI sources with native parity)** — Update the central-index GUI path references from `src/main.cpp`, `src/space-view-test.cpp`, `src/session-*.cpp` to `src/gui/main.cpp`, `src/gui/space-view-test.cpp` and `src/gui/session-*.cpp` throughout the desktop suite roster, GUI guide entry, test-file layout, ownership/hotspot map and conventions. Evidence: story 5.1 moved the nine production desktop sources and four Qt test sources into `src/gui/` with only path-only include/CMake/test-data updates; `tests/gui/TESTING.md` now documents the relocated owned paths while launcher scripts and `src/config.toml` stay in `src/`.

## REVIEW.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## `_bmad/custom/rules.toml` proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

## Other proposals

<!-- New or unlisted file: append pending entries here as: `- **<branch/ticket>** — <new file or unlisted target, proposed change + evidence>.` -->

- **feature/gui 5.1 (relocate GUI sources with native parity)** — `tests/simulation/TESTING.md` line 93 still names `src/space-view-test.cpp` as the location of the retained Qt legacy adapter checks (`geometryDesktopHelperForwardsCore`, `roleAdapterColorMapping`, `startupDecoderLegacyParity`, `startupDecoderProbeWiring`); update that GUI-owned path reference to `src/gui/space-view-test.cpp` on `main` (the Simulation guide is not edited from this GUI feature branch). Evidence: story 5.1 relocated `space-view-test.cpp` into `src/gui/` and updated `tests/gui/TESTING.md` and the architecture allowlist paths accordingly.
