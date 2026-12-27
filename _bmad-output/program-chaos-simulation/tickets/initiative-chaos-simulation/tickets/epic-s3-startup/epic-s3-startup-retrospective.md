---
epic: epic-s3-startup
date: 2026-12-28
verdict: accepted
criteria: declared
headless: true
model: "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
---

# S3 Startup Retrospective

## Epic summary

- The [epic](epic-s3-startup.md) contains one story in [tickets.toml](../../tickets/tickets.toml), `11.1` [Read startup settings through one decoder](tickets/story-read-startup-settings-through-one-decoder.md), `done`. `tickets.py status` reports 1/1 done for this epic (23/24 across the initiative), no remaining `built` rows, and no `pending_tickets`; `tickets.py trace` is `clean: true` and all declared ID/INV coverage is intact. Epic closure remains the Product Owner's step.
- Commit: `57e71d9` (`story 11.1: implemented and reviewed via bmad-loop`) on baseline `f76a2a7`. It adds the Qt-free `chaos::simulation::parseStartup` decoder (`src/simulation/startup.{h,cpp}`), backs the five legacy readers with it, switches `main.cpp` to one startup read for app and probe, adds `chaos-simulation-startup`, and updates `AGENTS.md`, `TESTING.md` and `bmad-maintenance.md`. Production diff is 1,648 insertions / 151 deletions across 12 files; `src/config.toml` bytes are unchanged (`git diff --exit-code f76a2a7 -- src/config.toml` clean per the receipt).
- Verification evidence in the [result receipt](tickets/story-read-startup-settings-through-one-decoder-result.md): Qt-free gate passed 3/3 in 0.39 s (`chaos-simulation`, `chaos-simulation-roles`, `chaos-simulation-startup`), `startup-test` passes from an empty CWD with only standard C/C++ libraries linked, desktop build passed, serial desktop CTest passed 5/5 in 487.87–490.27 s with 0 skips at both DPRs, focused parity/probe tests passed 4/4, and the separate high-risk reviewer completed the diagnostics audit and baseline rollback rehearsal (10/0/0 focused legacy tests in 0.83 s).
- Loop run `20261227-223721-41f4`: the run first paused at the `epic-s2-roles` closure boundary and resumed after 166 s; `11.1-dev-1` finished in 3,189.6 s (2,916,068 weighted tokens, 20.6M raw), `11.1-review-1` in 4,743.3 s (1,358,352 weighted tokens, 7.8M raw), no resultless stops. Total story cost was about 4.27M weighted tokens, with the thorough review about a third of it.
- Review totals: 50 findings across two thorough passes (26 + 24) — 19 patched (0 high, 5 medium, 14 low), 31 rejected (false/carried/plan-only), 0 deferred. The follow-up pass closed the first pass's medium findings (probe startup report and clock handling, result inventory, comparable evidence, separate high-risk check) plus low test-hardening gaps (CRLF parity, duration/integer boundaries, boolean `writeConfig` lambdas, `<cstddef>`).
- Sources checked: [epic](epic-s3-startup.md), [story](tickets/story-read-startup-settings-through-one-decoder.md) and [result receipt](tickets/story-read-startup-settings-through-one-decoder-result.md), [tickets.toml](../../tickets/tickets.toml), `tickets.py status` and `tickets.py trace`, [deferred work](../../deferred-work.md), [architecture](../../../../arch-spine-chaos-modules/arch-spine-chaos-modules.md), [migration plan](../../../../migration-plan-chaos-modules/migration-plan-chaos-modules.md), [initiative](../../initiative-chaos-simulation.md), [AGENTS.md](../../../../../../AGENTS.md), [REVIEW.md](../../../../../../REVIEW.md), [TESTING.md](../../../../../../TESTING.md), [bmad-maintenance.md](../../../../../../bmad-maintenance.md), [_bmad/custom/bmad-build-auto.toml](../../../../../../_bmad/custom/bmad-build-auto.toml), local `.bmad-loop/policy.toml`, commit diffs `f76a2a7..57e71d9`, `src/` and test files, and run `20261227-223721-41f4` (`state.json`, `journal.jsonl`, verify logs, dev/review logs).

## Environment improvements

Headless run: all items below are **proposed only**; no repository file other than this retrospective was edited.

1. **Proposed — record the Qt-free byte-rule vs `QFile::Text` boundary in `TESTING.md`.** During implementation a wrapper-parity test with lone `\r` failed because `QFile` opened with `QIODevice::Text` normalizes/drops lone CR before the decoder sees bytes, while the pure decoder suite owns raw `\n`/`\r\n`/lone `\r`/EOF handling (`11.1-dev-1.log` around the CRLF failure; [result receipt](tickets/story-read-startup-settings-through-one-decoder-result.md) lines 90, 98, 162, 238). The receipt records the workaround but `TESTING.md` Conventions has no rule for it. Action: add one bullet under `TESTING.md` Conventions stating that pure suites own raw byte grammar (including lone `\r` and missing final newline), while Qt wrapper parity tests open `QFile` in its existing text mode and cover LF/CRLF only; do not expect wrapper parity for bytes transformed by `QIODevice::Text` unless the wrapper is made byte-transparent.

2. **Proposed — remove the stale commit-hash verification anchors from `AGENTS.md` and `bmad-maintenance.md`.** `AGENTS.md:1` still says `Verified 2026-12-27 against aba43df` and `bmad-maintenance.md:39` repeats `anchor aba43df`, although `57e71d9` edited both files and the baseline was `f76a2a7`; review filed this twice and rejected it as circular because a change cannot name its own future commit ([result receipt](tickets/story-read-startup-settings-through-one-decoder-result.md) lines 142, 167, 181). Action: drop the commit hash from both lines (keep the date or point at `HEAD` at verification time), so agent-context updates do not leave an impossible-to-maintain anchor and a recurring review finding.

3. **Proposed — stop recurring embedded-fixture review findings with one stated ownership rule.** Both thorough passes reported that `tests/simulation/startup-test.cpp` embeds shipped bytes instead of tying them to `src/config.toml` (receipt lines 139, 150, 160), and both were rejected because the pure suite must run without ambient files while desktop shipped-config/probe tests own actual file parity. `TESTING.md:30,44` describes the split but not as a review exclusion. Action: add one concise `REVIEW.md` (or `TESTING.md` Conventions) sentence that embedded shipped-config fixtures in Qt-free suites are intentional and desktop shipped-config/probe checks own `src/config.toml` parity; optionally add a desktop test later asserting fixture bytes equal `src/config.toml` as the stronger automated guard.

4. **Proposed — trim plan-only and repeated-finding noise from the thorough review lenses.** The two thorough passes spent 4,743 s and 1.36M weighted tokens on 50 findings, including plan-bookkeeping/stale-line items ruled non-code (`receipt lines 131, 141, 162, 167`), repeated carried claims (`160, 167, 176`) and the same embedded-fixture/read-error claims across passes. Action: add one line to the `repo-rules` and thorough lens prompts in `_bmad/custom/bmad-build-auto.toml`: do not report plan-only bookkeeping (checkbox state, planning line-number anchors) and do not re-report a finding already ruled in the Review Triage Log unless the relevant code changed. This directly reduces review loop cost for the next high-risk story.

5. **Proposed — keep `src/space-view-test.cpp` splitting on the follow-up list.** The file grew from 9,508 to 9,837 lines (+329 for `startupDecoderLegacyParity` and `startupDecoderProbeWiring`), and `TESTING.md:31-37` still relies on `grep` pointers for navigation. This repeats the [epic-alternating-existence retrospective](../epic-alternating-existence/epic-alternating-existence-retrospective.md) optional follow-up. Action: split the large QTest source by topic so targeted iteration and agent reads stay cheap.

## Optional code follow-ups (bmad-agent-dev)

- Add a desktop test (or shared generated fixture header) asserting the embedded shipped bytes in `tests/simulation/startup-test.cpp` equal `src/config.toml`, closing the repeated review concern without giving the pure suite file I/O.
- Split `src/space-view-test.cpp` (now 9,837 lines) by topic into smaller test sources or CTest targets; no production defect surfaced in this epic.

## Verdict

**accepted** against declared criteria and the `Done when` clause. The single story `11.1` is `done`, there are no pending tickets, `tickets.py trace` is clean, and the receipt proves all five legacy readers match the decoder across the startup matrix while the app, probe and `src/config.toml` bytes remain unchanged: Qt-free gate 3/3, desktop CTest 5/5 at both DPRs with no skips, focused parity/probe checks 4/4, diagnostics audit clean, and rollback rehearsal green. All review findings converged after the follow-up pass with 0 deferred items; the remaining suggestions are non-blocking agent-environment proposals. Epic closure remains the Product Owner's step.

## Assumptions

- Headless retrospective: no prompts were shown, no repository file other than this retrospective was edited, and all environment improvements are proposals for the user or Product Owner to accept.
- Verification, timings and review outcomes are taken from the result receipt, loop verify logs, replay logs and loop journal; this retrospective did not rerun builds, tests or the native GUI (none was required because no popup, layout, minimum-size or input behavior changed).
- `verdict: accepted` treats the proposed environment improvements and optional test-splitting follow-ups as non-blocking because the epic's declared requirements and `Done when` are fully met, `deferred-work.md` has no open entries, and integration/trace gates are clean.
- Repository state, line counts and `git diff f76a2a7 -- src/config.toml` evidence were read at HEAD `57e71d9` before this retrospective file was written.
