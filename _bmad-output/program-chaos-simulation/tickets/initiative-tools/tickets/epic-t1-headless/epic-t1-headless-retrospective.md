---
epic: epic-t1-headless
date: 2026-12-30
verdict: accepted
criteria: declared
headless: true
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# T1 — Run a headless case — Retrospective

## Epic summary

- Ticket statuses: `1.1` "Run one explicit headless case" — `status: done`, `state: done` (1/1).
- Rows in `built`: none. `pending_tickets`: none.
- Declared criteria: epic `REQ-01`–`REQ-07` and `Done when` (reference case headless exit `0`/invalid exit `2`; direct C++ caller and CLI agree with testing enabled and disabled). All are covered by the story verification table and receipt.
- Evidence: code commit `b508deb` (18 files), result receipt
  `tickets/story-run-one-explicit-headless-case-result.md`, epic and initiative
  records, `tests/architecture/inventory.md` T1 receipts, and the
  `.bmad-loop/runs/20261229-224117-27d4` journal/dev/review logs.
- Sources checked: `tickets.py status epic-t1-headless`; epic, story, result and
  `.memlog.md`; `initiative-tools.md`; `AGENTS.md`; `REVIEW.md`; `TESTING.md`;
  `tests/tools/TESTING.md`; `tests/architecture/{allowlist.json,inventory.md,scopes/1-1-run-one-explicit-headless-case.json}`;
  `migration-plan-chaos-modules.md` Tools gate and T1 row; `arch-spine-chaos-modules.md`
  report/CLI contracts; `git log --stat 3c296735..HEAD`; dev/review session logs.

## Environment improvements (ranked, cited, proposed only)

1. **Add a CLI/report boundary checklist to `REVIEW.md`** — Proposed.
   Three edge defects reached review across two passes: finite AV values
   overflowing to non-finite report fields (receipt triage 2026-12-29, medium),
   unchecked stdout/flush failures and `SIGPIPE` bypassing the documented exit
   `2` (receipt triage 2026-12-30, medium 1), and non-UTF-8 `--case-id` bytes
   producing invalid JSON (receipt triage 2026-12-30, medium 2). Add short
   "Always check" bullets for CLI/JSON changes: validate string bytes before
   serialization, bound numeric inputs against overflow into non-finite report
   fields, and verify write/flush failures and broken pipes map to the
   documented I/O exit code. Tests now cover these for T1
   (`tests/tools/cli-test.cpp`, `tests/tools/case-test.cpp`), so the review
   checklist is the remaining guardrail for T2/T3 adapters.

2. **Clarify the pre-approved shared-fixture exception path in
   `tests/architecture/inventory.md`** — Proposed.
   The dev session spent reasoning about whether a worker may add the
   `test-tools-simulation-fixtures` exception, because the architecture says
   "No worker approves its own exception" but the story explicitly required
   comparing against `referenceTrace`, `referenceShellSamples` and
   `endpointCounts` (dev log fixture-exception deliberation; `allowlist.json` entry
   `approved_by: "T1 story scope approved by integration and Tools owners
   (2026-12-29)"`; `scopes/1-1-run-one-explicit-headless-case.json`
   `approved_by`). Add one sentence to the "Named test-only exceptions" section
   stating that an explicit story/scope requirement to consume a shared fixture
   authorizes the named test-only exception when the scope record cites the
   story and owning module, and that Integration records it in inventory.

3. **Prune duplicated gate/option detail from `AGENTS.md`** — Proposed.
   `AGENTS.md` "Running and verifying" repeats the `CHAOS_BUILD_TOOLS`
   description, public-root/module-boundary closure, suite counts and
   clean-candidate rule already maintained in `TESTING.md` (Build options,
   Suites and commands, Shared gate rule, Ownership map). Keep in `AGENTS.md`
   only the non-obvious every-session pitfalls and a one-line pointer to
   `TESTING.md`/`tests/architecture/inventory.md`; drop the duplicate build-flag
   and module-root paragraphs so `AGENTS.md` stays lean while `TESTING.md`
   remains the single roster source.

## Optional code follow-ups

- `bmad-agent-dev`: `tests/architecture/guard.py` CMake parsing ignores option
  conditions, so the guard model still sees Tools targets when
  `-DCHAOS_BUILD_TOOLS=OFF`; absence of Tools artifacts in Tools-off builds is
  currently checked manually in receipts (dev log note; inventory T1 build-matrix
  receipt). Consider teaching the guard/verification script to assert Tools-off
  absence automatically.

## Verdict

`accepted` — criteria `declared`. The single story is `done`, no
`pending_tickets` remain, and both `Done when` conditions are evidenced:
headless reference execution exits `0` and invalid input exits `2` without Qt,
display or ambient config; direct typed caller and CLI reports agree on
deterministic fields against independent fixtures with testing enabled, and the
testing-disabled product build's CLI/library output matches the same independent
frame 60/61/600 fixtures. Review findings were all patched (3 initial, 2
follow-up) with no deferred items.

## Assumptions

- Headless run: no prompts, no team discussion, no repository edits applied;
  every improvement above is a proposal for owner review. Only this retrospective
  file was written.
- Criteria were declared by the epic (`REQ-01`–`REQ-07`, `Done when`), so
  `criteria: declared`.
- "Testing enabled and disabled" agreement was judged met by testing-on
  direct-vs-CLI parity plus testing-off CLI/library output against the same
  independent fixtures; no separate direct-caller harness is built under
  `BUILD_TESTING=OFF` by design.
- `tickets.py status` reports no `built` rows and no pending tickets; no
  initiative-tools deferred-work ledger exists, so no deferred items were
  inspected there.
