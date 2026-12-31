---
epic: epic-t2-scenarios
date: 2026-12-31
verdict: accepted
criteria: declared
headless: true
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# T2 — Verify repeatable scenarios — Retrospective

## Epic summary

- Ticket statuses: `2.1` "Replay and compare bounded scenarios" — `status: done`, `state: done` (1/1).
- Rows in `built`: none. `pending_tickets`: none.
- Declared criteria: epic `REQ-01`–`REQ-07`, `INV-1`/`INV-2` and `Done when` (reference, failure injection, independent endpoint matrix, case isolation and both limit boundaries pass; direct typed callers and the CLI agree). The story verification table and receipt cover all seven requirements and both invariants.
- Evidence: delivery commit `443f1c2` (19 files, +6424/-88), story result receipt `tickets/story-replay-and-compare-bounded-scenarios-result.md` (initial implementation, three review passes, final verification), `tests/architecture/inventory.md` T2 receipt lines 646–712 (Qt-free 15/15, integration/isolation rows, testing-off smoke, desktop 17/17), and loop journal/logs for `2.1-dev-1` and `2.1-review-1` (two review passes reported 28 + 36 findings: 21 + 24 patched, 1 medium carried, 0 deferred).
- Post-merge reassessment: `62eb139` merged `main` into `feature/tools` after this retrospective was recorded. The merge brought orchestrator verification ownership, trusted-scope bookkeeping, portable handoff and guard updates into `AGENTS.md`/`TESTING.md`, but left `REVIEW.md`, `tests/tools/TESTING.md` and the Tools report serialization unchanged. Proposal 1 is now implemented in `67ca7b0`; proposals 2 and 3 are recorded in `PROPOSALS.md` for `main` adjudication under the feature-branch policy (`078fb1d`), and ticket `2.1` remains `status: done`, `state: done` (1/1, `pending_tickets`: none).
- Sources checked: `tickets.py status epic-t2-scenarios`; epic, story, result and `.memlog.md`; `initiative-tools.md`; `AGENTS.md`; `REVIEW.md`; `TESTING.md`; `tests/tools/TESTING.md`; `tests/architecture/{allowlist.json,isolation-matrix.json,inventory.md,scopes/2-1-replay-and-compare-bounded-scenarios.json}`; `git log --stat 6ba8de7..HEAD`; `git show 443f1c2`; post-merge commits `62eb139`, `6bed8c8`, `9499829`, `078fb1d`, `67ca7b0` and `git diff 752a0b7..HEAD -- REVIEW.md tests/tools/TESTING.md`; `PROPOSALS.md`; `.bmad-loop/runs/20261229-224117-27d4/{journal.jsonl,logs/2.1-dev-1.log,logs/2.1-review-1.log,tasks/2.1-*}`; T1 retrospective.

## Environment improvements (ranked, cited, applied or proposed)

1. **Add an automated report-contract check for the CLI JSON output** — Applied in `67ca7b0`.
   T2 review found that command `framesAdvanced` was populated in the typed result but omitted from the serialized report, and the subset parity helper hid the mismatch (result receipt line 125 and triage lines 138, 176; `tests/tools/cli-test.cpp` helper now checks it explicitly at lines 822–845). The report contract is currently a long prose schema in `tests/tools/TESTING.md` line 30. Add a checked-in machine-readable key/field fixture (or schema-like JSON fixture using the test suite's existing JSON parser) for T1/T2 reports and make `cli-test` validate every produced report's complete field set against it, so a new or renamed typed field cannot drift silently. Link the fixture from `tests/tools/TESTING.md` instead of duplicating the full schema only in prose.

2. **Add a CLI/JSON adapter boundary checklist to `REVIEW.md`** — Recorded in `PROPOSALS.md` (pending `main` adjudication).
   This was already proposed by the T1 retrospective (`epic-t1-headless-retrospective.md` lines 29–40) but `REVIEW.md` still contains only GUI/popup and suite-roster checks (lines 7–12). T2 hit the same boundary class again: scenario output failure exited 2 without a stderr diagnostic, JSON nesting/file-size limits were missing, array limits were checked only after decoding, and duplicate-key scanning was quadratic (result receipt lines 124–126, 141, 163, 171, 174). Add concise `Always check` bullets for CLI/JSON adapters: serialize every typed report field, map write/flush failures to the documented stderr diagnostic and exit 2, bound parser depth/bytes/array lengths before allocating, and avoid quadratic scans on untrusted input. Keep deterministic assertions in tests; the checklist guards new adapters such as T3 imports.

3. **Move T2 implementation and gate detail out of `AGENTS.md`** — Recorded in `PROPOSALS.md` (pending `main` adjudication); narrowed after the `62eb139` merge.
   The T1 retrospective already proposed pruning duplicated gate/option detail (lines 56–64), yet T2 still had to edit `AGENTS.md` alongside `TESTING.md`, `tests/tools/TESTING.md` and `tests/architecture/inventory.md` (commit `443f1c2` changed 6/21/38/89 lines respectively), and review fixed duration drift between the receipt and docs (result receipt line 135). `AGENTS.md` lines 46–57 still repeat build flags, module roots, suite counts, T2 API detail and commands maintained in `TESTING.md` and `tests/tools/TESTING.md`; the merge additionally synchronized the full-desktop/orchestrator rule in both `AGENTS.md` line 49 and `TESTING.md` line 27. Move the T2 API/keyword summary, build-flag detail and full gate procedure to the existing test guides; keep only non-obvious every-session pitfalls and one-line pointers in `AGENTS.md`, and preserve the merge's operational rules (orchestrator `[verify]` ownership, trusted-scope bookkeeping paths and human testing handoff) rather than pruning those.

## Optional code follow-ups

- `bmad-agent-dev`: make scenario-batch decoding bounded before tree materialization (tokenizing/streaming parser or a library-level byte cap), so `decodeScenarioBatch` rejects oversized input without allocating the full JSON tree; currently only the CLI enforces the 8 MiB cap (`cli/main.cpp` lines 605–625) and the carried medium risk remains in the receipt (lines 174, 239, 248).

## Verdict

`accepted` — criteria `declared`. The single story is `done`, no `pending_tickets` remain, and both `Done when` conditions are evidenced by the story receipt and inventory T2 record: reference, deliberate failure injection, independent endpoint matrix, case isolation and both the 256-case/2,048-operation boundaries pass through typed and fresh-process suites; typed and decoded CLI reports agree; the Qt-free 15/15 gate, isolation/integration rows, testing-off smoke and 17/17 desktop gate pass on the delivered code. Review findings were patched in two passes (21 + 24), with one bounded medium parser-materialization risk carried and none deferred.

## Assumptions

- Headless run: no prompts or team discussion. The retrospective itself wrote only this file; follow-up work applied proposal 1 in `tests/tools/` and recorded proposals 2 and 3 in `PROPOSALS.md` for `main` adjudication without editing the target policy documents on this branch.
- Criteria were declared by the epic (`REQ-01`–`REQ-07`, `INV-1`/`INV-2`, `Done when`), so `criteria: declared`.
- Verification evidence was taken from the committed story receipt, `tests/architecture/inventory.md` receipts and loop logs rather than rerunning the suites during this retrospective.
- The carried pre-limit JSON tree-materialization risk is treated as bounded residual risk (64-container depth plus CLI 8 MiB cap) and recorded as an optional code follow-up, not an unmet acceptance criterion.
- `tickets.py status` reports no `built` rows and no pending tickets; no `initiative-tools/deferred-work.md` ledger exists, and the story receipt records `deferred: []`.
