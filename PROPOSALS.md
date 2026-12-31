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

- **feature/gui ticket 3.1 retro** — Delete the growing "recent recorded runs 615.97 s, 685.56 s and 777.82 s" enumeration from the `AGENTS.md` "Running and verifying" section, keeping only the 10–13 minute range and 600000 ms timeout. Evidence: the 3.1 orchestrator verify run took 616.10 s (loop run `20261231-125355-1528` verify log `verify-3.1-dev-1-1-1.stdout.log`), so the enumerated list churns every epic without changing the rule.

## TESTING.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

- **feature/gui ticket 3.1** — Update the central GUI/conventions notes that still describe the G2 legacy synthetic branch and `run-controls.h` legacy phase wording. The G3 code removes the legacy frame/phase/preview/AV/resolution/alternating/complementary writers, reduces `EmissionClock` to `EmissionClock::open`/`SessionDriver`, removes the `space-view -> chaos-simulation` link, and migrates desktop tests to fresh-session fixtures with test-local oracles while keeping all pre-existing selectors, both DPR registrations, probe/config lookup and popup/accessibility/rendering assertions. Evidence: `src/emission.h`, `src/space-view.h`, `src/gui/CMakeLists.txt`, `src/space-view-test.cpp`, `tests/architecture/allowlist.json` and the G3 story result.

## REVIEW.md proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

- **feature/gui ticket 3.1 retro** — Add a `REVIEW.md` Always-check rule: tests must assert production behavior against literal expected values or independently derived formulas, never against the same production helper, getter or parser under test; test fixtures must not replace or steal a session driver attached by production code, and must reset gesture, cursor and popup state on invalid or cancelled input. Evidence: 3.1 review triage (self-referential `roleAdapterColorMapping`, oracle-only geometry/startup checks in `geometryDesktopHelperForwardsCore` and `startupDecoderLegacyParity`, `FixtureView` stale-driver tracking and `setResolution(1)` detaching an attached `EmissionClock` driver, stale cursor/gesture state), 13+ of 29 findings in one class; story result Review Triage Log.

## `_bmad/custom/rules.toml` proposals

<!-- Append pending entries here as: `- **<branch/ticket>** — <proposed change + evidence>.` -->

- **feature/gui ticket 3.1 retro** — Add a `_bmad/custom/rules.toml` persistent fact for `bmad-loop`: when `bmad-loop confirm` records an Operator Confirmation that resolves listed deferred-work entries, mark or close those entries in the story/initiative `deferred-work.md` ledger in the same confirmation flow (or list them for the PO to close) so resolved items do not stay `open`. Evidence: DW-5 is still `status: open` in `_bmad-output/program-chaos-simulation/tickets/initiative-gui/deferred-work.md` although commit `302320e` Operator Confirmation says the Integration decision and reviewer audit were carried out; DW-1 was already flagged stale by the G2 retrospective and is still open.
- **feature/gui ticket 3.1 retro** — Add a `_bmad/custom/rules.toml` persistent fact for `bmad-loop`: when an awaiting-operator result sets `followup_review_recommended: true` or the story requires a separate reviewer audit, record in the confirmation/closure receipt whether that follow-up review or audit ran and its commit/result; do not let `bmad-loop confirm` silently skip a recommended follow-up review. Evidence: loop run `20261231-125355-1528` journal `review-skipped-awaiting-operator` and ATTENTION note ("after confirming, re-run the build skill on the spec for that pass"); 3.1 result `followup_review_recommended: true`; commit `302320e` confirmed the story without recording a follow-up review pass.

## Other proposals

<!-- New or unlisted file: append pending entries here as: `- **<branch/ticket>** — <new file or unlisted target, proposed change + evidence>.` -->
