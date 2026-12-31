---
epic: epic-gui-source-relocation
date: 2026-12-31
verdict: accepted
criteria: declared
headless: false
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# Move GUI sources without changing behavior — Retrospective

## Epic summary

- Ticket statuses: `5.1` "Relocate GUI sources with native parity" — `status: done`, `state: done` (1/1). `built`: none. `pending_tickets`: none.
- The story relocated the nine desktop production sources and four Qt test sources from `src/` to `src/gui/` with path-only include, CMake and `QFINDTESTDATA` updates, preserved launcher paths, `src/config.toml`, executable/probe locations, focused selectors and both DPR registrations, and updated architecture ownership paths, the guard fixture and the GUI guide.
- Delivery evidence: story commit `e753498`, operator confirmation `bf98c1a`, merged to `main` at `52cc640`; code candidate `b9753668`; orchestrator `[verify]` passed the full desktop suite 17/17 in 702.24 s (`ctest` log for `5.1-dev-1`); Qt-free selector 15/15 in 69.39 s; focused selectors 7/7 at DPR 1 and DPR 2; 12 sequential native xcb selectors passed; Tools-free build passed; guard fixtures 131/131 and local verification passed; baseline recovery rehearsal passed. Human native visual observations remain NOT VERIFIED under the owner waiver recorded in the result.
- Review: one inline thorough pass (`blind-hunter`, `edge-case-hunter`, `verification-gap`, `intent-alignment`, `repo-rules`), 7 findings (all low), 6 patched in `b9753668`, 1 deferred (`tests/architecture/isolation_matrix.py` stale legacy root-source branch/comment, DW-6) and later resolved by the sweep commit `dc83a8a`; `followup_review_recommended: false`. The awaiting-operator park skipped the separate orchestrator review session.
- Run `20261231-144230-2105` (`chaos-gui` worktree): one dev session, 5.1-dev-1, 4,140,053 weighted tokens (30,579,835 raw), 2065 s; crossed the 4M per-session warning cap mid-session. The run started by pausing on the previous epic's unrecorded closure (`epic-g3-cleanup`) before `5.1` could start.
- Sources checked: [epic](epic-gui-source-relocation.md), [story and verification](tickets/story-relocate-gui-sources-with-native-parity.md), [result receipt and review triage](tickets/story-relocate-gui-sources-with-native-parity-result.md), [deferred-work ledger](../deferred-work.md), previous [G3 retrospective](../epic-g3-cleanup/epic-g3-cleanup-retrospective.md), `PROPOSALS.md`, `AGENTS.md`, `REVIEW.md`, `TESTING.md`, `tests/gui/TESTING.md`, `tests/architecture/inventory.md`, commits `15ce410`, `e753498`, `bf98c1a`, `dc83a8a`, `52cc640`, `368911d`, `51bdedd`, and the bmad-loop run `20261231-144230-2105` journal, ATTENTION file, task logs and verify logs.

## Environment improvements

1. **Applied — epic retrospectives run on `main` right after the merge, with direct edits.** This retrospective ran on `main` after `52cc640`; its accepted edits landed directly in `AGENTS.md`, `REVIEW.md` and `TESTING.md` without `PROPOSALS.md` entries. 5.1's two path proposals existed only because the feature branch could not edit root docs, and were adjudicated only after the merge (`368911d`, `51bdedd`), so the branch that lived with the stale paths could not fix them in place. Added the rule to `AGENTS.md`: run the epic retrospective on `main` immediately after the feature branch merges, before the next story starts. Source: `51bdedd`; `PROPOSALS.md`; `AGENTS.md` Running and verifying.
2. **Applied — reviewer noise rule for dated historical receipts in `tests/architecture/inventory.md`.** 4 of the 7 low findings in the 5.1 inline review were pre-M1 `src/` paths inside dated historical receipts (G2, G3, P3 sections). The story resolved them with one historical-layout note at the start of the current violation inventory (`b9753668`) instead of rewriting history. Added a `REVIEW.md` Always-check line: dated historical receipts keep the paths of their date and are not path drift when a current-layout note covers them. Source: 5.1 result Review Triage Log; `tests/architecture/inventory.md`; `REVIEW.md`.
3. **Applied — record per-action outcomes under Operator Confirmation.** The story parked at `awaiting-operator` with two concrete actions (Integration approval of the shared architecture paths on candidate `b9753668`, and a separate human reviewer audit of the relocation diff, focused selectors and rehearsal). Commit `bf98c1a` (`bmad-loop confirm 5.1`) advanced the story with only the tool's boilerplate "external actions this story owed were carried out" line; the decision and audit outcome were not written into the receipt. Added an `AGENTS.md` line requiring each `operator_actions` item's outcome with evidence under Operator Confirmation before `bmad-loop confirm`. Source: 5.1 result Operator Confirmation in `bf98c1a`.
4. **Applied — pruned growing run-time enumeration in `TESTING.md`.** The full-desktop-suite line listed four previous durations (606.66 s, 615.97 s, 685.56 s, 777.82 s) that churn on every epic and already omitted the 5.1 run (702.24 s); kept the 10–13 minute range. Source: `TESTING.md` Suites and commands; 5.1 verify log.
5. **Proposed (operational) — the previous epic's closure blocks the next epic's loop start.** The run paused before `5.1` with `awaiting-closure: every ticket of epic-g3-cleanup is done; close epic-g3-cleanup so 5.1 can start`, requiring a manual closure and `bmad-loop resume`. This is expected under the per-epic gate; closing the epic on `main` before starting the next loop run avoids the extra pause. Source: run `20261231-144230-2105` ATTENTION and journal `run-paused`/`run-resume`.

## Optional code follow-ups

- None; DW-6 (`tests/architecture/isolation_matrix.py` legacy root-source copy branch/comment) was resolved by `dc83a8a`.

## Verdict

**accepted** against declared criteria (`REQ-01`–`REQ-06`, `INV-1`–`INV-3`, declared `Done when`). The single ticket is `done`, no `pending_tickets` remain, and the automated clean-build, launch, config, probe, DPR 1/DPR 2, native-selector, Tools-free and architecture-graph checks pass on the delivered code; the human native observation waiver is recorded and its unverified status is not counted as a pass. The story-owed operator actions were confirmed out of band (`bf98c1a`); the new `AGENTS.md` rule asks for their outcomes to be recorded with evidence next time.
